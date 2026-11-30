"""Generate docs/evidence/floatpool/poolflip_plan.json for the 19 flip-ready units (float_pool.md §5.2).

Uses docs/evidence/floatpool/{census,classify}.json, build/us/{obj,src}/*.o (via
pooldump/census Obj), and build/us/report.json. Outputs the same schema as
docs/evidence/regalloc/regalloc_plan.json so `wave select --pool plan` and
`wave prep` consume it directly.

Usage:
    .venv/bin/python3 tools/coop/floatpool/gen_poolflip_plan.py
"""
from __future__ import annotations

import json
import re
import struct
import sys
from pathlib import Path

ROOT = Path(__file__).resolve().parents[3]
if str(ROOT) not in sys.path:
    sys.path.insert(0, str(ROOT))

from tools.coop.floatpool import pooldump
from tools.coop.floatpool.census import Obj
from tools.coop.land import pack

EVIDENCE_DIR = ROOT / "docs" / "evidence" / "floatpool"
OUT_PATH = EVIDENCE_DIR / "poolflip_plan.json"

# The 19 flip-ready units listed in docs/design/float_pool.md §5.2 (in §5.2 order).
FLIP_READY_UNITS = [
    "main/kyoshin/cf/CArtsParam",
    "main/kyoshin/cf/CTaskREvtSequence",
    "main/kyoshin/cf/code_8018F8D8",
    "main/kyoshin/COccCulling",
    "main/kyoshin/code_801A929C",
    "main/kyoshin/CPartyStateWin",
    "main/kyoshin/CEquipChange",
    "main/kyoshin/CItemBoxGridSubMenu",
    "main/kyoshin/CPresentWin",
    "main/kyoshin/menu/code_80231950",
    "main/kyoshin/code_8027513C",
    "main/kyoshin/code_8028130C",
    "main/nw4r/src/g3d/g3d_draw",
    "main/nw4r/src/snd/snd_SoundArchivePlayer",
    "main/nw4r/src/snd/snd_StrmPlayer",
    "main/nw4r/src/ut/ut_CharWriter",
    "main/monolib/src/math/CQuat",
    "main/monolib/src/core/CViewFrame",
    "main/monolib/src/scn/CScnVirtualLight",
]

PLAN_TITLE = "Plan diagnosis (float-pool .sdata2 flip)"
PLAN_RULE = (
    "No lost ✓ in the unit, the unit's .sdata2 equals retail up to linker padding, "
    "extern lines and `__declspec(section \".sdata2\")` definitions for those slots removed, "
    "cross-TU named globals untouched. Honest source only (PLAN.md §17): replace each TU-local "
    ".sdata2 extern slot with its typed literal (or normal C++ int-to-float cast for 0x43300000* "
    "magic doubles); never add new labels or forced sections."
)

MAGIC_SIGNED = bytes.fromhex("4330000080000000")
MAGIC_UNSIGNED = bytes.fromhex("4330000000000000")


def _shortest_f32_literal(raw4: bytes) -> str:
    """Return the shortest C float literal whose IEEE-754 f32 encoding equals *raw4*."""
    u = struct.unpack(">I", raw4)[0]
    if u == 0x00000000:
        return "0.0f"
    if u == 0x80000000:
        return "-0.0f"
    f = struct.unpack(">f", raw4)[0]
    # Check common exact fractions like 1.0f / 255.0f if exact? Keep numeric literals unambiguous;
    # try shortest decimal representations from 1..9 significant digits.
    for prec in range(1, 10):
        s = f"{f:.{prec}g}"
        try:
            if struct.pack(">f", float(s)) == raw4:
                if "." not in s and "e" not in s and "E" not in s:
                    s += ".0"
                return s + "f"
        except OverflowError:
            continue
    s = repr(f)
    if "." not in s and "e" not in s and "E" not in s:
        s += ".0"
    return s + "f"


