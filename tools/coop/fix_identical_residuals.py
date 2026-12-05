#!/usr/bin/env python3
"""Mechanical fixer for byte-identical residual functions blocked by config metadata.

Applies verified zero-regression config fixes identified by the identical-instruction
residual diagnosis (see docs/evidence/residuals/identical_plan.md):

  - stringbase : Rename 20 .rodata string-pool lbl_eu_* symbols to @stringBase0
                 with `scope:local data:string_table` in config/{us,eu}/symbols.txt.
  - sym_size   : Fix 10 wrong `size:` / bogus `data:string_table` entries in
                 config/{us,eu}/symbols.txt (pluginEve, OSReset, OSNet,
                 snd_BiquadFilterPreset, snd_MmlParser).
  - splits     : Fix 8 section-ownership splits in config/us/splits.txt
                 (CTaskGameCf .sbss, CLib .rodata, CScn .sbss, ut_Font .data,
                 CfObjectTbox .data, snd_MmlSeqTrack .data, CfObjectColl .rodata,
                 CtrlMoveNpc/COccCulling/CTaskCulling/CMenuVision/CSuddenCommu .bss).
  - config_yml : Fix 1 R_PPC_ADDR16_HI -> R_PPC_ADDR16_HA reloc override in
                 config/us/config.yml (UnkClass_80460C34::inflate @ 0x80464F94).

Dry-run is the default; pass --apply to write files atomically under the
repo-wide symbols lock (build/.symbols_edit.lock).
"""
from __future__ import annotations

import argparse
import contextlib
import dataclasses
import difflib
import fcntl
import json
import os
import re
import sys
from pathlib import Path

ROOT_DEFAULT = Path(__file__).resolve().parents[2]
CATEGORIES = ("stringbase", "sym_size", "splits", "config_yml")

# ---------------------------------------------------------------------------
# 1. .rodata @stringBase0 renames (US & EU share identical DOL addresses)
# ---------------------------------------------------------------------------
STRINGBASE_TARGETS: tuple[tuple[str, str, str], ...] = (
    ("lbl_eu_8051399C", "0x8051399C", "main/kyoshin/CBattery"),
    ("lbl_eu_80503E14", "0x80503E14", "main/kyoshin/CSimpleEveTalkWin"),
    ("lbl_eu_8050624C", "0x8050624C", "main/kyoshin/CSortMenu"),
    ("lbl_eu_8050A478", "0x8050A478", "main/kyoshin/CSysWin"),
    ("lbl_eu_8050FD6C", "0x8050FD6C", "main/kyoshin/CSysWinSave"),
    ("lbl_eu_804FFCA4", "0x804FFCA4", "main/kyoshin/CTalkWindow"),
    ("lbl_eu_80510290", "0x80510290", "main/kyoshin/CTutorial"),
    ("lbl_eu_80510B78", "0x80510B78", "main/kyoshin/CTutorialList"),
    ("lbl_eu_804FC134", "0x804FC134", "main/kyoshin/cf/object/CfObjectColl"),
    ("lbl_eu_804FC168", "0x804FC168", "main/kyoshin/cf/object/CfObjectEne"),
    ("lbl_eu_804FC580", "0x804FC580", "main/kyoshin/cf/object/CfObjectNpc"),
    ("lbl_eu_8051088C", "0x8051088C", "main/kyoshin/menu/CMenuBattleChain"),
    ("lbl_eu_8050E6F8", "0x8050E6F8", "main/kyoshin/menu/CMenuBattleEnd"),
    ("lbl_eu_80509A10", "0x80509A10", "main/kyoshin/menu/CMenuQstCnt"),
    ("lbl_eu_805013C8", "0x805013C8", "main/kyoshin/menu/CMenuUpdate"),
    ("lbl_eu_8050FD98", "0x8050FD98", "main/kyoshin/realtimeevt/CREvtMovie"),
    ("lbl_eu_80522AD0", "0x80522AD0", "main/monolib/src/device/CDevice"),
    ("lbl_eu_80524090", "0x80524090", "main/monolib/src/scn/CScn"),
    ("lbl_eu_80523FE0", "0x80523FE0", "main/monolib/src/scn/CScnRootNw4r"),
    ("lbl_eu_80522F88", "0x80522F88", "main/monolib/src/lib/CLib"),
)

