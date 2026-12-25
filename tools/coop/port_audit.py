#!/usr/bin/env python3
"""Read-only audit for code that matches on PowerPC but would break on another ABI.

Parses the game C/C++ with clang and reports:

  protos   functions whose definition and callers disagree about return or argument types,
           compared through the 32-bit PPC LLVM IR of every TU (so only ABI-visible
           differences count: pointer types are all ``ptr``)
  layouts  class names whose field layout differs between TUs (instances of a class template, which
           have one name in the IR, are left out)
  ub       clang warnings for missing returns, uninitialised reads, unsequenced arguments, ...
  ptr64    casts that truncate or widen pointers when parsed as 64-bit x86
  text     source patterns: raw offsets, fixed addresses, asm blocks without a fallback, ...

Nothing in the tree is written; IR and diagnostics go to --out.  TUs clang cannot parse are
skipped by ``protos``/``layouts`` and listed in ``summary.json``, so counts are minimums.
``typedef``-only signature disagreements and TUs outside the roots are not covered.

Usage:
    .venv/bin/python3 tools/coop/port_audit.py --out /tmp/xb/port-audit [--clang PATH] [--list protos]
"""

from __future__ import annotations

import argparse
import collections
import json
import os
import re
import shutil
import subprocess
from concurrent.futures import ProcessPoolExecutor, ThreadPoolExecutor
from pathlib import Path

ROOT = Path(os.environ.get("XB_REPO_ROOT") or Path(__file__).resolve().parents[2]).resolve()
UNIT_RE = re.compile(r"/(src/kyoshin|libs/monolib|libs/nw4r)/")
TEXT_ROOTS = ("src/kyoshin", "libs/monolib", "libs/nw4r", "include")
WARN = ["return-type", "uninitialized", "sometimes-uninitialized", "return-stack-address", "unsequenced",
        "tautological-undefined-compare", "delete-incomplete", "int-to-pointer-cast", "pointer-to-int-cast",
        "int-to-void-pointer-cast", "void-pointer-to-int-cast"]
PTR64 = {w for w in WARN if w.endswith("-cast")}
DIAG_RE = re.compile(r"(\S+?):(\d+):\d+: warning: (.*) \[-W([\w-]+)\]")
# clang needs std::strlen, which the MWCC library headers do not export.
SHIM = "#include <string.h>\n#ifdef __cplusplus\nnamespace std { using ::strlen; }\n#endif\n"

TEXT = {
    "fixed address": r"\*+\s*\)\s*\(?\s*0x(8[01]|9[0-3]|[cC][cCdD]|[eE]0)[0-9a-fA-F]{6}\b",
    "raw offset": r"\(\s*(?:u8|char|s8|unsigned char)\s*\*\s*\)\s*[\w>\-.&]+\s*\+\s*(0x[0-9a-fA-F]+|\d+)"
                  r"|\(\s*\(?u32\)\s*[\w>\-.&]+\s*\+\s*0x",
    "pointer pun": r"\*\s*(\(|reinterpret_cast<)\s*(const )?[us](8|16|32|64)\s*\*\s*[)>]\s*\(?&",
    "bitfield": r"^[ \t]*(u8|u16|u32|s32|int|unsigned int|s8|s16|bool)\s+\w*\s*:\s*\d+\s*;",
    "four-character tag": r"'[^'\\\n]{4}'",
}
ASM_RE = re.compile(r"\bASM(_VOLATILE)?\s*\(|^asm\b|\basm\s*(\{|volatile|void|bool|\()")


# Declarations MWCC accepts and clang rejects, which can be dropped without changing any other prototype.
DROPPABLE = re.compile(r"different language linkage|forward declaration of \w+ cannot have a nested name|after instantiation"
                       r"|conflicts with declaration in global scope|needs an explicit size or an initializer")
ERROR_RE = re.compile(r"^\S+?:(\d+):\d+: (?:fatal )?error: (.*)$", re.M)


def drop_decl(lines, i):
    """Blank the declaration or definition that starts on line i."""
    if i and lines[i - 1].strip() == "template<>":
        lines[i - 1] = ""
    depth = 0
    for j in range(i, len(lines)):
        code = re.sub(r'"(\\.|[^"\\])*"', '""', lines[j])
        lines[j] = ""
        depth += code.count("{") - code.count("}")
        if depth <= 0 and re.search(r"[;}]\s*$", code):
            return


