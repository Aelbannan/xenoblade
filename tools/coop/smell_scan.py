#!/usr/bin/env python3
"""TU code-smell scanner for the decomp fork.

Scans .cpp/.hpp files for the smell families the team wants to track:
  extern_c      - extern "C" blocks, split into defs vs decls, lbl_* vs other
  self_param    - free functions whose first param is named `self` (i.e. should
                  be a member function) OR `self->` member-style access on a
                  free function
  pseudo_member - member functions written as free functions,
                  `void CFoo_Update(CFoo* foo) {…}` (owner prefix + owner-typed
                  first parameter, whatever the parameter is named); project C++
                  only. Same detector as the land-gate ban `pseudo_member`
                  (tools/coop/land/bans.py)
  reinterpret_cast - `reinterpret_cast<...>(...)` occurrences; project C++ only
                  (`src/`, `include/`, `libs/monolib/`; excludes `libs/nw4r` and
                  `libs/RVL_SDK` where it is idiomatic SDK style)
  void_ptr      - void* in params/locals/casts
  ptr_arith     - raw pointer offset arithmetic: (char*)p + N, *(u32*)(p+0x..)
  asm_code      - inline asm / register bindings / volatile fake stacks
  fake_this     - u32/first-arg named r3..r31 used as a fake this/register
  globals_in_c  - data symbols declared extern "C" that are NOT lbl_eu_* (real
                  globals that could come from a header)

Fakematch-candidate families (source shapes that reproduce retail *codegen*
instead of retail *source*; every count is a candidate for the natural-rewrite
hexdiff test):
  asm_insn_shim    - DECOMP_ASM_INSN_BEGIN/END single-instruction asm blocks
  schedule_pragma  - `#pragma schedule once/twice` (MWCC scheduling knobs)
  init_side_effect - assignment inside a reinterpret_cast/static_cast used as a
                     value (init-list store-ordering choreography, e.g.
                     mHandle(reinterpret_cast<T*>(mFlag = false)))
Output: markdown table grouped by directory, sorted by severity.
"""
from __future__ import annotations

import argparse
import os
import re
import sys
from pathlib import Path

if __package__ in (None, ""):
    sys.path.insert(0, str(Path(__file__).resolve().parents[2]))
from tools.coop.land import bans as _bans  # noqa: E402

# XB_REPO_ROOT: measure another checkout (checkpoint --isolated: .scratch/landtree)
ROOT = Path(os.environ.get("XB_REPO_ROOT") or Path(__file__).resolve().parents[2]).resolve()

RE_EXTERN_C = re.compile(r'extern\s*"C"')
RE_LBL = re.compile(r'\blbl_eu_\w+|(?:^|\s)lbl_[A-Za-z0-9_]+')
RE_VOID_PTR = re.compile(r'\bvoid\s*\*\s*\w+')
RE_VOID_PTR_CAST = re.compile(r'\(\s*void\s*\*\s*\)')
RE_SELF_PARAM = re.compile(r'^\s*[A-Za-z_:<>0-9]+\s*(\*\s*)?self\s*(?:,|\))')
RE_PARAM_BY_NAME = re.compile(
    r'^\s*[^;{}]*?\b(self|r3|r4|r5|r6|r7|r8|r9|r10|r11|r12|r13|r14|r15|r16|r17|r18|r19|r20|r21|r22|r23|r24|r25|r26|r27|r28|r29|r30|r31)\b\s*(?:,|\))')
