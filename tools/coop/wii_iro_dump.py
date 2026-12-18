#!/usr/bin/env python3
"""Wii/1.1 IR-optimizer dump: see what MWCC's frontend optimizer (IRO) did to a function.

The Wii/1.1 ``mwcceppc.exe`` ships its own debug listing (per-pass IR flowgraph dumps,
"Replacing common sub at N", copy/expression propagation, dead-assignment removal, loop
transforms), but it is hard-disabled. This tool makes a patched COPY of the compiler with two
gates flipped, compiles a copy of the unit's source with the unit's real flags, and splits
the log per function. Codegen of the patched copy is byte-identical to the stock compiler
(checked with ``--verify``).

Use it for residuals the regalloc/schedule oracle cannot explain: a load retail re-reads that we
reuse (or the reverse), an expression that is or is not common-subexpressioned, a local that
disappears through propagation, a loop that is or is not transformed.

Usage:
  python3 tools/coop/wii_iro_dump.py <unit> --list                  # functions in the log
  python3 tools/coop/wii_iro_dump.py <unit> -f ringCompact --cse    # IR before IRO_CommonSubs + replacements
  python3 tools/coop/wii_iro_dump.py <unit> -f ringCompact --phases # pass names in order
  python3 tools/coop/wii_iro_dump.py <unit> -f ringCompact --phase IRO_UseDef [--nth 2] [--keep-nops]
  python3 tools/coop/wii_iro_dump.py <unit> -f ringCompact --verify # patched .o == build .o (.text)

Every run recompiles (~15 s per TU) so the dump follows your edits; add --reuse to query the last
log again (e.g. several functions/phases of an unchanged TU).

<unit> is the unit path as in hexdiff (``kyoshin/cf/object/CAIAction``) or its source path.
Function names are the log's unmangled names ("Starting function <name>"); repeated names
(``__dt``, overloads) are numbered ``name#2`` ... in --list and accepted by -f.

Work files go to /tmp/xb/irodump/<slug>/ (tu.cpp = copy of the source, tu.o, tu.log, functions/*.log); the log of a
whole TU is large (~200 MB for CAIAction). The patched compiler is cached at
build/tools/mwcceppc_wii11_irodump.exe; build/compilers/ is never modified.

Patches (Wii/1.1 sha256 14f99570..., file offset = VA - 0x400C00):
  VA 0x591FD2  mov byte [0x797279], 0 -> 1   listing enable (written to <source stem>.log)
  VA 0x609484  jne -> jmp                     per-pass IR flowgraph dump (dump routine 0x609470)
  VA 0x609524  jne -> jmp                     same, second dump routine (0x609510)
Reading the IR: docs/MWCC_PATTERNS.md "Wii/1.1 IR optimizer dump"; the optimizer's source
logic is in /Users/ahmed/projects/mwcc-tools/gc2/src/optimizer (Wii differences behind
``VERSION_WII_1_0RC1``).
"""

from __future__ import annotations

import argparse
import hashlib
import re
import shlex
import shutil
import subprocess
import sys
from pathlib import Path

ROOT = Path(__file__).resolve().parents[2]
REGION = "us"
STOCK_REL = "build/compilers/Wii/1.1/mwcceppc.exe"
PATCHED_REL = "build/tools/mwcceppc_wii11_irodump.exe"
WII11_SHA256 = "14f99570099c6ddee35759d7f9f668ee014c460758f89e0cdf2a51f8f4d8fbe5"
VA_TO_FILE = 0x400C00
# (va, expected original bytes, replacement bytes)
PATCHES = (
    (0x591FD2, bytes.fromhex("C6057972790000"), bytes.fromhex("C6057972790001")),
    (0x609484, bytes.fromhex("75"), bytes.fromhex("EB")),
    (0x609524, bytes.fromhex("75"), bytes.fromhex("EB")),
)
WORK_BASE = Path("/tmp/xb/irodump")


# ---------------------------------------------------------------- compiler patch


def patch_compiler_bytes(data: bytes) -> bytes:
    """Return the stock Wii/1.1 image with the listing/dump gates enabled."""
    buf = bytearray(data)
    for va, old, new in PATCHES:
        off = va - VA_TO_FILE
        cur = bytes(buf[off : off + len(old)])
        if cur == new:
            continue
        if cur != old:
            raise SystemExit(f"unexpected bytes at VA {va:#x}: {cur.hex()} (want {old.hex()})")
        buf[off : off + len(new)] = new
    return bytes(buf)


