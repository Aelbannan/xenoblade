#!/usr/bin/env python3
"""Publish curated enum-audit artifacts from an analyze.py output directory.

Writes ENUM_CANDIDATES.md and candidates.csv (repo-relative paths and
path-free ledger keys). Full machine-readable candidates/domains JSON remain
in the analysis directory. Optional triage ledger
(tools/coop/enum_decisions.json) is applied read-only.
"""
from __future__ import annotations

import argparse
import collections
import csv
import json
import pathlib

ROOT = pathlib.Path(__file__).resolve().parents[3]


def rel(path: str | None) -> str:
    if not path:
        return ""
    try:
        return str(pathlib.Path(path).resolve().relative_to(ROOT.resolve()))
    except Exception:
        return path


def fmt_val(v: int) -> str:
    if v < 0:
        return str(v)
    return hex(v) if v >= 16 else str(v)


def load_ledger(path: pathlib.Path) -> dict:
    if not path.exists():
        return {}
    return json.loads(path.read_text())


def ledger_for(c: dict, ledger: dict) -> tuple[str, str]:
    ent = ledger.get(c.get("key")) or ledger.get(c.get("base_key")) or {}
    return ent.get("status", ""), ent.get("note", "")


def md_table(items: list[dict], limit: int | None = None) -> list[str]:
    rows = items if limit is None else items[:limit]
    out = [
        "| Tier | Score | Action | Kind | Name | Type | Values | Ops / reuse | File:line | TUs |",
        "|---|---:|---|---|---|---|---|---|---|---:|",
    ]
    for r in rows:
        vals = ", ".join(fmt_val(v) for v in r["values"][:10])
        if len(r["values"]) > 10:
            vals += f", ...(+{len(r['values']) - 10})"
        ops = ", ".join(f"{k}:{v}" for k, v in sorted(r.get("ops", {}).items()) if k != "read")
        if len(ops) > 120:
            ops = ops[:117] + "..."
        reuse = ", ".join(
            e.get("qname") or e.get("name") or "" for e in r.get("reuse_enums", [])[:2]
        )
        if reuse:
            ops = (ops + " -> " if ops else "-> ") + reuse
        action = r.get("action_mode", "")
        if r.get("abi_mode") and r.get("abi_mode") != action:
            action += f" ({r['abi_mode']})"
        out.append(
            f"| {r.get('tier','')} | {r['score']} | {action} | "
            f"{r['kind']} | `{r['display']}` | {r['type']} | {vals} | {ops} | "
            f"{rel(r.get('file'))}:{r.get('line')} | {r.get('tu_count',0)} |"
        )
    if limit is not None and len(items) > limit:
        out.append("")
        out.append(f"_{len(items) - limit} more row(s) not shown; see candidates.csv._")
    return out