RE_SELF_ACCESS = re.compile(r'\bself\s*->')
RE_CAST = re.compile(r'\(\s*(?:char|u8|u16|u32|s8|s16|s32|int|short|long|float|u64)\s*\*\s*\)')
RE_HEX_OFF = re.compile(r'[+]\s*0x[0-9A-Fa-f]+')
RE_DEC_OFF = re.compile(r'[+]\s*[0-9]{1,3}\s*(?:\)|,|;|\])')
RE_DEREF_ARITH = re.compile(r'\*\(\s*\w+\s*\*\)\s*\(\s*\(?\s*(?:char|u8|u16|u32|u64|int|s8|s16|s32|s64|float|double)\s*\*?\s*\)?[^)]*[+][^)]*\)')
RE_ASM = re.compile(r'\basm\b|__asm|\bregister\b')
# asm entries whose bodies must be skipped by scan_file(skip_asm_bodies=True):
#   - asm function decls, incl. macro-prefixed forms
#     (``DECL_SECTION(".init") DECL_WEAK asm void f(register ...) {``)
#   - ``asm { ... }`` block statements
#   - ``ASM_VOLATILE( ... )`` / ``ASM( ... )`` paired-single blocks (GX, mtx, OS)
RE_ASM_ENTRY = re.compile(
    r'^\s*(?!/?\*).*\basm\s+(?:void|const\s+void|[A-Za-z_]\w*(?:\s*\*)?)\s+'
    r'[A-Za-z_]\w*\s*\(|^\s*asm\s*\{|\b(?:ASM_VOLATILE|ASM)\s*\(\s*$'
)
RE_ASM_PAREN = re.compile(r'\b(?:ASM_VOLATILE|ASM)\s*\(')
RE_FAKE_STACK = re.compile(r'\bvolatile\b[^;]*\b(?:char|u8)\b[^;]*\[|\b(?:u8|char)\s+(?:sp|stack)\d*\s*\[')
RE_RN_PARAM = re.compile(r'\b(?:r3|r4|r5|r6|r7|r8|r9|r10|r11|r12|r13|r14|r15|r16|r17|r18|r19|r20|r21|r22|r23|r24|r25|r26|r27|r28|r29|r30|r31)\s*[,)]')
RE_GOTO = re.compile(r'\bgoto\b')
RE_DECOMP_MACRO = re.compile(r'DECOMP_(?:PPC|FORCELITERAL|FORCEACTIVE)')
RE_PRAGMA = re.compile(r'^\s*#\s*pragma')
# Fakematch-candidate families (see module docstring):
RE_ASM_INSN_SHIM = re.compile(r'\bDECOMP_ASM_INSN_BEGIN\b')
RE_SCHEDULE_PRAGMA = re.compile(r'^\s*#\s*pragma\s+schedule\b')
# Assignment inside a cast used as a value; `[^()]*` also crosses newlines, so
# the two-line SeqSound shape
#   mTempSpecialHandle(reinterpret_cast<SeqSoundHandle*>(
#       mPreparedFlag = mLoadingFlag = false)),
# is caught even though the cast open and the `=` sit on different lines.
RE_INIT_SIDE_EFFECT = re.compile(
    r'(?:reinterpret_cast|static_cast)\s*<[^>]+>\s*\([^()]*\w\s*=(?!=)')
RE_IF0 = re.compile(r'^\s*#\s*if\s+0')
RE_EXTERN_C_BLOCK = re.compile(r'extern\s*"C"\s*\{')
RE_INCLUDE = re.compile(r'^\s*#\s*include\s*[<"]([^>"]+)')
RE_REINTERPRET_CAST = re.compile(r'\breinterpret_cast\b')
RE_EXTERN_CPP_DECL = re.compile(r'^\s*extern\s+(?!"C")[^\n;]+;')
RE_C_STYLE_PTR_CAST = re.compile(r'\(\s*(?:const\s+)?[A-Z][A-Za-z0-9_:]*\s*\*+\s*\)\s*[A-Za-z_(]')
RE_C_STYLE_PRIM_PTR_CAST = re.compile(
    r'\(\s*(?:const\s+)?(?:u8|s8|u16|s16|u32|s32|u64|s64|f32|f64|float|double|int|unsigned|short|long|char)\s*\*+\s*\)\s*[A-Za-z_(]'
)
RE_REG_LOCAL = re.compile(
    r'^\s+(?:const\s+)?(?:f32|f64|float|double|u8|s8|u16|s16|u32|s32|int|unsigned|bool|BOOL|void\s*\*|[A-Z]\w*\s*\*)'
    r'\s+(?:r(?:[0-9]|[12][0-9]|3[01])|f(?:[0-9]|[12][0-9]|3[01]))\b\s*[=;,[]'
)

# Path scope of ``reinterpret_cast`` smell: project C++ only.  ``libs/nw4r`` and
# ``libs/RVL_SDK`` legitimately use ``reinterpret_cast`` as standard SDK style.
_REINTERPRET_PROJECT_ROOTS = ("src/", "include/", "libs/monolib/")
_REINTERPRET_CXX_SUFFIXES = (".cpp", ".hpp", ".h", ".inc")