# ---------------------------------------------------------------------------
# 2. symbols.txt wrong size: / bogus data:string_table fixes (US & EU)
# ---------------------------------------------------------------------------
SYM_SIZE_FIXES: tuple[tuple[str, str, str], ...] = (
    (
        "pluginEve @1254 float size 2 -> 4",
        "@1254 = .sdata2:0x80665DF8; // type:object size:0x2 align:4 data:float",
        "@1254 = .sdata2:0x80665DF8; // type:object size:0x4 align:4 data:float",
    ),
    (
        "pluginEve @1255 float size 3 -> 4",
        "@1255 = .sdata2:0x80665DFC; // type:object size:0x3 align:4 data:float",
        "@1255 = .sdata2:0x80665DFC; // type:object size:0x4 align:4 data:float",
    ),
    (
        "OSReset lbl_80552AFC string_table 0x60 -> string 0x29",
        "lbl_80552AFC = .data:0x8054F41C; // type:object size:0x60 scope:local align:4 data:string_table",
        "lbl_80552AFC = .data:0x8054F41C; // type:object size:0x29 scope:local align:4 data:string",
    ),
    (
        "OSReset lbl_80552B5C string_table 0x180 -> string 0x2F",
        "lbl_80552B5C = .data:0x8054F47C; // type:object size:0x180 scope:local align:4 data:string_table",
        "lbl_80552B5C = .data:0x8054F47C; // type:object size:0x2F scope:local align:4 data:string",
    ),
    (
        "OSReset lbl_80552CDC string_table 0x7C -> string 0x3B",
        "lbl_80552CDC = .data:0x8054F5FC; // type:object size:0x7C scope:local align:4 data:string_table",
        "lbl_80552CDC = .data:0x8054F5FC; // type:object size:0x3B scope:local align:4 data:string",
    ),
    (
        "OSNet lbl_8055EDF0 string_table 0x5C -> string 0x14",
        "lbl_8055EDF0 = .data:0x8055B710; // type:object size:0x5C scope:local align:4 data:string_table",
        "lbl_8055EDF0 = .data:0x8055B710; // type:object size:0x14 scope:local align:4 data:string",
    ),
    (
        "OSNet lbl_8055EE4C string_table 0x34 -> string 0x1A",
        "lbl_8055EE4C = .data:0x8055B76C; // type:object size:0x34 scope:local align:4 data:string_table",
        "lbl_8055EE4C = .data:0x8055B76C; // type:object size:0x1A scope:local align:4 data:string",
    ),
    (
        "snd_BiquadFilterPreset Bpf1024 coefTable size 0x3A4 -> 0x3A2",
        "coefTable__Q44nw4r3snd6detail19BiquadFilterBpf1024 = .rodata:0x8051F4F8; // type:object size:0x3A4",
        "coefTable__Q44nw4r3snd6detail19BiquadFilterBpf1024 = .rodata:0x8051F4F8; // type:object size:0x3A2",
    ),
    (
        "snd_BiquadFilterPreset Bpf2048 coefTable size 0x3A4 -> 0x3A2",
        "coefTable__Q44nw4r3snd6detail19BiquadFilterBpf2048 = .rodata:0x8051F89C; // type:object size:0x3A4",
        "coefTable__Q44nw4r3snd6detail19BiquadFilterBpf2048 = .rodata:0x8051F89C; // type:object size:0x3A2",
    ),
    (
        "snd_MmlParser lbl_eu_806634E0 size 0x8 -> 0x1 data:string",
        "lbl_eu_806634E0 = .sdata:0x806634E0; // type:object size:0x8",
        "lbl_eu_806634E0 = .sdata:0x806634E0; // type:object size:0x1 data:string",
    ),
)