def publish(analysis_dir: pathlib.Path, out_dir: pathlib.Path,
            ledger_path: pathlib.Path,
            include_prefixes: list[str] | None = None) -> dict:
    data = json.loads((analysis_dir / "candidates.json").read_text())
    domains = json.loads((analysis_dir / "domains.json").read_text())
    ledger = load_ledger(ledger_path)
    cs = data["candidates"]
    if include_prefixes:
        cs = [c for c in cs if rel(c.get("file")).startswith(tuple(include_prefixes))]
    out_dir.mkdir(parents=True, exist_ok=True)

    active = []
    rejected = 0
    ledger_known = 0
    for c in cs:
        status, note = ledger_for(c, ledger)
        if status == "rejected_not_enum":
            rejected += 1
            continue
        if status:
            ledger_known += 1
        c = dict(c)
        c["_ledger_status"] = status
        c["_ledger_note"] = note
        active.append(c)

    actionable = [c for c in active if c.get("action_mode") not in (None, "NONE")]
    actions = collections.Counter(c["action_mode"] for c in actionable)
    tiers = collections.Counter(c.get("tier", "") for c in active if c.get("class") in ("nominal", "bitflags"))
    active_keys = {c.get("key") for c in active}
    comps = domains.get("equivalence_components", [])
    clusters = domains.get("constant_clusters", [])
    if include_prefixes:
        prefixes = tuple(include_prefixes)
        comps = [
            comp for comp in comps
            if any(e.get("key") in active_keys for e in comp.get("entities", []))
        ]
        clusters = [
            cl for cl in clusters
            if any(rel(m.get("file")).startswith(prefixes) for m in cl.get("members", []))
        ]

    csv_path = out_dir / "candidates.csv"
    with csv_path.open("w", newline="") as fh:
        w = csv.writer(fh)
        w.writerow([
            "key", "base_key", "class", "tier", "action_mode", "abi_mode", "action_reason",
            "score", "kind", "display", "type", "width", "sign", "tu_count",
            "alias_size", "component_size", "n_values", "values", "ops",
            "reuse_enums", "targets", "file", "line", "ledger_status", "ledger_note",
        ])
        for c in active:
            if c.get("class") in ("skip", "not_candidate", "no_values"):
                continue
            w.writerow([
                c.get("key"), c.get("base_key"), c.get("class"), c.get("tier"),
                c.get("action_mode"), c.get("abi_mode"), c.get("action_reason"), c.get("score"),
                c.get("kind"), c.get("display"), c.get("type"), c.get("width"),
                c.get("sign"), c.get("tu_count"), c.get("alias_size"),
                c.get("component_size"), len(c.get("values", [])),
                ",".join(fmt_val(v) for v in c.get("values", [])[:32]),
                ",".join(f"{k}:{v}" for k, v in sorted(c.get("ops", {}).items()) if k != "read"),
                ",".join((e.get("qname") or e.get("name") or "") for e in c.get("reuse_enums", [])),
                ";".join(f"{t.get('unit')}:{t.get('symbol')}" for t in c.get("targets", [])[:3]),
                rel(c.get("file")), c.get("line"),
                c.get("_ledger_status", ""), c.get("_ledger_note", ""),
            ])

    md = [
        "# Enum candidate audit",
        "",
        f"Generated from `tools/coop/enum_scan` (analysis directory: "
        f"`{analysis_dir}`; full `candidates.json` / `domains.json` live there). "
        "Paths are repo-relative.",
        "",
        "## Summary",
        "",
        f"- TUs scanned: {data['summary'].get('tus')}; entities: {data['summary'].get('entities')}",
        f"- Report filter: `{', '.join(include_prefixes) if include_prefixes else 'all candidates'}`",
        f"- Candidate rows in scope: {len(active)}",
        f"- Buckets: `{json.dumps(dict(sorted(collections.Counter(c.get('class') for c in active).items())), sort_keys=True)}`",
        f"- Actionable candidates: {len(actionable)}; actions: "
        f"`{json.dumps(dict(sorted(actions.items())), sort_keys=True)}`",
        f"- Equivalence components in scope: {len(comps)}; "
        f"constant clusters in scope: {len(clusters)}; "
        f"full-analysis components: {len(domains.get('equivalence_components', []))}; "
        f"hubs excluded: {domains.get('component_stats', {}).get('excluded_hub_count', 0)}",
        f"- Ledger: `{ledger_path.relative_to(ROOT) if ledger_path.is_relative_to(ROOT) else ledger_path}` "
        f"(rejected {rejected}; annotated {ledger_known})",
        "",
        "## Actionability rules",
        "",
        "- `MODE_A_CONSTANTS_ONLY`: keep storage/parameter type; introduce named enum/constants "
        "and replace literals. Mandatory for function parameters (MWCC mangled signature lock), "
        "narrow `u8`/`s8`/`u16`/`s16` fields under `-enum int`, and bitmask fields (C++98 does not "
        "allow `enum |= enum` without casts).",
        "- `MODE_B1_ENUM_TYPE_32BIT`: 4-byte field/local/return type can become `enum` "
        "(return types are not mangled). Verify signedness/codegen with hexdiff.",
        "- `MODE_B2_NARROW_ENUM_TYPE`: opt-in only for narrow fields using "
        "`#pragma enumsalwaysint off` ... `reset` with consistent header pragmas and hexdiff proof.",
        "- `EXISTING_ENUM_REUSE`: candidate already compares/assigns against an existing enum "
        "or shares a value-flow component with one.",
        "",
        "## Tier totals",
        "",
        "| Tier | Count |",
        "|---|---:|",
    ]
    for k, v in sorted(tiers.items()):
        md.append(f"| {k or '-'} | {v} |")
    md.append("")

    for tier in ("T1", "T2"):
        for cls in ("nominal", "bitflags"):
            items = [c for c in active if c.get("class") == cls and c.get("tier") == tier]
            if not items:
                continue
            md.append(f"## {tier} {cls} ({len(items)})")
            md.append("")
            md.extend(md_table(items, limit=250))
            md.append("")

    reuse = [c for c in actionable if c.get("action_mode") == "EXISTING_ENUM_REUSE"]
    if reuse:
        md.append(f"## Existing enum reuse ({len(reuse)})")
        md.append("")
        md.extend(md_table(reuse, limit=250))
        md.append("")

    t3 = [c for c in active if c.get("class") == "nominal" and c.get("tier") == "T3"]
    if t3:
        md.append(f"## T3 nominal (top 100 of {len(t3)})")
        md.append("")
        md.extend(md_table(t3, limit=100))
        md.append("")

    if clusters:
        md.append(f"## Shared constant clusters ({len(clusters)})")
        md.append("")
        md.append("| Members | Values | IDF weight | Names |")
        md.append("|---:|---|---:|---|")
        for cl in clusters:
            vals = ", ".join(fmt_val(v) for v in cl["values"][:16])
            names = ", ".join(str(m.get("name")) for m in cl["members"][:8])
            md.append(f"| {len(cl['members'])} | {vals} | {cl['idf_weight']} | {names} |")
        md.append("")

    md.extend([
        "## Notes",
        "",
        "- Full lists by bucket are in this directory's `candidates.csv` and the "
        "analysis directory's `candidates.json` / `domains.json`; this report "
        "trims T3/appendix rows (row limits are marked in place).",
        "- Appendix buckets (`packed_bitfield`, `bool_candidate`) are intentionally not enum candidates.",
        "- Before changing any declaration type, compute header blast radius with "
        "`tools/coop/enum_scan/verify_blast.py --header <path>` and run `hexdiff --all` on every "
        "affected unit.",
        "",
    ])
    (out_dir / "ENUM_CANDIDATES.md").write_text("\n".join(md) + "\n")
    return {
        "out_dir": str(out_dir),
        "actionable": len(actionable),
        "actions": dict(actions),
        "rejected": rejected,
    }


def main() -> int:
    ap = argparse.ArgumentParser()
    ap.add_argument("--analysis", default="/tmp/xb/enum_scan/analysis")
    ap.add_argument("--out", default=str(ROOT / "docs" / "enum_audit"))
    ap.add_argument("--ledger", default=str(ROOT / "tools" / "coop" / "enum_decisions.json"))
    ap.add_argument("--include-prefix", action="append", default=[])
    args = ap.parse_args()
    res = publish(pathlib.Path(args.analysis), pathlib.Path(args.out),
                  pathlib.Path(args.ledger), args.include_prefix or None)
    print(json.dumps(res, indent=2))
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