def _shortest_f64_literal(raw8: bytes) -> str:
    d = struct.unpack(">d", raw8)[0]
    s = repr(d)
    if "." not in s and "e" not in s and "E" not in s:
        s += ".0"
    return s


def _is_plausible_f32(raw4: bytes) -> bool:
    u = struct.unpack(">I", raw4)[0]
    if u in (0x00000000, 0x80000000):
        return True
    exp = (u >> 23) & 0xFF
    # Normal floats roughly in [1e-12, 1e12] have biased exponents in [87, 167].
    return 87 <= exp <= 167


def _describe_slot(idx: int, total: int, off: int, sz: int, name: str, data: bytes) -> dict:
    raw = data[off:off + sz]
    raw_hex = "0x" + raw.hex()
    if sz == 4:
        if _is_plausible_f32(raw):
            lit = _shortest_f32_literal(raw)
            return {
                "name": name,
                "offset": f"+0x{off:x}",
                "size": sz,
                "raw_hex": raw_hex,
                "kind": "f32",
                "literal": lit,
                "replacement": f"`{name}` (+0x{off:x}, sz=4, {raw_hex}) -> `{lit}` (f32)",
            }
        # Non-float 4-byte constant (e.g. packed u8[4] or u32 table in .sdata2)
        bytes_init = ", ".join(f"0x{b:02X}" for b in raw)
        return {
            "name": name,
            "offset": f"+0x{off:x}",
            "size": sz,
            "raw_hex": raw_hex,
            "kind": "const_u32_or_u8_4",
            "literal": f"0x{raw.hex().upper()}u / {{{bytes_init}}}",
            "replacement": (
                f"`{name}` (+0x{off:x}, sz=4, {raw_hex}) -> TU-local const data "
                f"`0x{raw.hex().upper()}u` / `{{ {bytes_init} }}` (non-float 4B .sdata2 word)"
            ),
        }
    if sz == 8:
        if raw == MAGIC_SIGNED:
            return {
                "name": name,
                "offset": f"+0x{off:x}",
                "size": sz,
                "raw_hex": raw_hex,
                "kind": "magic_s32_to_float",
                "literal": "(f32)(s32)x",
                "replacement": (
                    f"`{name}` (+0x{off:x}, sz=8, {raw_hex}) -> signed int->float magic double "
                    f"(replace manual union/magic subtraction with a plain C++ `(f32)(s32)x` / `(f64)(s32)x` cast)"
                ),
            }
        if raw == MAGIC_UNSIGNED:
            return {
                "name": name,
                "offset": f"+0x{off:x}",
                "size": sz,
                "raw_hex": raw_hex,
                "kind": "magic_u32_to_float",
                "literal": "(f32)(u32)x",
                "replacement": (
                    f"`{name}` (+0x{off:x}, sz=8, {raw_hex}) -> unsigned u32->float magic double "
                    f"(replace manual union/magic subtraction with a plain C++ `(f32)(u32)x` / `(f64)(u32)x` cast)"
                ),
            }
        # Trailing 8-byte float + 4-byte zero linker padding (float_pool.md §5.2)
        if idx == total - 1 and raw[4:] == b"\x00\x00\x00\x00" and _is_plausible_f32(raw[:4]):
            lit = _shortest_f32_literal(raw[:4])
            return {
                "name": name,
                "offset": f"+0x{off:x}",
                "size": sz,
                "raw_hex": raw_hex,
                "kind": "f32_trailing_pad",
                "literal": lit,
                "replacement": (
                    f"`{name}` (+0x{off:x}, sz=8 = f32 + 4B linker pad, {raw_hex}) -> `{lit}` (f32, NOT float[2])"
                ),
            }
        lit = _shortest_f64_literal(raw)
        return {
            "name": name,
            "offset": f"+0x{off:x}",
            "size": sz,
            "raw_hex": raw_hex,
            "kind": "f64",
            "literal": lit,
            "replacement": f"`{name}` (+0x{off:x}, sz=8, {raw_hex}) -> `{lit}` (f64)",
        }
    return {
        "name": name,
        "offset": f"+0x{off:x}",
        "size": sz,
        "raw_hex": raw_hex,
        "kind": f"bytes_{sz}",
        "literal": raw_hex,
        "replacement": f"`{name}` (+0x{off:x}, sz={sz}, {raw_hex})",
    }