# ---------------------------------------------------------------------------
# 3. config/us/splits.txt section-ownership moves (literal block pairs)
# ---------------------------------------------------------------------------
SPLITS_LITERAL_FIXES: tuple[tuple[str, tuple[tuple[str, str], ...]], ...] = (
    (
        "CTaskGame -> CTaskGameCf .sbss 0x80663d38..0x80663d40",
        (
            (
                "\t.sbss        start:0x80663d18 end:0x80663d40\n",
                "\t.sbss        start:0x80663d18 end:0x80663d38\n",
            ),
            (
                "kyoshin/cf/CTaskGameCf.cpp:\n"
                "\textab       start:0x80006E78 end:0x80006ED8\n"
                "\textabindex  start:0x80021C1C end:0x80021CAC\n"
                "\t.text       start:0x80044704 end:0x80045058\n"
                "\n",
                "kyoshin/cf/CTaskGameCf.cpp:\n"
                "\textab       start:0x80006E78 end:0x80006ED8\n"
                "\textabindex  start:0x80021C1C end:0x80021CAC\n"
                "\t.text       start:0x80044704 end:0x80045058\n"
                "\t.sbss       start:0x80663D38 end:0x80663D40\n"
                "\n",
            ),
        ),
    ),
    (
        "CException -> CLib .rodata 0x80522F88..0x80522FD8",
        (
            (
                "\t.rodata\tstart:0x80522F70 end:0x80522FD8",
                "\t.rodata\tstart:0x80522F70 end:0x80522F88",
            ),
            (
                "monolib/src/lib/CLib.cpp:\n"
                "\t.data\tstart:0x8056CDA0 end:0x8056CE58",
                "monolib/src/lib/CLib.cpp:\n"
                "\t.data\tstart:0x8056CDA0 end:0x8056CE58\n"
                "\t.rodata\tstart:0x80522F88 end:0x80522FD8",
            ),
        ),
    ),
    (
        "CScnTexWorkMan -> CScn .sbss 0x80665908..0x80665910",
        (
            (
                "\t.sbss\tstart:0x806658E8 end:0x80665910",
                "\t.sbss\tstart:0x806658E8 end:0x80665908",
            ),
            (
                "monolib/src/scn/CScn.cpp:\n"
                "\textab       start:0x8001F2BC end:0x8001F370\n"
                "\textabindex  start:0x80036EBC end:0x80036F7C\n"
                "\t.text       start:0x80499CA0 end:0x8049ABF0\n"
                "\t.rodata     start:0x80524090 end:0x805240A0\n"
                "\t.data       start:0x8056E8D0 end:0x8056E9A8\n"
                "\t.sdata2     start:0x8066aab0 end:0x8066aac0",
                "monolib/src/scn/CScn.cpp:\n"
                "\textab       start:0x8001F2BC end:0x8001F370\n"
                "\textabindex  start:0x80036EBC end:0x80036F7C\n"
                "\t.text       start:0x80499CA0 end:0x8049ABF0\n"
                "\t.rodata     start:0x80524090 end:0x805240A0\n"
                "\t.data       start:0x8056E8D0 end:0x8056E9A8\n"
                "\t.sbss       start:0x80665908 end:0x80665910\n"
                "\t.sdata2     start:0x8066aab0 end:0x8066aac0",
            ),
        ),
    ),
    (
        "ut_CharStrmReader -> ut_Font + ut_RomFont .data 0x8056ae30..0x8056ae6c",
        (
            (
                "nw4r/src/ut/ut_CharStrmReader.cpp:\n"
                "\t.text       start:0x8042D954 end:0x8042DA64\n"
                "\n"
                "\t.data        start:0x8056ae30 end:0x8056ae6c",
                "nw4r/src/ut/ut_CharStrmReader.cpp:\n"
                "\t.text       start:0x8042D954 end:0x8042DA64",
            ),
            (
                "nw4r/src/ut/ut_Font.cpp:\n"
                "\t.text       start:0x8042E330 end:0x8042E3D8\n"
                "\n"
                "nw4r/src/ut/ut_RomFont.cpp:\n"
                "\t.text       start:0x8042E3D8 end:0x8042EA0C\n"
                "\n"
                "\t.data        start:0x8056ae6c end:0x8056af34",
                "nw4r/src/ut/ut_Font.cpp:\n"
                "\t.text       start:0x8042E330 end:0x8042E3D8\n"
                "\t.data       start:0x8056ae30 end:0x8056ae60\n"
                "\n"
                "nw4r/src/ut/ut_RomFont.cpp:\n"
                "\t.text       start:0x8042E3D8 end:0x8042EA0C\n"
                "\n"
                "\t.data        start:0x8056ae60 end:0x8056af34",
            ),
        ),
    ),
    (
        "CfResTboxImpl -> CfObjectTbox .data 0x80534F70..0x805351E0",
        (
            (
                "kyoshin/cf/object/CfObjectTbox.cpp:\n"
                "\textab       start:0x80012498 end:0x800124D8\n"
                "\textabindex  start:0x8002C800 end:0x8002C824\n"
                "\t.text       start:0x801FA970 end:0x801FAAF0\n"
                "\n"
                "kyoshin/cf/CfResTboxImpl.cpp:\n"
                "\textab       start:0x800124D8 end:0x80012500\n"
                "\textabindex  start:0x8002C824 end:0x8002C860\n"
                "\t.text       start:0x801FAAF0 end:0x801FAF94\n"
                "\n"
                "\t.data        start:0x80534F70 end:0x80535288",
                "kyoshin/cf/object/CfObjectTbox.cpp:\n"
                "\textab       start:0x80012498 end:0x800124D8\n"
                "\textabindex  start:0x8002C800 end:0x8002C824\n"
                "\t.text       start:0x801FA970 end:0x801FAAF0\n"
                "\t.data       start:0x80534F70 end:0x805351E0\n"
                "\n"
                "kyoshin/cf/CfResTboxImpl.cpp:\n"
                "\textab       start:0x800124D8 end:0x80012500\n"
                "\textabindex  start:0x8002C824 end:0x8002C860\n"
                "\t.text       start:0x801FAAF0 end:0x801FAF94\n"
                "\n"
                "\t.data        start:0x805351E0 end:0x80535288",
            ),
        ),
    ),
    (
        "CtrlMoveNpc -> COccCulling/CTaskCulling/CMenuVision/CSuddenCommu .bss 0x805757f0..0x80575918",
        (
            (
                "kyoshin/cf/CtrlMoveNpc.cpp:\n"
                "\textab       start:0x8000F5F4 end:0x8000F624\n"
                "\textabindex  start:0x8002A6AC end:0x8002A6F4\n"
                "\t.text       start:0x801A0DAC end:0x801A156C\n"
                "\n"
                "\t.bss        start:0x805757e0 end:0x80575918",
                "kyoshin/cf/CtrlMoveNpc.cpp:\n"
                "\textab       start:0x8000F5F4 end:0x8000F624\n"
                "\textabindex  start:0x8002A6AC end:0x8002A6F4\n"
                "\t.text       start:0x801A0DAC end:0x801A156C\n"
                "\n"
                "\t.bss        start:0x805757e0 end:0x805757f0",
            ),
            (
                "kyoshin/COccCulling.cpp:\n"
                "\textab       start:0x8000F6CC end:0x8000F748\n"
                "\textabindex  start:0x8002A73C end:0x8002A7A8\n"
                "\t.text       start:0x801A1BC0 end:0x801A2F80\n"
                "\t.ctors      start:0x804FA030 end:0x804FA034\n"
                "\n"
                "\t.sdata2        start:0x80667c88 end:0x80667ca0",
                "kyoshin/COccCulling.cpp:\n"
                "\textab       start:0x8000F6CC end:0x8000F748\n"
                "\textabindex  start:0x8002A73C end:0x8002A7A8\n"
                "\t.text       start:0x801A1BC0 end:0x801A2F80\n"
                "\t.ctors      start:0x804FA030 end:0x804FA034\n"
                "\t.bss        start:0x805757F0 end:0x80575820\n"
                "\n"
                "\t.sdata2        start:0x80667c88 end:0x80667ca0",
            ),
            (
                "kyoshin/cf/CTaskCulling.cpp:\n"
                "\textab       start:0x8000F828 end:0x8000F8FC\n"
                "\textabindex  start:0x8002A814 end:0x8002A88C\n"
                "\t.text       start:0x801A40EC end:0x801A47F8\n"
                "\t.ctors      start:0x804FA034 end:0x804FA038\n"
                "\n"
                "\t.data        start:0x80532fe0 end:0x80533128",
                "kyoshin/cf/CTaskCulling.cpp:\n"
                "\textab       start:0x8000F828 end:0x8000F8FC\n"
                "\textabindex  start:0x8002A814 end:0x8002A88C\n"
                "\t.text       start:0x801A40EC end:0x801A47F8\n"
                "\t.ctors      start:0x804FA034 end:0x804FA038\n"
                "\t.bss        start:0x80575820 end:0x80575858\n"
                "\n"
                "\t.data        start:0x80532fe0 end:0x80533128",
            ),
            (
                "kyoshin/menu/CMenuVision.cpp:\n"
                "\textab       start:0x8000FC1C end:0x8000FCF4\n"
                "\textabindex  start:0x8002AB5C end:0x8002ABEC\n"
                "\t.text       start:0x801AD534 end:0x801B1550\n"
                "\t.ctors      start:0x804FA038 end:0x804FA03C\n"
                "\n"
                "\t.data        start:0x805334A0 end:0x80533638",
                "kyoshin/menu/CMenuVision.cpp:\n"
                "\textab       start:0x8000FC1C end:0x8000FCF4\n"
                "\textabindex  start:0x8002AB5C end:0x8002ABEC\n"
                "\t.text       start:0x801AD534 end:0x801B1550\n"
                "\t.ctors      start:0x804FA038 end:0x804FA03C\n"
                "\t.bss        start:0x80575858 end:0x80575870\n"
                "\n"
                "\t.data        start:0x805334A0 end:0x80533638",
            ),
            (
                "kyoshin/cf/CSuddenCommu.cpp:\n"
                "\textab       start:0x80010044 end:0x80010170\n"
                "\textabindex  start:0x8002ADFC end:0x8002AF40\n"
                "\t.text       start:0x801BBA44 end:0x801BE330\n"
                "\t.ctors      start:0x804FA040 end:0x804FA044\n"
                "\n"
                "\t.data        start:0x805339c0 end:0x80533a98",
                "kyoshin/cf/CSuddenCommu.cpp:\n"
                "\textab       start:0x80010044 end:0x80010170\n"
                "\textabindex  start:0x8002ADFC end:0x8002AF40\n"
                "\t.text       start:0x801BBA44 end:0x801BE330\n"
                "\t.ctors      start:0x804FA040 end:0x804FA044\n"
                "\t.bss        start:0x80575870 end:0x80575918\n"
                "\n"
                "\t.data        start:0x805339c0 end:0x80533a98",
            ),
        ),
    ),
)