def patched_compiler() -> Path:
    stock = ROOT / STOCK_REL
    out = ROOT / PATCHED_REL
    if out.is_file():
        return out
    data = stock.read_bytes()
    digest = hashlib.sha256(data).hexdigest()
    if digest != WII11_SHA256:
        raise SystemExit(f"{STOCK_REL}: sha256 {digest} is not Wii/1.1 ({WII11_SHA256})")
    tmp = out.with_suffix(".tmp")
    tmp.write_bytes(patch_compiler_bytes(data))
    tmp.replace(out)
    return out


# ---------------------------------------------------------------- build.ninja


def ninja_build_block(text: str, source: str) -> tuple[str, dict[str, str]]:
    """(object, variables) of the ``build <obj>.o: mwcc* <source> ...`` statement."""
    joined = re.sub(r"\$\n\s*", "", text)
    lines = joined.split("\n")
    for i, line in enumerate(lines):
        m = re.match(r"build (\S+\.o): mwcc\S* (\S+)", line)
        if m and m.group(2) == source:
            vars_: dict[str, str] = {}
            for nxt in lines[i + 1 :]:
                if not nxt.startswith("  "):
                    break
                key, _, val = nxt.strip().partition(" = ")
                vars_[key] = val
            return m.group(1), vars_
    raise SystemExit(f"no mwcc build statement for {source} in build.ninja")


def resolve_unit(arg: str) -> tuple[str, Path]:
    """(unit, source path) from 'kyoshin/x/Y', 'src/kyoshin/x/Y.cpp' or a .c/.cpp path."""
    p = Path(arg)
    if p.suffix in (".c", ".cpp", ".cp"):
        src = p if p.is_absolute() else ROOT / p
        rel = src.relative_to(ROOT).as_posix()
        for prefix in ("src/", "libs/"):
            if rel.startswith(prefix):
                return rel[len(prefix) :].rsplit(".", 1)[0], src
        raise SystemExit(f"cannot derive unit from {arg}")
    for base, ext in (("src", ".cpp"), ("src", ".c"), ("libs", ".cpp"), ("libs", ".c")):
        src = ROOT / base / f"{arg}{ext}"
        if src.is_file():
            return arg, src
    raise SystemExit(f"no source for unit {arg}")


def unit_build(src: Path) -> tuple[Path, list[str]]:
    """(build object, cflags) for a Wii/1.1 source."""
    rel = src.relative_to(ROOT).as_posix()
    obj, block = ninja_build_block((ROOT / "build.ninja").read_text(), rel)
    version = block.get("mw_version", "")
    if version != "Wii/1.1":
        raise SystemExit(f"{rel}: mw_version {version or '?'} (this tool only knows Wii/1.1)")
    return ROOT / obj, shlex.split(block["cflags"])


# ---------------------------------------------------------------- run


def run_dump(unit: str, src: Path, reuse: bool) -> Path:
    slug = unit.replace("/", "_")
    work = WORK_BASE / slug
    log = work / "tu.log"
    if reuse and log.is_file():
        return work
    if work.exists():
        shutil.rmtree(work)
    (work / "functions").mkdir(parents=True)
    _, flags = unit_build(src)
    wibo = str(ROOT / "build/tools/wibo")
    # Compile a copy of the real source (not `-E` output: preprocessing drops something that
    # changes struct layout). The listing is written next to the source, so the copy keeps the
    # log out of the repo; the original directory goes first on the include path for "" includes.
    copy = work / f"tu{src.suffix}"
    shutil.copyfile(src, copy)
    log_src = work / "tu.log"
    comp = subprocess.run(
        [wibo, str(ROOT / "build/tools/sjiswrap.exe"), str(patched_compiler()),
         "-i", src.parent.relative_to(ROOT).as_posix(), *flags, "-c", str(copy), "-o", str(work / "tu.o")],
        cwd=ROOT, capture_output=True,
    )
    if comp.returncode or not log_src.is_file():
        sys.stderr.write(comp.stdout.decode("latin1")[-2000:])
        raise SystemExit("patched compile failed (no tu.log)")
    split_functions(work)
    return work


