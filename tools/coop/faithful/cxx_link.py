#!/usr/bin/env python3
"""cxx_link.py -- move owned free functions from C to C++ linkage with one declaration.

For every NAME given:
  1. find its definition under src/, include/ or libs/ and drop a leading `extern "C"`;
  2. delete every other single-statement declaration of NAME (headers and .cpp files);
  3. put one canonical declaration (from the definition's signature, or --decl) in --owner;
  4. add `#include "<owner>"` to every file that lost a declaration and does not include it;
  5. with --build: build all_source and print the C++ mangled names as `old=new` renames
     ready for `land check --rename` (and for rename_syms.py).

Run from the repo (or a scratch tree) root:
  .venv/bin/python3 tools/coop/faithful/cxx_link.py --owner src/kyoshin/Foo.hpp NAME... [--build]
  --decl 'NAME=int NAME(u32 id);'  overrides the signature taken from the definition.
  --dry-run                        reports what would change.

Definitions inside an `extern "C" { ... }` block and `static` definitions are reported and skipped.
Callers whose argument types no longer fit fail the build: fix those by hand (that is the point).
"""
from __future__ import annotations

import argparse
import pathlib
import re
import subprocess
import sys

ROOTS = ("src", "include", "libs/monolib/include", "libs/monolib/src")
INCLUDE_ROOTS = ("src/", "include/", "libs/monolib/include/")
SUFFIXES = (".hpp", ".h", ".cpp", ".c")


def files():
    for r in ROOTS:
        for p in pathlib.Path(r).rglob("*"):
            if p.suffix in SUFFIXES and p.is_file() and not p.name.endswith(".ctx.c"):
                yield p


def read(p: pathlib.Path) -> str:
    return p.read_text(errors="surrogateescape")


def write(p: pathlib.Path, s: str) -> None:
    p.write_text(s, errors="surrogateescape")


def in_extern_c_block(s: str, pos: int) -> bool:
    stack: list[str] = []
    for m in re.finditer(r'extern\s+"C"\s*\{|\{|\}', s[:pos]):
        t = m.group(0)
        if t.startswith("extern"):
            stack.append("C")
        elif t == "{":
            stack.append("b")
        elif stack:
            stack.pop()
    return "C" in stack


def def_regex(name: str) -> re.Pattern:
    return re.compile(
        r'^(?P<pre>extern[ \t]+"C"[ \t]+)?(?P<ret>(?:[A-Za-z_][\w:<>]*[ \t\*&]+)+?)'
        + re.escape(name)
        + r'[ \t]*\((?P<params>[^;{}]*)\)[ \t]*(?:\n[ \t]*)?\{',
        re.M,
    )


def decl_regex(name: str) -> re.Pattern:
    return re.compile(
        r'^[ \t]*(?:extern[ \t]+"C"[ \t]+)?(?!return\b|case\b|else\b|goto\b|delete\b|new\b)'
        r'(?![A-Za-z_]\w*:[^:])(?:[A-Za-z_][\w:<>]*[ \t\*&]+)+' + re.escape(name)
        + r'[ \t]*\([^;{}]*\)[ \t]*;(?P<tail>[^\n]*)\n',
        re.M,
    )


def include_name(owner: pathlib.Path) -> str:
    s = str(owner)
    for r in INCLUDE_ROOTS:
        if s.startswith(r):
            return s[len(r):]
    return s


def add_include(p: pathlib.Path, inc: str, dry: bool) -> bool:
    s = read(p)
    if f'#include "{inc}"' in s:
        return False
    lines = s.split("\n")
    idx = next((i for i, l in enumerate(lines) if l.startswith("#include")), None)
    if idx is None:
        idx = next((i for i, l in enumerate(lines) if l.startswith("#pragma once")), -1)
    lines.insert(idx + 1, f'#include "{inc}"')
    if not dry:
        write(p, "\n".join(lines))
    return True


def insert_decl(owner: pathlib.Path, decl: str, dry: bool) -> None:
    s = read(owner).rstrip("\n")
    lines = s.split("\n")
    if lines and lines[-1].strip().startswith("#endif"):
        lines.insert(len(lines) - 1, decl)
    else:
        lines.append(decl)
    if not dry:
        write(owner, "\n".join(lines) + "\n")


