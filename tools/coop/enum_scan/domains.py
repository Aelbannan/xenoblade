#!/usr/bin/env python3
"""Phase 2 helpers: value-flow domains, constant clusters, targets join.

Kept separate from analyze.py so the reducer's aggregation core stays small.
"""
from __future__ import annotations

import collections
import json
import math
import pathlib
import re
import sys

ROOT = pathlib.Path(__file__).resolve().parents[3]

MODE_A = "MODE_A_CONSTANTS_ONLY"
MODE_B1 = "MODE_B1_ENUM_TYPE_32BIT"
MODE_B2 = "MODE_B2_NARROW_ENUM_TYPE"  # reserved opt-in; never auto-selected
MODE_REUSE = "EXISTING_ENUM_REUSE"
SOURCE_SUFFIXES = (".cpp", ".cc", ".cxx", ".cp", ".c")


def rel_to_root(path: str | None) -> str:
    if not path:
        return ""
    p = pathlib.Path(path)
    if not p.is_absolute():
        return p.as_posix().removeprefix("./")
    try:
        return str(p.resolve().relative_to(ROOT.resolve()))
    except Exception:
        return path


def normalize_qname(q: str) -> str:
    return re.sub(r"@unnamed@[^@]*@", "(anonymous namespace)", q or "")


def target_function_qname(qname: str, kind: str) -> str | None:
    if kind in ("param", "return"):
        if qname.endswith("::return"):
            return qname[: -len("::return")]
        m = re.match(r"^(.*)::param\d+$", qname)
        if m:
            return m.group(1)
        return None
    if kind == "local":
        if "::" in qname:
            return qname.rsplit("::", 1)[0]
    return None


def build_target_index(targets_path: pathlib.Path) -> dict[str, list[dict]]:
    if not targets_path.exists():
        return {}
    sys.path.insert(0, str(ROOT))
    try:
        from tools.coop.lib.mwcc_demangle import demangle
    except Exception:
        demangle = None  # type: ignore
    data = json.loads(targets_path.read_text())
    index: dict[str, list[dict]] = collections.defaultdict(list)
    for t in data.get("targets", []):
        sym = t.get("symbol") or ""
        fn = t.get("function") or ""
        q = None
        params: list[str] = []
        demangled_ok = False
        if demangle and sym:
            try:
                d = demangle(sym)
                if d is not None and getattr(d, "name", None):
                    q = normalize_qname("::".join((*d.scope, d.name)))
                    params = [p.canonical for p in d.params]
                    demangled_ok = True
            except Exception:
                q = None
        if not q and fn:
            q = normalize_qname(fn.split("(", 1)[0].strip())
        if not q:
            continue
        rec = {
            "id": t.get("id"),
            "symbol": sym,
            "function": fn,
            "unit": t.get("unit"),
            "source": t.get("source"),
            "status": t.get("status"),
            "address": t.get("address"),
            "mangled": demangled_ok or sym.startswith("_Z"),
            "demangled_ok": demangled_ok,
            "params": params,
        }
        index[q].append(rec)
    return dict(index)


def join_targets(entities: list[dict], target_index: dict[str, list[dict]]) -> None:
    for e in entities:
        q = target_function_qname(e.get("qname") or "", e.get("kind") or "")
        if not q:
            e["targets"] = []
            e["target_mangled"] = False
            continue
        q = normalize_qname(q)
        matches = list(target_index.get(q, ()))
        if not matches:
            e["targets"] = []
            e["target_mangled"] = False
            continue
        relfile = rel_to_root(e.get("file"))
        if relfile:
            same = [
                t for t in matches
                if t.get("source") and rel_to_root(t["source"]) == relfile
            ]
            if same:
                matches = same
            elif relfile.endswith(SOURCE_SUFFIXES):
                # A source-file-local/definition symbol must not match a
                # same-named function in a different TU.
                matches = []
        if e.get("kind") == "param" and matches:
            m = re.search(r"::param(\d+)$", e.get("qname") or "")
            idx = int(m.group(1)) if m else -1
            if idx >= 0:
                matches = [
                    t for t in matches
                    if not t.get("demangled_ok") or len(t.get("params", [])) > idx
                ]
        e["targets"] = matches[:6]
        e["target_mangled"] = any(t.get("mangled") for t in matches)