# ---------------------------------------------------------------------------
# 4. config/us/config.yml reloc override
# ---------------------------------------------------------------------------
CONFIG_YML_FIXES: tuple[tuple[str, str, str], ...] = (
    (
        "UnkClass_80460C34::inflate 0x80464F94 reloc hi -> ha",
        "#CLibVM\n- source: .text:0x80464F94\n  type: hi\n  target: lbl_80526B70",
        "#CLibVM\n- source: .text:0x80464F94\n  type: ha\n  target: lbl_80526B70",
    ),
)


@dataclasses.dataclass
class ChangeRecord:
    category: str
    file: str
    description: str
    status: str  # "changed" | "already_applied" | "missing"


@contextlib.contextmanager
def _symbols_lock(root: Path):
    lock_path = root / "build" / ".symbols_edit.lock"
    lock_path.parent.mkdir(parents=True, exist_ok=True)
    with open(lock_path, "w") as fh:
        fcntl.flock(fh, fcntl.LOCK_EX)
        try:
            yield
        finally:
            fcntl.flock(fh, fcntl.LOCK_UN)


def _write_atomic(path: Path, text: str) -> None:
    tmp = path.with_name(path.name + ".fix_identical_tmp")
    with open(tmp, "w", encoding="utf-8", newline="\n") as fh:
        fh.write(text)
    os.replace(tmp, path)