def split_functions(work: Path) -> list[str]:
    names: list[str] = []
    seen: dict[str, int] = {}
    out = None
    with open(work / "tu.log", "r", encoding="latin1") as fh:
        for line in fh:
            m = re.match(r"Starting function (\S+)", line)
            if m:
                base = m.group(1)
                seen[base] = seen.get(base, 0) + 1
                name = base if seen[base] == 1 else f"{base}#{seen[base]}"
                names.append(name)
                if out:
                    out.close()
                out = open(work / "functions" / f"{name.replace('#', '__')}.log", "w", encoding="latin1")
            if out:
                out.write(line)
    if out:
        out.close()
    (work / "functions" / "INDEX").write_text("\n".join(names) + "\n")
    return names


def function_log(work: Path, name: str) -> list[str]:
    p = work / "functions" / f"{name.replace('#', '__')}.log"
    if not p.is_file():
        raise SystemExit(f"no function {name!r}; see --list")
    return p.read_text(encoding="latin1").splitlines()


def dump_sections(lines: list[str]) -> list[tuple[str, int, int]]:
    """(phase, start, end) for every 'Dumping function F after PHASE' section."""
    heads = [(i, re.sub(r"^Dumping function \S+ after ", "", l))
             for i, l in enumerate(lines) if l.startswith("Dumping function ")]
    return [(ph, i, heads[k + 1][0] if k + 1 < len(heads) else len(lines))
            for k, (i, ph) in enumerate(heads)]


def show(lines: list[str], keep_nops: bool) -> None:
    for l in lines:
        if not keep_nops and re.match(r"\s*\d+: Nop\b", l):
            continue
        print(l)


def verify(work: Path, src: Path) -> int:
    objdump = ROOT / "build/binutils/powerpc-eabi-objdump"
    ref, _ = unit_build(src)
    def text(o: Path) -> str:
        r = subprocess.run([str(objdump), "-d", "--no-show-raw-insn", str(o)], capture_output=True, text=True)
        return "\n".join(l.split(":", 1)[-1] for l in r.stdout.splitlines() if re.match(r"\s+[0-9a-f]+:", l))

    same = text(work / "tu.o") == text(ref)
    print(f"patched tu.o vs {ref.relative_to(ROOT)}: {'identical .text' if same else 'DIFFERENT (rebuild the unit first?)'}")
    return 0 if same else 1


def main(argv: list[str] | None = None) -> int:
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument("unit")
    ap.add_argument("-f", "--function", help="unmangled function name from --list (name#N for repeats)")
    ap.add_argument("--list", action="store_true", help="list functions in the log")
    ap.add_argument("--phases", action="store_true", help="list dumped passes of --function")
    ap.add_argument("--phase", help="print the IR after the first pass whose name contains this")
    ap.add_argument("--nth", type=int, default=1, help="with --phase: Nth matching section")
    ap.add_argument("--cse", action="store_true", help="IR right before IRO_CommonSubs + its replacements")
    ap.add_argument("--keep-nops", action="store_true", help="keep 'Nop' IR nodes (dropped by default)")
    ap.add_argument("--verify", action="store_true", help="check patched codegen == build object")
    ap.add_argument("--reuse", action="store_true",
                    help="reuse the last log instead of recompiling (stale after any source/header edit)")
    a = ap.parse_args(argv)

    unit, src = resolve_unit(a.unit)
    work = run_dump(unit, src, a.reuse)
    print(f"# work dir: {work}", file=sys.stderr)
    if a.verify:
        return verify(work, src)
    if a.list or not a.function:
        print((work / "functions" / "INDEX").read_text(), end="")
        return 0
    lines = function_log(work, a.function)
    secs = dump_sections(lines)
    if a.phases:
        for ph, s, e in secs:
            print(f"{s:>8}  {ph}")
        return 0
    if a.cse:
        pre = [x for x in secs if "Second pass" in x[0]]
        cse = [x for x in secs if x[0].startswith("IRO_CommonSubs")]
        if not pre or not cse:
            raise SystemExit("no IRO_CommonSubs section in this function's log")
        show(lines[pre[0][1] : cse[0][1]], a.keep_nops)
        return 0
    if a.phase:
        hits = [x for x in secs if a.phase in x[0]]
        if len(hits) < a.nth:
            raise SystemExit(f"{len(hits)} section(s) match {a.phase!r}; see --phases")
        _, s, e = hits[a.nth - 1]
        show(lines[s:e], a.keep_nops)
        return 0
    show(lines, a.keep_nops)
    return 0


if __name__ == "__main__":
    sys.exit(main())