def parse_repaired(base, rel, ir):
    """Preprocess a TU clang rejected, drop DROPPABLE declarations, and retry.  True when it then compiles."""
    pre = ir.with_suffix(".ii")
    if subprocess.run([*base, rel, "-E", "-P", "-o", str(pre)], cwd=ROOT, capture_output=True).returncode:
        return False
    flags = [a for a in base if a.startswith(("--target", "-std", "--std", "-f", "-m", "-Wno", "-ferror"))]
    # C++11 lifts C++98's ban on members with constructors in an anonymous struct.
    modes = [[], [], [], ["-std=c++11", "-Wno-c++11-narrowing", "-Wno-reserved-user-defined-literal"]]
    for extra in modes + modes[-1:] * 3:
        run = subprocess.run([base[0], *flags, "-fms-compatibility", "-fcxx-exceptions", "-fexceptions", *extra, "-x", "c" if rel.endswith(".c") else "c++-cpp-output",
                              "-S", "-emit-llvm", "-O0", "-o", str(ir), str(pre)], cwd=ROOT, capture_output=True, text=True)
        if run.returncode == 0:
            return True
        bad = {int(n) for n, msg in ERROR_RE.findall(run.stderr) if DROPPABLE.search(msg)}
        if not bad and extra:
            return False
        lines = pre.read_text(errors="surrogateescape").split("\n")
        for n in sorted(bad):
            drop_decl(lines, n - 1)
        pre.write_text("\n".join(lines), errors="surrogateescape")
    return False


def compile_unit(job):
    entry, clang, out, wide = job
    rel = os.path.relpath(entry["file"], ROOT)
    key = rel.replace("/", "_")
    args = entry["arguments"][1:]
    args = [a for i, a in enumerate(args) if a not in ("-c", "-o") and args[i - 1] != "-o"]
    base = [clang, "-I" + str(out / "pch"), *args, "-I.", "-include", str(out / "shim.h"), "-fno-access-control", "-fms-extensions",
            "-ferror-limit=0", "-fno-caret-diagnostics", "-fno-color-diagnostics", "-Wno-everything",
            *("-W" + w for w in WARN)]
    ir = out / "ir" / (key + ".ll")
    p32 = subprocess.run([*base, "-S", "-emit-llvm", "-O0", "-o", str(ir)], cwd=ROOT, capture_output=True, text=True)
    err64 = subprocess.run([*(a.replace("--target=powerpc-eabi", "--target=x86_64-unknown-linux-gnu") for a in base),
                            "-fsyntax-only"], cwd=ROOT, capture_output=True, text=True).stderr if wide else ""
    ok = p32.returncode == 0 or parse_repaired([a for a in base if a not in (rel, entry["file"])], rel, ir)
    return rel, ok, p32.stderr, err64, parse_ir(ir) if ok else None


def find_clang():
    """Homebrew's LLVM clang when it is installed, else the clang of PATH (Apple's cannot compile for PowerPC)."""
    return shutil.which("/opt/homebrew/opt/llvm/bin/clang") or "clang"


def compile_all(clang, out, wide=True):
    """compile_unit() for every audited TU; *wide* adds the 64-bit pass (ptr64)."""
    (out / "ir").mkdir(parents=True, exist_ok=True)
    (out / "shim.h").write_text(SHIM)
    # clang cannot read MWCC's precompiled "<name>.mch", so stand in a header that includes its source.
    (out / "pch").mkdir(exist_ok=True)
    for source in (ROOT / "include").rglob("*.pch*"):
        (out / "pch" / (source.stem + ".mch")).write_text(f'#include "{source}"\n')
    units = [e for e in json.load(open(ROOT / "compile_commands.json")) if UNIT_RE.search(e["file"])]
    with ThreadPoolExecutor(os.cpu_count()) as pool:
        return list(pool.map(compile_unit, [(e, clang, out, wide) for e in units]))


def compare_protos(results):
    """Functions that a TU uses with a type no definition has."""
    defs, uses = (collections.defaultdict(lambda: collections.defaultdict(set)) for _ in range(2))
    for rel, _, _, _, ir in results:
        for kind, sym, sig in ir[0] if ir else []:
            (defs if kind == "define" else uses)[sym][sig].add(rel)
    return [{"symbol": s, "defined": sorted(defs[s]), "used": sig, "in": sorted(where)}
            for s in sorted(uses) if s in defs for sig, where in uses[s].items() if sig not in defs[s]]


TEMPLATE_RE = re.compile(r"\btemplate\s*<[^;{}]*?>\s*(?:class|struct)\s+(\w+)")


def template_names(files):
    """Names of the class templates defined in *files*."""
    return {name for f in files for name in TEMPLATE_RE.findall((ROOT / f).read_text(errors="replace"))}


def split_args(text):
    depth, cur, args = 1, "", []
    for ch in text:
        depth += ch in "([{<"
        depth -= ch in ")]}>"
        if depth == 0:
            break
        if ch == "," and depth == 1:
            args.append(cur)
            cur = ""
        else:
            cur += ch
    return args + [cur] if cur.strip() else args