def _apply_stringbase_text(text: str, rel_file: str) -> tuple[str, list[ChangeRecord]]:
    lines = text.splitlines()
    had_trailing_nl = text.endswith("\n")
    records: list[ChangeRecord] = []

    by_addr: dict[int, int] = {}
    for idx, line in enumerate(lines):
        m = re.match(r"^(\S+)\s*=\s*\.rodata:(0x[0-9A-Fa-f]+);(.*)$", line)
        if m:
            by_addr[int(m.group(2), 16)] = idx

    for old_name, addr_str, unit in STRINGBASE_TARGETS:
        addr = int(addr_str, 16)
        idx = by_addr.get(addr)
        desc = f"{old_name} ({addr_str}, {unit}) -> @stringBase0 scope:local data:string_table"
        if idx is None:
            records.append(ChangeRecord("stringbase", rel_file, desc, "missing"))
            continue
        line = lines[idx]
        m = re.match(r"^(\S+)\s*=\s*\.rodata:(0x[0-9A-Fa-f]+);(.*)$", line)
        assert m is not None
        cur_name, cur_addr, rest = m.group(1), m.group(2), m.group(3).rstrip()
        if cur_name == "@stringBase0" and "scope:local" in rest and "data:string_table" in rest:
            records.append(ChangeRecord("stringbase", rel_file, desc, "already_applied"))
            continue
        if cur_name != old_name:
            records.append(ChangeRecord("stringbase", rel_file, desc, "missing"))
            continue
        new_rest = rest
        if "scope:local" not in new_rest:
            new_rest += " scope:local"
        if "data:string_table" not in new_rest:
            new_rest += " data:string_table"
        lines[idx] = f"@stringBase0 = .rodata:{cur_addr};{new_rest}"
        records.append(ChangeRecord("stringbase", rel_file, desc, "changed"))

    new_text = "\n".join(lines) + ("\n" if had_trailing_nl else "")
    return new_text, records