def reinterpret_cast_applies(path: str | None) -> bool:
    """Is ``reinterpret_cast`` counted for *path*?  ``None`` (bare text) counts."""
    if path is None:
        return True
    p = str(path).replace("\\", "/")
    return (
        p.startswith(_REINTERPRET_PROJECT_ROOTS)
        and p.endswith(_REINTERPRET_CXX_SUFFIXES)
        and not p.endswith(".ctx.c")
    )


class Stats:
    def __init__(self):
        self.extern_c_total = 0
        self.extern_c_lbl = 0
        self.extern_c_nonlbl_decl = 0
        self.extern_c_nonlbl_def = 0
        self.extern_c_other = 0
        self.self_params = 0
        self.self_access = 0
        self.pseudo_member = 0
        self.reinterpret_cast = 0
        self.c_style_ptr_cast = 0
        self.c_style_prim_ptr_cast = 0
        self.extern_cpp_decl = 0
        self.reg_local = 0
        self.ptr_pun_deref = 0
        self.hand_vptr_call = 0
        self.ptr_to_int_cast = 0
        self.const_cast = 0
        self.pre_include_define = 0
        self.char_literal_cast = 0
        self.cpp_undef = 0
        self.hand_libc_extern = 0
        self.memset_this = 0
        self.self_assign = 0
        self.manual_dtor_call = 0
        self.raw_hex_escape_str = 0
        self.delete_void_ptr = 0
        self.void_ptr = 0
        self.void_ptr_cast = 0
        self.ptr_arith = 0
        self.deref_arith = 0
        # Curated per-expression site counts (tools/coop/ptr_sites.py). These are
        # informational spill-over fields: line-based ptr_arith/deref_arith above
        # stay the CI-gated metrics. ``*_accepted`` counts sites whose enclosing
        # function is already FULL_MATCH/EQUIVALENT_MATCH.
        self.ptr_sites = 0
        self.ptr_sites_accepted = 0
        self.ptr_sites_by_cat: dict[str, int] = {}
        self.ptr_acc_by_cat: dict[str, int] = {}
        # Curated TU-local view-struct audit (tools/coop/view_audit.py).
        self.view_total = 0
        self.view_debt = 0
        self.view_dup = 0
        self.asm_code = 0
        self.fake_stack = 0
        self.rn_params = 0
        self.goto_count = 0
        self.decomp_macro = 0
        self.pragma = 0
        self.asm_insn_shim = 0
        self.schedule_pragma = 0
        self.init_side_effect = 0
        self.if0 = 0
        self.includes = 0


def _repo_rel(path: Path) -> str | None:
    """Repo-relative posix path of *path*, or None outside the repo."""
    for p, root in ((path, ROOT), (path.resolve(), ROOT.resolve())):
        try:
            return (p if p.is_absolute() else (Path.cwd() / p)).relative_to(root).as_posix()
        except ValueError:
            continue
    return None


def scan_file(path: Path, skip_asm_bodies: bool = False) -> Stats:
    """Scan one TU for smell families.

    With ``skip_asm_bodies=True`` (used by the RVL_SDK report), lines inside
    ``asm`` function/block bodies are not counted against the C-level metrics
    (rN/self/void*/arith). Their PPC mnemonic lines (``lis r3, ...``) would
    otherwise pollute those counts; the body lines are folded into
    ``asm_code`` only. The default ``False`` keeps the game-code scan
    behaviour byte-identical.
    """
    try:
        text = path.read_text(errors="replace")
    except OSError:
        return Stats()
    s = scan_text(text, skip_asm_bodies)
    rel = _repo_rel(Path(path))
    if rel is None or not _bans.pseudo_member_applies(rel):
        s.pseudo_member = 0  # C / vendored / generated: `Prefix_name(T*)` is real there
    if rel is None or not reinterpret_cast_applies(rel):
        s.reinterpret_cast = 0  # SDK / nw4r / C: reinterpret_cast is standard style there
        s.c_style_ptr_cast = 0
        s.c_style_prim_ptr_cast = 0
    if rel is None or not _bans.pre_include_define_applies(rel):
        s.pre_include_define = 0
        s.extern_cpp_decl = 0  # headers legitimately declare externs
        s.cpp_undef = 0
    return s