def build_components(entities: dict[str, dict], edges: list[dict],
                     max_component: int = 64,
                     max_degree: int = 32) -> tuple[dict[str, list[str]], dict]:
    """Union identity edges after removing high-degree utility hubs.

    Returns (components, stats). Components are deterministic w.r.t. edge order.
    """
    allowed = {"init", "assign", "return", "arg", "eq", "ne"}
    id_edges = []
    neighbors: dict[str, set[str]] = collections.defaultdict(set)
    for ed in edges:
        if ed.get("op") not in allowed:
            continue
        a, b = ed.get("src"), ed.get("dst")
        if a not in entities or b not in entities or a == b:
            continue
        id_edges.append((a, b, ed.get("op")))
        neighbors[a].add(b)
        neighbors[b].add(a)
    degree = collections.Counter({k: len(v) for k, v in neighbors.items()})
    hubs = {k for k, d in degree.items() if d > max_degree}
    parent: dict[str, str] = {k: k for k in entities}
    size: dict[str, int] = {k: 1 for k in entities}
    skipped_cap = 0
    skipped_hub = 0

    def find(a: str) -> str:
        while parent[a] != a:
            parent[a] = parent[parent[a]]
            a = parent[a]
        return a

    for a, b, op in sorted(id_edges, key=lambda t: (t[2], min(t[0], t[1]), max(t[0], t[1]))):
        if a in hubs or b in hubs:
            skipped_hub += 1
            continue
        ra, rb = find(a), find(b)
        if ra == rb:
            continue
        if size[ra] + size[rb] > max_component:
            skipped_cap += 1
            continue
        if size[ra] < size[rb]:
            ra, rb = rb, ra
        parent[rb] = ra
        size[ra] += size[rb]
    groups: dict[str, list[str]] = collections.defaultdict(list)
    for k in sorted(entities):
        groups[find(k)].append(k)
    components = {root: sorted(keys) for root, keys in groups.items() if len(keys) > 1}
    hub_list = sorted(hubs, key=lambda k: (-degree[k], k))
    stats = {
        "max_component": max_component,
        "max_degree": max_degree,
        "excluded_hub_count": len(hubs),
        "excluded_hubs": [
            {
                "key": k,
                "display": entities.get(k, {}).get("display"),
                "degree": degree[k],
            }
            for k in hub_list[:50]
        ],
        "skipped_cap_edges": skipped_cap,
        "skipped_hub_edges": skipped_hub,
    }
    return components, stats


def _dense_small_range(vals: set[int]) -> bool:
    u = sorted(vals)
    if len(u) < 2:
        return True
    span = u[-1] - u[0] + 1
    if span <= 64 and len(u) / span >= 0.7:
        return True
    return False


def cluster_constsets(constsets: list[dict], min_shared: int = 3,
                      threshold: float = 0.6) -> list[dict]:
    if not constsets:
        return []
    sets = []
    for c in constsets:
        vals = set(int(v) for v in c.get("values", []))
        if not vals or _dense_small_range(vals):
            continue
        sets.append((c, vals))
    sets.sort(key=lambda item: (
        tuple(sorted(item[1])),
        item[0].get("qname") or "",
        item[0].get("file") or "",
        item[0].get("line") or 0,
    ))
    if not sets:
        return []
    df: collections.Counter = collections.Counter()
    for _, vals in sets:
        for v in vals:
            if abs(v) > 1:
                df[v] += 1

    def weight(v: int) -> float:
        if abs(v) <= 1:
            return 0.0
        return math.log(1.0 + len(sets) / max(1, df.get(v, 1)))

    used: set[int] = set()
    clusters: list[dict] = []
    for i, (ca, sa) in enumerate(sets):
        if i in used:
            continue
        members = [i]
        used.add(i)
        for j in range(i + 1, len(sets)):
            if j in used:
                continue
            cb, sb = sets[j]
            inter = sa & sb
            nontrivial = {v for v in inter if abs(v) > 1}
            if len(nontrivial) < min_shared:
                continue
            wa = sum(weight(v) for v in sa)
            wb = sum(weight(v) for v in sb)
            wi = sum(weight(v) for v in inter)
            union_w = wa + wb - wi
            if union_w > 0 and wi / union_w >= threshold:
                members.append(j)
                used.add(j)
        if len(members) >= 2:
            vals = set()
            for m in members:
                vals |= sets[m][1]
            mem = sorted(
                (
                    {
                        "name": sets[m][0].get("name"),
                        "qname": sets[m][0].get("qname"),
                        "file": sets[m][0].get("file"),
                        "line": sets[m][0].get("line"),
                    }
                    for m in members
                ),
                key=lambda x: (x.get("qname") or "", x.get("file") or "", x.get("line") or 0),
            )
            cl = {
                "values": sorted(vals),
                "members": mem,
                "idf_weight": round(sum(weight(v) for v in vals), 3),
            }
            clusters.append(cl)
    clusters.sort(key=lambda c: (
        -len(c["members"]),
        -c["idf_weight"],
        tuple(c["values"]),
        tuple(str(m.get("qname")) for m in c["members"]),
    ))
    return clusters


def enum_values(meta: dict | None) -> set[int]:
    if not meta:
        return set()
    return {int(v.get("value")) for v in meta.get("values", [])}


def enum_reusable(meta: dict | None) -> bool:
    if not meta:
        return False
    vals = enum_values(meta)
    if vals and vals <= {0, 1}:
        return False
    qname = meta.get("qname") or ""
    file = meta.get("file") or ""
    if "(unnamed enum" in qname and file.endswith(SOURCE_SUFFIXES):
        return False
    return True