def _apply_sym_size_text(text: str, rel_file: str) -> tuple[str, list[ChangeRecord]]:
    records: list[ChangeRecord] = []
    cur = text
    for desc, old, new in SYM_SIZE_FIXES:
        if old in cur:
            cur = cur.replace(old, new, 1)
            records.append(ChangeRecord("sym_size", rel_file, desc, "changed"))
        elif new in cur:
            records.append(ChangeRecord("sym_size", rel_file, desc, "already_applied"))
        else:
            records.append(ChangeRecord("sym_size", rel_file, desc, "missing"))
    return cur, records


# Later landings refined some literal fixes (e.g. the Font family moved on to
# real vtables and split RomFont/ResFontBase further), so the literal "new" text
# no longer appears verbatim. These patterns recognise the refined state as
# applied.
SPLITS_APPLIED_PATTERNS: dict[str, tuple[str, ...]] = {
    "ut_CharStrmReader -> ut_Font + ut_RomFont .data 0x8056ae30..0x8056ae6c": (
        r"nw4r/src/ut/ut_CharStrmReader\.cpp:\n\t\.text[^\n]*\n\n(?!\t)",
        r"nw4r/src/ut/ut_Font\.cpp:\n\t\.text[^\n]*\n\t\.data\s+start:0x8056ae30 end:0x8056ae60",
        r"nw4r/src/ut/ut_RomFont\.cpp:\n\t\.text[^\n]*\n\t\.data\s+start:0x8056ae60 ",
    ),
}