def mask_block_comments(text: str) -> str:
    """Blank ``/* ... */`` comment bodies (newlines kept, so line numbers hold).

    String and character literals are skipped (``extern "C"`` and ``"/*"`` stay
    intact) and ``//`` comments are left for the per-line strip, so only text a
    block comment hides stops counting as code.
    """
    out: list[str] = []
    i, n = 0, len(text)
    while i < n:
        c = text[i]
        if c in "\"'":
            j = i + 1
            while j < n and text[j] != c and text[j] != "\n":
                j += 2 if text[j] == "\\" else 1
            out.append(text[i:j + 1])
            i = j + 1
        elif text.startswith("//", i):
            j = text.find("\n", i)
            j = n if j < 0 else j
            out.append(text[i:j])
            i = j
        elif text.startswith("/*", i):
            j = text.find("*/", i + 2)
            j = n if j < 0 else j + 2
            out.append("".join(ch if ch == "\n" else " " for ch in text[i:j]))
            i = j
        else:
            out.append(c)
            i += 1
    return "".join(out)


def scan_text(text: str, skip_asm_bodies: bool = False) -> Stats:
    """Scan raw source text (a whole TU or one function body); see scan_file."""
    s = Stats()
    raw_text = text
    text = mask_block_comments(text)
    lines = text.splitlines()
    in_extern_c = False
    in_asm = False
    amode = "brace"  # "brace" for asm fns/`asm {` bodies, "paren" for ASM_VOLATILE(
    depth = 0
    for raw in lines:
        line = raw.split("//", 1)[0]
        stripped = line.strip()
        if skip_asm_bodies:
            asm_entry = bool(RE_ASM_ENTRY.search(line))
            if not in_asm and asm_entry:
                in_asm = True
                s.asm_code += 1
                amode = "paren" if RE_ASM_PAREN.search(line) else "brace"
                depth = (line.count("(") - line.count(")")) if amode == "paren" else (
                    line.count("{") - line.count("}")
                )
                continue
            if in_asm:
                if amode == "brace":
                    depth += line.count("{") - line.count("}")
                    if stripped == "}" or depth < 0:
                        in_asm = False
                else:
                    depth += line.count("(") - line.count(")")
                    if depth <= 0:
                        in_asm = False
                continue
        if RE_EXTERN_C_BLOCK.search(line):
            in_extern_c = True
            depth = 0
            s.extern_c_total += 1
            continue
        if in_extern_c:
            depth += line.count("{") - line.count("}")
            if stripped == "}" or depth < 0:
                in_extern_c = False
                continue
        is_extern_c_line = bool(RE_EXTERN_C.search(line)) or in_extern_c
        if is_extern_c_line:
            s.extern_c_total += 1
            if RE_LBL.search(line):
                s.extern_c_lbl += 1
            elif "(" in line:
                if "{" in line or (")" in line and ") {" in raw):
                    s.extern_c_nonlbl_def += 1
                else:
                    s.extern_c_nonlbl_decl += 1
            else:
                s.extern_c_other += 1
        m = RE_INCLUDE.search(raw)
        if m:
            s.includes += 1
        if RE_VOID_PTR.search(line):
            s.void_ptr += 1
        if RE_VOID_PTR_CAST.search(line):
            s.void_ptr_cast += 1
        if RE_SELF_PARAM.search(line) or RE_PARAM_BY_NAME.search(line):
            s.self_params += 1
        if RE_SELF_ACCESS.search(line):
            s.self_access += 1
        if RE_CAST.search(line) and (RE_HEX_OFF.search(line) or RE_DEC_OFF.search(line)):
            s.ptr_arith += 1
        if RE_DEREF_ARITH.search(line):
            s.deref_arith += 1
        if RE_ASM.search(line):
            s.asm_code += 1
        if RE_FAKE_STACK.search(line):
            s.fake_stack += 1
        if RE_RN_PARAM.search(line):
            s.rn_params += 1
        if RE_GOTO.search(line):
            s.goto_count += 1
        if RE_DECOMP_MACRO.search(line):
            s.decomp_macro += 1
        if RE_PRAGMA.search(line):
            s.pragma += 1
        if RE_ASM_INSN_SHIM.search(line):
            s.asm_insn_shim += 1
        if RE_SCHEDULE_PRAGMA.search(line):
            s.schedule_pragma += 1
        if RE_IF0.search(line):
            s.if0 += 1
        if not in_extern_c and RE_EXTERN_CPP_DECL.search(line):
            s.extern_cpp_decl += 1
        if RE_REG_LOCAL.search(line):
            s.reg_local += 1
    # Multi-line pass (cast open and assignment may be on different lines);
    # block-comment bodies are already masked, `//` tails are not.
    s.init_side_effect = len(RE_INIT_SIDE_EFFECT.findall(text))
    # Path-scoped: scan_file zeroes it outside project C++ (bans.pseudo_member_applies).
    # bans masks comments itself; give it the unmasked text so counts match the land gate.
    masked = _bans.mask(raw_text)
    s.pseudo_member = _bans.pseudo_member_count(raw_text)
    # Path-scoped: scan_file zeroes it outside project C++ (reinterpret_cast_applies).
    s.reinterpret_cast = len(RE_REINTERPRET_CAST.findall(masked))
    s.c_style_ptr_cast = len(RE_C_STYLE_PTR_CAST.findall(masked))
    s.c_style_prim_ptr_cast = len(RE_C_STYLE_PRIM_PTR_CAST.findall(masked))
    s.ptr_pun_deref = len(_bans.BANS["ptr_pun_deref"].findall(masked))
    s.hand_vptr_call = len(_bans.BANS["hand_vptr_call"].findall(masked))
    s.ptr_to_int_cast = _bans.ptr_to_int_cast_count(raw_text)
    s.const_cast = len(_bans.BANS["const_cast"].findall(masked))
    s.pre_include_define = _bans.pre_include_define_count(raw_text)
    s.char_literal_cast = _bans.char_literal_cast_count(raw_text)
    s.cpp_undef = _bans.cpp_undef_count(raw_text)
    s.hand_libc_extern = _bans.hand_libc_extern_count(raw_text)
    s.memset_this = len(_bans.BANS["memset_this"].findall(masked))
    s.self_assign = len(_bans.BANS["self_assign"].findall(masked))
    s.manual_dtor_call = len(_bans.BANS["manual_dtor_call"].findall(masked))
    s.raw_hex_escape_str = _bans.raw_hex_escape_str_count(raw_text)
    s.delete_void_ptr = len(_bans.BANS["delete_void_ptr"].findall(masked))
    return s