def obj_for(src: pathlib.Path) -> pathlib.Path:
    return pathlib.Path("build/us") / src.with_suffix(".o")


def main() -> int:
    ap = argparse.ArgumentParser()
    ap.add_argument("--owner", required=True, help="header that gets the canonical declarations")
    ap.add_argument("names", nargs="+")
    ap.add_argument("--decl", action="append", default=[], help="NAME=declaration;")
    ap.add_argument("--build", action="store_true")
    ap.add_argument("--dry-run", action="store_true")
    a = ap.parse_args()
    owner = pathlib.Path(a.owner)
    overrides = dict(d.split("=", 1) for d in a.decl)
    inc = include_name(owner)
    dry = a.dry_run
    all_files = list(files())
    def_files: dict[str, pathlib.Path] = {}
    lost: set[pathlib.Path] = set()
    for name in a.names:
        rx = def_regex(name)
        found = None
        for p in all_files:
            if p.suffix not in (".cpp", ".c", ".hpp", ".h"):
                continue
            s = read(p)
            if name not in s:
                continue
            m = rx.search(s)
            if m:
                found = (p, s, m)
                break
        if not found:
            print(f"SKIP {name}: no definition found")
            continue
        p, s, m = found
        ret = m.group("ret").strip()
        if re.search(r"\bstatic\b", ret):
            print(f"SKIP {name}: static definition in {p}")
            continue
        if in_extern_c_block(s, m.start()):
            print(f"SKIP {name}: definition inside an extern \"C\" block in {p}")
            continue
        ret = re.sub(r"__declspec\([^)]*\)\s*|\binline\b\s*", "", ret).strip()
        params = " ".join(m.group("params").split())
        decl = overrides.get(name) or f"{ret} {name}({params});"
        if m.group("pre"):
            s = s[: m.start("pre")] + s[m.end("pre"):]
            if not dry:
                write(p, s)
        def_files[name] = p
        drx = decl_regex(name)
        for q in all_files:
            t = read(q)
            if name not in t:
                continue

            def keep_tail(mm: re.Match) -> str:
                if "=" in mm.group(0).split("(", 1)[1]:
                    print(f"WARN {name}: removed a declaration with default arguments in {q}")
                tail = mm.group("tail").strip()
                if tail and not tail.startswith("//") and not tail.startswith("/*"):
                    return tail + "\n"  # code sharing the line survives
                return ""

            t2 = drx.sub(keep_tail, t)
            if t2 != t:
                if not dry:
                    write(q, t2)
                if q != owner:
                    lost.add(q)
        insert_decl(owner, decl, dry)
        print(f"DECL {decl}   [def {p}]")
    for q in sorted(lost):
        if q in def_files.values() and q.suffix == ".cpp":
            # the defining TU must still see the declaration
            pass
        if add_include(q, inc, dry):
            print(f"INCLUDE {q}")
    if a.build and not dry:
        r = subprocess.run(["ninja", "-k", "0", "all_source"], capture_output=True, text=True)
        if r.returncode != 0:
            print("BUILD FAILED")
            for blk in re.findall(r"(#\s+File:.*?\n(?:#.*\n)*?#\s+\(\d+\).*\n(?:#.*\n){0,2})", r.stdout):
                if "Error" in blk:
                    print(blk.rstrip())
            return 1
        renames = []
        for name, p in def_files.items():
            o = obj_for(p)
            out = subprocess.run(["build/binutils/powerpc-eabi-nm", str(o)], capture_output=True, text=True).stdout
            mangled = [l.split()[-1] for l in out.splitlines() if l.split()[-1].startswith(name + "__F")]
            if len(mangled) != 1:
                print(f"WARN {name}: mangled candidates {mangled} in {o}")
                continue
            renames.append(f"{name}={mangled[0]}")
        print("RENAMES " + " ".join(renames))
    return 0


if __name__ == "__main__":
    sys.exit(main())