def enum_reuse_for(e: dict, comp_by_entity: dict[str, str],
                   comp_enum: dict[str, set[str]],
                   enum_map: dict[str, dict] | None = None) -> list[str]:
    usrs = set(e.get("enum_usrs") or [])
    root = comp_by_entity.get(e.get("key"))
    if root:
        evals = set(e.get("values") or [])
        for u in comp_enum.get(root, set()):
            if u in usrs:
                continue
            if enum_map is not None:
                meta = enum_map.get(u)
                if not meta:
                    continue
                if not evals or not (evals & enum_values(meta)):
                    continue
            usrs.add(u)
    if enum_map is not None:
        usrs = {u for u in usrs if enum_reusable(enum_map.get(u))}
    return sorted(usrs)


def storage_mode(e: dict) -> tuple[str, str]:
    cls = e.get("class")
    if cls in ("skip", "packed_bitfield"):
        return "NONE", f"not an enum candidate bucket: {cls}"
    if cls == "bitflags":
        return MODE_A, "bitflag domain: keep storage and name constants"
    if cls != "nominal":
        return "NONE", f"not an enum candidate bucket: {cls}"
    kind = e.get("kind")
    width = int(e.get("width") or 0)
    if kind == "param":
        reason = "parameter type changes C++ mangled symbol" if e.get("target_mangled") else \
                 "parameter source shape (conservative Mode A)"
        return MODE_A, reason
    if e.get("bitfield"):
        return MODE_A, "bitfield storage is not an enum"
    if e.get("array_elem") or e.get("scoped"):
        return MODE_A, "array element cannot change type independently; keep storage"
    if e.get("volatile") or e.get("const"):
        return MODE_A, "qualified storage type; keep storage and name constants"
    safe_b1 = (
        width == 4
        and e.get("sign") == "signed"
        and not e.get("volatile")
        and not e.get("const")
    )
    if kind == "return":
        if e.get("virtual"):
            return MODE_A, "virtual override return type is part of vtable/override contract"
        if safe_b1:
            return MODE_B1, "signed 4-byte return; return type not mangled"
        return MODE_A, "unsigned/narrow/qualified return: keep storage (B2 opt-in)"
    if kind == "local":
        if safe_b1:
            return MODE_B1, "signed 4-byte local matches enum int"
        return MODE_A, "unsigned/narrow local: keep storage (B2 opt-in)"
    if kind in ("field", "global"):
        if safe_b1:
            return MODE_B1, "signed 4-byte storage matches enum int"
        if width == 4:
            return MODE_A, "unsigned 32-bit does not match signed enum int; keep storage"
        if width in (1, 2):
            return MODE_A, "narrow integer: keep storage, name enum domain"
    return MODE_A, "conservative Mode A"


def action_mode(e: dict, reuse_enums: list[str],
                enum_map: dict[str, dict]) -> tuple[str, str]:
    cls = e.get("class")
    if cls not in ("nominal", "bitflags"):
        return "NONE", f"not an enum candidate bucket: {cls}"
    if reuse_enums:
        if not e.get("values") and not e.get("op_values"):
            return storage_mode(e)
        names = ", ".join(
            (enum_map.get(u, {}).get("qname") or enum_map.get(u, {}).get("name") or u)
            for u in reuse_enums[:3]
        )
        return MODE_REUSE, f"uses match existing enum: {names}"
    return storage_mode(e)


def build_domains(entities: dict[str, dict], edges: list[dict],
                  constsets: list[dict], enum_map: dict[str, dict]
                  ) -> tuple[dict, dict[str, str], dict[str, set[str]]]:
    components, comp_stats = build_components(entities, edges)
    comp_by_entity: dict[str, str] = {}
    comp_enum: dict[str, set[str]] = collections.defaultdict(set)
    comp_records = []
    for root, keys in sorted(components.items(), key=lambda kv: (-len(kv[1]), kv[0])):
        keys_sorted = sorted(keys)
        comp_by_entity.update({k: root for k in keys_sorted})
        vals: set[int] = set()
        enum_usrs: set[str] = set()
        for k in keys_sorted:
            e = entities[k]
            vals |= set(e.get("values") or [])
            enum_usrs |= set(e.get("enum_usrs") or [])
        comp_enum[root] |= enum_usrs
        comp_records.append({
            "id": root,
            "size": len(keys_sorted),
            "entities": [
                {
                    "key": entities[k].get("key"),
                    "display": entities[k].get("display"),
                    "kind": entities[k].get("kind"),
                    "type": entities[k].get("type"),
                }
                for k in keys_sorted[:24]
            ],
            "values": sorted(vals),
            "enum_usrs": sorted(enum_usrs),
        })
    clusters = cluster_constsets(constsets)
    domains = {
        "component_stats": comp_stats,
        "equivalence_components": comp_records,
        "constant_clusters": clusters,
        "enum_constants": {
            usr: {
                "name": v.get("name"),
                "qname": v.get("qname"),
                "file": v.get("file"),
                "line": v.get("line"),
                "values": v.get("values", []),
            }
            for usr, v in sorted(enum_map.items())
        },
    }
    return domains, comp_by_entity, dict(comp_enum)