def _parse_cross_split_globals() -> dict[str, list[str]]:
    """Parse docs/evidence/floatpool/splitcheck.txt for retail cross-split .sdata2 refs."""
    out: dict[str, list[str]] = {}
    p = EVIDENCE_DIR / "splitcheck.txt"
    if not p.is_file():
        return out
    pat = re.compile(r"^\s+(\S+)\s+->\s+(\S+):\s+\[([^\]]+)\]")
    for line in p.read_text(encoding="utf-8", errors="replace").splitlines():
        m = pat.match(line)
        if not m:
            continue
        referrer, owner, syms_raw = m.group(1), m.group(2), m.group(3)
        syms = [s.strip().strip("'\"") for s in syms_raw.split(",") if s.strip()]
        out.setdefault(referrer, []).extend(f"{s} (from {owner})" for s in syms)
    return out


def _find_extern_decls(path: Path | None, names: list[str]) -> list[str]:
    if path is None or not path.is_file():
        return []
    txt = path.read_text(encoding="utf-8", errors="replace")
    found: list[str] = []
    for n in names:
        if re.search(rf"\bextern\b[^\n;]*\b{re.escape(n)}\b", txt):
            found.append(n)
    return found


def build_plan() -> dict:
    census = {r["unit"]: r for r in json.loads((EVIDENCE_DIR / "census.json").read_text())}
    report = {u["name"]: u for u in json.loads((ROOT / "build/us/report.json").read_text())["units"]}
    cross_refs = _parse_cross_split_globals()
    inc_counts = pack.header_includer_counts(ROOT)

    entries: list[dict] = []
    total_gain = 0

    for unit in FLIP_READY_UNITS:
        uc = unit.removeprefix("main/")
        c = census[unit]
        p = c["pool"][".sdata2"]
        ext_names: list[str] = list(p["extern_labels_in_ours"])
        ext_set = set(ext_names)

        src_path = pack._source_for(uc, root=ROOT)
        assert src_path is not None, f"missing source for {unit}"
        src_rel = str(src_path.resolve().relative_to(ROOT.resolve()))
        hdr_path = pack._header_for(src_path, root=ROOT)
        hdr_rel = str(hdr_path.resolve().relative_to(ROOT.resolve())) if (hdr_path and hdr_path.is_file()) else None
        owned, excl_hdr, _ = pack.owned_files(uc, root=ROOT, counts=inc_counts)

        T = Obj(str(ROOT / f"build/us/obj/{uc}.o"))
        B = Obj(str(ROOT / f"build/us/src/{uc}.o"))
        tp = T.pool.get(".sdata2", [])
        td = T.data.get(".sdata2", b"")
        bd = B.data.get(".sdata2", b"")

        # Map each extern slot to referencing functions in our build
        b_funcs = sorted((a, sz, n) for n, (a, sz) in B.funcs.items())
        slot_users: dict[str, list[str]] = {n: [] for n in ext_names}
        all_users: list[str] = []
        for off, typ, sname, sec, addr, add in B.rel:
            if sname in ext_set:
                fn = next((n for a, sz, n in b_funcs if a <= off < a + sz), "?")
                if fn not in slot_users[sname]:
                    slot_users[sname].append(fn)
                if fn not in all_users:
                    all_users.append(fn)

        slots: list[dict] = []
        for i, (off, sz, name) in enumerate(tp):
            if name not in ext_set:
                continue
            info = _describe_slot(i, len(tp), off, sz, name, td)
            info["users"] = slot_users.get(name, [])
            slots.append(info)

        # Pick the representative target symbol for this unit entry.
        rmap = {f["name"]: float(f.get("fuzzy_match_percent") or 0.0) for f in report.get(unit, {}).get("functions", [])}
        pool_only_fns = [f["fn"] for f in c.get("pool_only", [])]
        if pool_only_fns:
            primary_sym = pool_only_fns[0]
        else:
            # Prefer a 100%-matched extern-referencing function so the pack shows an exact baseline,
            # else the first extern-referencing function in text order.
            matched_users = [fn for fn in all_users if rmap.get(fn, 0.0) >= 100.0]
            primary_sym = matched_users[0] if matched_users else (all_users[0] if all_users else next(iter(T.funcs)))

        sym_size = T.funcs.get(primary_sym, (0, 0))[1]
        sym_pct = round(rmap.get(primary_sym, 100.0), 2)
        est_gain = len(pool_only_fns)
        total_gain += est_gain

        # Proposed edits (strictly owned files only; unowned headers noted in collateral_note).
        cpp_decls = _find_extern_decls(src_path, ext_names)
        hdr_decls = _find_extern_decls(hdr_path, ext_names)
        declspec_hits = re.findall(
            r'__declspec\s*\(\s*section\s*\(\s*"\.sdata2"\s*\)\s*\)',
            src_path.read_text(encoding="utf-8", errors="replace"),
        )

        repl_str = "; ".join(s["replacement"] for s in slots)
        cpp_action = (
            f"TU-wide .sdata2 pool flip ({len(slots)} slot(s)): replace every reference to "
            f"{repl_str}. "
            + (
                f"Delete extern declaration(s) in `{src_rel}` for {', '.join(cpp_decls)}. "
                if cpp_decls
                else ""
            )
            + (
                f"Delete any `__declspec(section \".sdata2\")` definition(s) for those slots. "
                if declspec_hits
                else "Remove any `__declspec(section \".sdata2\")` definitions for those slots if present. "
            )
            + "Leave cross-TU named globals untouched."
        )
        proposed_edits = [{"file": src_rel, "action": cpp_action}]
        if hdr_rel and hdr_decls and hdr_rel in owned:
            proposed_edits.append({
                "file": hdr_rel,
                "action": f"Delete the TU-local .sdata2 extern declaration(s) for: {', '.join(hdr_decls)}.",
            })

        # Collateral notes (unowned header declarations, cross-TU globals, non-float slots, reserved unit).
        coll_parts: list[str] = []
        missing_decl = [n for n in ext_names if n not in cpp_decls and not (hdr_rel in owned and n in hdr_decls)]
        if missing_decl:
            coll_parts.append(
                f"Extern declaration(s) for {', '.join(missing_decl)} live in an unowned/shared header — "
                f"do NOT edit headers outside `## Files`; only replace their uses in `{src_rel}`."
            )
        ctu_list = cross_refs.get(unit, [])
        if ctu_list:
            coll_parts.append(
                f"Cross-TU named globals referenced by this TU (MUST stay untouched): {', '.join(ctu_list)}."
            )
        if not owned:
            coll_parts.append(
                f"`{src_rel}` is currently reserved (`pack.is_reserved_file`); wave select will hold it until unreserved."
            )
        collateral_note = " ".join(coll_parts) if coll_parts else None

        # Evidence lines from pooldump + census.
        pooldump_lines = pooldump.fmtpool(tp, td)
        evidence: list[str] = [
            f"census: tags=[EXTERN] retail .sdata2=0x{len(td):x}B ({len(tp)} syms), "
            f"ours=0x{len(bd):x}B ({p['our_literals']} literals), extern_labels={len(ext_names)}, "
            f"pool_only_near_misses={len(pool_only_fns)}",
        ]
        if pool_only_fns:
            evidence.append(f"expected ✓ gain ({len(pool_only_fns)} pool-only near-miss fn(s)): {', '.join(pool_only_fns)}")
        for s in slots:
            users_txt = ", ".join(s["users"][:6]) + (" ..." if len(s["users"]) > 6 else "")
            evidence.append(f"slot {s['replacement']} [used in: {users_txt or 'none'}]")
        evidence.append("retail .sdata2 layout (pooldump): " + " | ".join(l.strip() for l in pooldump_lines))
        if ctu_list:
            evidence.append(f"cross-TU named globals (do NOT flip): {', '.join(ctu_list)}")
        evidence.append(
            f"verify: `.venv/bin/python3 tools/coop/hexdiff.py {uc} --all` (no lost ✓) and "
            f"`.venv/bin/python3 tools/coop/floatpool/pooldump.py {uc}` (.sdata2 equal up to linker padding)"
        )

        summary = (
            f"Flip {len(slots)} TU-local .sdata2 extern slot(s) in `{uc}` "
            f"(retail 0x{len(td):x}B vs ours 0x{len(bd):x}B"
            + (f", unlocks +{est_gain} ✓" if est_gain else ", keeps all ✓ and aligns .sdata2 to retail")
            + ")."
        )
        plan_acceptance = (
            f"no lost ✓ in `{uc}` (`.venv/bin/python3 tools/coop/hexdiff.py {uc} --all`), "
            f"the unit's `.sdata2` equals retail up to linker padding "
            f"(`.venv/bin/python3 tools/coop/floatpool/pooldump.py {uc}`), "
            f"extern lines and `__declspec(section \".sdata2\")` definitions for those slots removed "
            f"(within owned files), and cross-TU named globals untouched."
        )

        entries.append({
            "unit": unit,
            "source_path": src_rel,
            "symbol": primary_sym,
            "size": sym_size,
            "pct": sym_pct,
            "root_cause": "pool_flip_extern_sdata2",
            "group_key": f"floatpool::pool_flip_extern_sdata2::{unit}",
            "summary": summary,
            "proposed_edits": proposed_edits,
            "evidence": evidence,
            "confidence": "high",
            "est_gain": est_gain,
            "collateral_note": collateral_note,
            "mechanical": False,
            "validated": False,
            "plan_acceptance": plan_acceptance,
            "extern_slot_count": len(slots),
            "pool_only_functions": pool_only_fns,
            "slots": slots,
        })

    plan = {
        "schema_version": 1,
        "plan_kind": "poolflip",
        "plan_title": PLAN_TITLE,
        "plan_rule": PLAN_RULE,
        "skip_matched": False,
        "default_skip_causes": [],
        "generated_from": "docs/evidence/floatpool/census.json + docs/evidence/floatpool/classify.json + build/us/{obj,src}/*.o",
        "total_functions": len(entries),
        "total_units": len(entries),
        "total_expected_gain": total_gain,
        "mechanical_tool": "tools/coop/floatpool/pooldump.py",
        "mechanical_functions": 0,
        "non_mechanical_actionable_functions": len(entries),
        "summary_by_root_cause": [
            {
                "root_cause": "pool_flip_extern_sdata2",
                "title": "TU-wide .sdata2 pool flip (EXTERN-only flip-ready units, float_pool.md §5.2)",
                "count": len(entries),
                "expected_gain": total_gain,
                "mechanical": "No (agent TU-wide source edit; hy4 sufficient)",
                "mechanical_count": 0,
                "units": [e["unit"] for e in entries],
            }
        ],
        "functions": entries,
    }
    return plan


def main() -> int:
    plan = build_plan()
    OUT_PATH.parent.mkdir(parents=True, exist_ok=True)
    OUT_PATH.write_text(json.dumps(plan, indent=2) + "\n", encoding="utf-8")
    print(f"wrote {OUT_PATH.relative_to(ROOT)}: {plan['total_units']} units, expected ✓ gain +{plan['total_expected_gain']}")
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