def _apply_splits_text(text: str, rel_file: str) -> tuple[str, list[ChangeRecord]]:
    records: list[ChangeRecord] = []
    cur = text

    for desc, pairs in SPLITS_LITERAL_FIXES:
        if all(old in cur for old, _ in pairs):
            for old, new in pairs:
                cur = cur.replace(old, new, 1)
            records.append(ChangeRecord("splits", rel_file, desc, "changed"))
        elif all(new in cur for _, new in pairs) or (
            desc in SPLITS_APPLIED_PATTERNS
            and all(re.search(pat, cur, re.I | re.S) for pat in SPLITS_APPLIED_PATTERNS[desc])
        ):
            records.append(ChangeRecord("splits", rel_file, desc, "already_applied"))
        else:
            records.append(ChangeRecord("splits", rel_file, desc, "missing"))

    # snd_MmlParser -> snd_MmlSeqTrack .data 0x8056AAC0..0x8056AAE8
    mml_desc = "snd_MmlParser -> snd_MmlSeqTrack .data 0x8056AAC0..0x8056AAE8"
    has_old_mml = bool(re.search(r"\.data\s+start:0x8056a890 end:0x8056aae8", cur, re.I))
    has_new_mml = (
        bool(re.search(r"\.data\s+start:0x8056a890 end:0x8056aac0", cur, re.I))
        and bool(re.search(r"snd_MmlSeqTrack\.cpp:.*?\.data\s+start:0x8056aac0 end:0x8056aae8", cur, re.I | re.S))
    )
    m_seq = re.search(r"(nw4r/src/snd/snd_MmlSeqTrack\.cpp:\n\t\.text[^\n]+)", cur)
    if has_old_mml and m_seq is not None:
        cur, n = re.subn(
            r"(\.data\s+start:0x8056a890 )end:0x8056aae8",
            r"\1end:0x8056aac0",
            cur,
            count=1,
            flags=re.I,
        )
        assert n == 1
        cur = cur.replace(
            m_seq.group(1),
            m_seq.group(1) + "\n\t.data       start:0x8056AAC0 end:0x8056AAE8",
            1,
        )
        records.append(ChangeRecord("splits", rel_file, mml_desc, "changed"))
    elif has_new_mml:
        records.append(ChangeRecord("splits", rel_file, mml_desc, "already_applied"))
    else:
        records.append(ChangeRecord("splits", rel_file, mml_desc, "missing"))

    # CfObjectColl -> CfCollCapsuleImpl .rodata 0x804FC0F8..0x804FC134
    coll_desc = "CfObjectColl -> CfCollCapsuleImpl .rodata 0x804FC0F8..0x804FC134"
    old_coll_pat = r"(CfObjectColl\.cpp:.*?\.rodata\s+)start:0x804FC0F8( end:0x804FC148)"
    new_coll_pat = r"CfObjectColl\.cpp:.*?\.rodata\s+start:0x804FC134 end:0x804FC148"
    m_cap = re.search(
        r"(kyoshin/cf/CfCollCapsuleImpl\.cpp:\n(?:\t[^\n]+\n|\n)+?)(?=kyoshin/cf/object/CfObjectColl\.cpp:)",
        cur,
    )
    if re.search(old_coll_pat, cur, re.S | re.I) and m_cap is not None:
        cur, n = re.subn(old_coll_pat, r"\1start:0x804FC134\2", cur, count=1, flags=re.S | re.I)
        assert n == 1
        cur = cur.replace(
            m_cap.group(1),
            m_cap.group(1).rstrip("\n") + "\n\t.rodata     start:0x804FC0F8 end:0x804FC134\n",
            1,
        )
        records.append(ChangeRecord("splits", rel_file, coll_desc, "changed"))
    elif re.search(new_coll_pat, cur, re.S | re.I) and (
        m_cap is not None and re.search(r"\.rodata\s+start:0x804FC0F8 end:0x804FC134", m_cap.group(1), re.I)
    ):
        records.append(ChangeRecord("splits", rel_file, coll_desc, "already_applied"))
    else:
        records.append(ChangeRecord("splits", rel_file, coll_desc, "missing"))

    return cur, records


def _apply_config_yml_text(text: str, rel_file: str) -> tuple[str, list[ChangeRecord]]:
    records: list[ChangeRecord] = []
    cur = text
    for desc, old, new in CONFIG_YML_FIXES:
        if old in cur:
            cur = cur.replace(old, new, 1)
            records.append(ChangeRecord("config_yml", rel_file, desc, "changed"))
        elif new in cur:
            records.append(ChangeRecord("config_yml", rel_file, desc, "already_applied"))
        else:
            records.append(ChangeRecord("config_yml", rel_file, desc, "missing"))
    return cur, records


def compute_plan(
    root: Path,
    categories: set[str],
    regions: tuple[str, ...] = ("us", "eu"),
) -> tuple[dict[Path, tuple[str, str]], list[ChangeRecord]]:
    """Compute planned file updates without touching disk."""
    file_states: dict[Path, tuple[str, str]] = {}
    records: list[ChangeRecord] = []

    def load(rel: str) -> tuple[Path, str] | None:
        p = root / rel
        if not p.is_file():
            return None
        if p not in file_states:
            orig = p.read_text(encoding="utf-8")
            file_states[p] = (orig, orig)
        return p, file_states[p][1]

    if "stringbase" in categories or "sym_size" in categories:
        for reg in regions:
            rel = f"config/{reg}/symbols.txt"
            loaded = load(rel)
            if loaded is None:
                continue
            p, cur = loaded
            if "stringbase" in categories:
                cur, recs = _apply_stringbase_text(cur, rel)
                records.extend(recs)
            if "sym_size" in categories:
                cur, recs = _apply_sym_size_text(cur, rel)
                records.extend(recs)
            file_states[p] = (file_states[p][0], cur)

    if "splits" in categories:
        rel = "config/us/splits.txt"
        loaded = load(rel)
        if loaded is not None:
            p, cur = loaded
            cur, recs = _apply_splits_text(cur, rel)
            records.extend(recs)
            file_states[p] = (file_states[p][0], cur)

    if "config_yml" in categories:
        rel = "config/us/config.yml"
        loaded = load(rel)
        if loaded is not None:
            p, cur = loaded
            cur, recs = _apply_config_yml_text(cur, rel)
            records.extend(recs)
            file_states[p] = (file_states[p][0], cur)

    return file_states, records