def main() -> int:
    ap = argparse.ArgumentParser()
    ap.add_argument("paths", nargs="*", help="files or dirs; default: game-code src dirs")
    ap.add_argument("--all", action="store_true", help="include headers")
    args = ap.parse_args()

    if args.paths:
        roots = [Path(p) for p in args.paths]
    else:
        roots = [ROOT / "src" / "kyoshin", ROOT / "libs" / "monolib" / "src", ROOT / "libs" / "nw4r" / "src"]
    files = []
    for r in roots:
        if r.is_file():
            files.append(r)
        else:
            files.extend(r.rglob("*.cpp"))
            if args.all:
                files.extend(r.rglob("*.hpp"))
    files = sorted(set(files))

    rows = []
    for f in files:
        s = scan_file(f)
        rel = Path(os.path.relpath(f, ROOT))
        sev = (s.self_params + s.self_access + s.void_ptr + s.void_ptr_cast
               + s.ptr_arith + s.deref_arith + s.asm_code + s.fake_stack
               + s.rn_params + s.asm_insn_shim + s.schedule_pragma
               + s.init_side_effect)
        extern_bad = s.extern_c_nonlbl_decl + s.extern_c_nonlbl_def
        rows.append((rel, sev, s, extern_bad, s.extern_c_nonlbl_decl, s.extern_c_nonlbl_def))

    rows.sort(key=lambda r: -r[1])
    print(f"# Smell scan — {len(rows)} files\n")
    print("| TU | extC-total | extC-decl | extC-def | self | void* | ptr-arith | deref-arith | asm | rN | goto |")
    print("|---|---|---|---|---|---|---|---|---|---|---|")
    for rel, sev, s, extern_bad, d, df in rows:
        if sev == 0 and extern_bad == 0:
            continue
        print(f"| {rel} | {s.extern_c_total} | {d} | {df} | {s.self_params + s.self_access} | "
              f"{s.void_ptr + s.void_ptr_cast} | {s.ptr_arith} | {s.deref_arith} | "
              f"{s.asm_code} | {s.rn_params} | {s.goto_count} |")
    return 0


if __name__ == "__main__":
    sys.exit(main())