def arg_type(arg):
    arg = arg.strip()
    if "sret" in arg:
        return "sret"
    if "byval" in arg:
        return "byval"
    return arg.split("]")[0] + "]" if arg.startswith("[") else arg.split()[0]


def parse_ir(path):
    sigs, types = [], []
    for line in Path(path).read_text().splitlines():
        m = re.match(r'(define|declare)\s+(.*?)@("[^"]+"|[\w.$]+)\((.*)', line)
        if m:
            ret = [w for w in re.sub(r"\([^)]*\)", "", m[2]).split()
                   if re.match(r"(void|i\d+|float|double|ptr|\[|%|\{)", w)]
            sig = f"{ret[0] if ret else '?'}({','.join(arg_type(a) for a in split_args(m[4]))})"
            sigs.append((m[1], m[3].strip('"'), sig))
        elif line.startswith("%") and " = type " in line:
            name, body = line.strip().split(" = type ", 1)
            if body != "opaque" and "anon" not in name:
                types.append((re.sub(r"\.\d+$", "", name.strip('%"')), re.sub(r'\.\d+(?=["\s,}\]])', "", body)))
    return sigs, types


def text_scan(name):
    out, guards = [], []
    source = re.sub(r"/\*.*?\*/", lambda m: "\n" * m[0].count("\n"), open(ROOT / name, errors="replace").read(), flags=re.S)
    for no, line in enumerate(source.split("\n"), 1):
        line = line.split("//")[0]
        s = line.strip()
        if not s or len(line) > 2000:
            continue
        if re.match(r"#\s*if", s):
            guards.append(s)
        elif re.match(r"#\s*endif", s) and guards:
            guards.pop()
        elif not s.startswith("#") and ASM_RE.search(s):
            if not any("MWERKS" in g or "NONMATCHING" in g for g in guards):
                out.append(("asm without fallback", name, no, s[:140]))
        out += [(k, name, no, s[:140]) for k, rx in TEXT_RX.items() if rx.search(line)]
    return out


TEXT_RX = {k: re.compile(v) for k, v in TEXT.items()}


def main():
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument("--out", type=Path, default=Path("/tmp/xb/port-audit"))
    ap.add_argument("--clang", default=find_clang())
    ap.add_argument("--list", choices=["protos", "layouts", "ub", "ptr64", "text"], action="append", default=[])
    opts = ap.parse_args()
    results = compile_all(opts.clang, opts.out)
    types = collections.defaultdict(lambda: collections.defaultdict(set))
    ub, ptr64 = set(), set()
    for rel, _, err32, err64, ir in results:
        for m in map(DIAG_RE.match, err32.splitlines()):
            if m and m[4] not in PTR64:
                ub.add((m[4], os.path.relpath(ROOT / m[1], ROOT), int(m[2]), m[3]))
        for m in map(DIAG_RE.match, err64.splitlines()):
            if m and m[4] in PTR64 and "RVL_SDK" not in m[1]:
                ptr64.add((m[4], os.path.relpath(ROOT / m[1], ROOT), int(m[2]), m[3]))
        if ir:
            for name, body in ir[1]:
                types[name][body].add(rel)
    protos = compare_protos(results)
    files = [str(p.relative_to(ROOT)) for d in TEXT_ROOTS for p in (ROOT / d).rglob("*")
             if p.suffix in (".c", ".cpp", ".h", ".hpp", ".inl", ".inc") and ".ctx." not in p.name
             and p.name not in ("compat.h", "decomp.h")]
    templates = template_names(files)
    layouts = [{"type": n, "layouts": {b: sorted(w) for b, w in v.items()}} for n, v in sorted(types.items())
               if len(v) > 1 and re.split(r"[.:]", n)[-1] not in templates]
    with ProcessPoolExecutor() as pool:
        text = sorted(row for rows in pool.map(text_scan, files, chunksize=8) for row in rows)
    report = {"protos": protos, "layouts": layouts, "ub": sorted(ub), "ptr64": sorted(ptr64), "text": text}
    skipped = [r[0] for r in results if not r[1]]
    (opts.out / "summary.json").write_text(json.dumps({**report, "unparsed": skipped}, indent=1))

    print(f"TUs parsed {len(results) - len(skipped)}/{len(results)}")
    print(f"prototype mismatches {len(protos)}, classes with several layouts {len(layouts)}")
    for key in ("ub", "ptr64", "text"):
        for name, n in collections.Counter(r[0] for r in report[key]).most_common():
            print(f"{key:6} {n:5} {name}")
    for key in opts.list:
        for row in report[key]:
            print(json.dumps(row))


if __name__ == "__main__":
    main()