def run_fixes(
    root: Path,
    categories: set[str],
    apply: bool = False,
    regions: tuple[str, ...] = ("us", "eu"),
) -> tuple[dict[Path, tuple[str, str]], list[ChangeRecord], list[Path]]:
    """Compute and optionally apply fixes atomically under the symbols lock."""
    written: list[Path] = []
    if not apply:
        file_states, records = compute_plan(root, categories, regions=regions)
        return file_states, records, written

    with _symbols_lock(root):
        file_states, records = compute_plan(root, categories, regions=regions)
        for path, (orig, new) in file_states.items():
            if new != orig:
                _write_atomic(path, new)
                written.append(path)
    return file_states, records, written


def main(argv: list[str] | None = None) -> int:
    ap = argparse.ArgumentParser(
        description="Fix mechanical config metadata for byte-identical residual functions."
    )
    mode = ap.add_mutually_exclusive_group()
    mode.add_argument(
        "--dry-run",
        action="store_true",
        default=True,
        help="Show planned changes without modifying any files (default).",
    )
    mode.add_argument(
        "--apply",
        action="store_true",
        help="Apply planned changes atomically under build/.symbols_edit.lock.",
    )
    ap.add_argument(
        "--root",
        type=Path,
        default=ROOT_DEFAULT,
        help="Repository root (default: repo containing this script).",
    )
    ap.add_argument(
        "--category",
        choices=("all", *CATEGORIES),
        action="append",
        help="Limit to one or more categories (default: all).",
    )
    ap.add_argument(
        "--diff",
        action="store_true",
        help="Print unified diff of planned file changes.",
    )
    ap.add_argument(
        "--json",
        action="store_true",
        help="Emit machine-readable JSON summary.",
    )
    args = ap.parse_args(argv)

    cats = set(CATEGORIES) if (not args.category or "all" in args.category) else set(args.category)
    apply_mode = bool(args.apply)
    file_states, records, written = run_fixes(args.root, cats, apply=apply_mode)

    counts = {
        "changed": sum(1 for r in records if r.status == "changed"),
        "already_applied": sum(1 for r in records if r.status == "already_applied"),
        "missing": sum(1 for r in records if r.status == "missing"),
    }

    if args.json:
        payload = {
            "mode": "apply" if apply_mode else "dry-run",
            "root": str(args.root),
            "categories": sorted(cats),
            "counts": counts,
            "files_written": [str(p.relative_to(args.root)) for p in written],
            "records": [dataclasses.asdict(r) for r in records],
        }
        print(json.dumps(payload, indent=2))
        return 0 if counts["missing"] == 0 else 1

    label = "APPLIED" if apply_mode else "DRY-RUN"
    print(
        f"[{label}] changed={counts['changed']} "
        f"already_applied={counts['already_applied']} "
        f"missing={counts['missing']}"
    )
    by_cat: dict[str, dict[str, int]] = {}
    for r in records:
        d = by_cat.setdefault(r.category, {"changed": 0, "already_applied": 0, "missing": 0})
        d[r.status] += 1
    for cat in CATEGORIES:
        if cat in by_cat:
            d = by_cat[cat]
            print(
                f"  {cat:12s}: changed={d['changed']} "
                f"already_applied={d['already_applied']} missing={d['missing']}"
            )
    for r in records:
        if r.status == "missing":
            print(f"  MISSING [{r.category}] {r.file}: {r.description}")

    if args.diff:
        for path, (orig, new) in sorted(file_states.items()):
            if orig != new:
                rel = str(path.relative_to(args.root))
                diff_lines = difflib.unified_diff(
                    orig.splitlines(keepends=True),
                    new.splitlines(keepends=True),
                    fromfile=f"a/{rel}",
                    tofile=f"b/{rel}",
                    n=2,
                )
                sys.stdout.writelines(diff_lines)

    return 0 if counts["missing"] == 0 else 1


if __name__ == "__main__":
    raise SystemExit(main())
