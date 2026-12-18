#!/usr/bin/env python3
"""Reduce enum-scan NDJSON facts into ranked enum-candidate entities.

Reads only TUs listed in manifest.json (so partial --files scans never mix
with stale raw/ files), deduplicates header-inline uses, joins targets.json for
actionability, builds value-flow components/constant clusters, and emits
candidates/domains JSON, CSV, and a Markdown report.
"""
from __future__ import annotations

import argparse
import collections
import csv
import json
import pathlib
import re
import sys

DEFAULT_ROOT = pathlib.Path("/tmp/xb/enum_scan")
REPO_ROOT = pathlib.Path(__file__).resolve().parents[3]
ABS_PREFIX_RE = re.compile(re.escape(str(REPO_ROOT).rstrip("/")) + r"/+")


def norm_key(key):
    return ABS_PREFIX_RE.sub("", key) if isinstance(key, str) else key
try:
    from . import domains as enum_domains  # type: ignore
except ImportError:
    import domains as enum_domains  # type: ignore
NAME_BONUS_RE = re.compile(
    r"(state|mode|type|kind|flag|mask|phase|stage|status|result|error|action|"
    r"category|fade|step|anim|sub|entry|option|reason|layer|slot)",
    re.IGNORECASE,
)
SENTINELS_BY_WIDTH = {
    1: {0xFF, -1, 0x80},
    2: {0xFFFF, -1, 0x8000},
    4: {0xFFFFFFFF, -1, 0x80000000},
    8: {0xFFFFFFFFFFFFFFFF, -1},
}
USEFUL_VALUE_OPS = {
    "assign",
    "init",
    "eq",
    "ne",
    "lt",
    "gt",
    "le",
    "ge",
    "switch_case",
    "call_arg",
    "return",
    "bitand",
    "bitor",
    "bitxor",
    "packed",
}


def load_manifest(path: pathlib.Path) -> list[dict]:
    return json.loads(path.read_text())


def merge_decl(old: dict | None, new: dict) -> dict:
    if old is None:
        return dict(new)
    # Prefer definition over prototype, then nonempty names, then source paths
    # under src/kyoshin (definitions) over include/ headers.
    def rank(d: dict) -> tuple:
        f = d.get("file", "") or ""
        kind = d.get("kind") or ""
        if kind in ("field", "field_array"):
            # Fields canonically live in headers; ignore TU-local shadow class
            # copies (e.g. CPad in CfCam.cpp) when merging same-USR decls.
            path_rank = 0 if f.endswith((".cpp", ".cc", ".cxx", ".c", ".cp")) else 1
        else:
            path_rank = 1 if "/src/" in f or "/libs/" in f else 0
        return (
            1 if d.get("is_def") else 0,
            1 if d.get("name") else 0,
            path_rank,
            -int(d.get("line") or 0),
        )
    best = new if rank(new) > rank(old) else old
    out = dict(best)
    out["decl_count"] = int(old.get("decl_count", 1)) + 1
    return out


def scoped_meta(key: str, decls: dict[str, dict]) -> tuple[str, str, str] | None:
    """Return (base_key, display_name, suffix) for array-scoped keys."""
    # Scoped element key: <array-key>[@idx]#<element-field-usr>. Split on ']#'
    # because Clang USRs (and local keys such as ...#v@...) contain '#'.
    pos = key.rfind("]#")
    if pos != -1:
        arrkey, fieldusr = key[: pos + 1], key[pos + 2 :]
        m = re.match(r"^(.*?)(\[@[^\]]*\])$", arrkey)
        idx = m.group(2) if m else ""
        arrbase = m.group(1) if m else arrkey
        arrdecl = decls.get(arrbase)
        fielddecl = decls.get(fieldusr)
        base_key = fieldusr if fielddecl else arrbase
        base = fielddecl or arrdecl
        if not base:
            return None
        if fielddecl:
            fq = fielddecl.get("qname") or fielddecl.get("name") or "?"
            if arrdecl:
                display = f"{arrdecl.get('qname') or arrdecl.get('name')}{idx}.{fielddecl.get('name')}"
            else:
                display = f"{fq}{idx}"
        else:
            display = f"{base.get('qname') or base.get('name')}{idx}"
        return base_key, display, idx
    if "[@" in key:
        m = re.match(r"^(.*?)(\[@[^\]]*\])$", key)
        if m:
            arrbase, idx = m.group(1), m.group(2)
            base = decls.get(arrbase)
            if base:
                return arrbase, f"{base.get('qname') or base.get('name')}{idx}", idx
    return None


def make_entity(key: str, decls: dict[str, dict]) -> dict | None:
    d = decls.get(key)
    if d:
        e = dict(d)
        e["key"] = key
        e["base_key"] = key
        e["display"] = d.get("qname") or d.get("name") or key
        e["scoped"] = False
        e["array_elem"] = d.get("kind") in ("field_array", "local_array", "global_array")
        # A declared array container itself is not a candidate; scoped elements
        # are promoted to scalar candidates below.
        return e
    sm = scoped_meta(key, decls)
    if not sm:
        return None
    base_key, display, _ = sm
    base = decls.get(base_key)
    if not base:
        return None
    e = dict(base)
    e["key"] = key
    e["base_key"] = base_key
    e["display"] = display
    e["scoped"] = True
    base_kind = base.get("kind")
    e["array_elem"] = base_kind in ("field_array", "local_array", "global_array") or "#" in key
    if e["array_elem"]:
        # Preserve storage kind when promoting an array element so local-array
        # elements keep local penalties and container metadata is not confused.
        if base_kind == "field_array":
            e["kind"] = "field"
        elif base_kind == "local_array":
            e["kind"] = "local"
        elif base_kind == "global_array":
            e["kind"] = "global"
    return e


def sentinel_values(width: int, vals: set[int]) -> set[int]:
    out = set()
    for s in SENTINELS_BY_WIDTH.get(width, {-1}):
        if s in vals:
            out.add(s)
    return out


def is_power_of_two(v: int) -> bool:
    return v > 0 and (v & (v - 1)) == 0


def fmt_val(v: int) -> str:
    if v < 0:
        return str(v)
    return hex(v) if v >= 16 else str(v)


def classify(e: dict) -> tuple[str, float, list[str]]:
    ops: collections.Counter = e["ops"]
    vals: dict[int, int] = e["values"]
    width = int(e.get("width") or 0)
    kind = e.get("kind", "")
    notes: list[str] = []
    if kind in ("field_array", "local_array", "global_array") or e.get("is_enum"):
        return "skip", 0.0, ["container-or-enum"]

    switch_cases = ops["switch_case"]
    sw = ops["switch"]
    eqc = ops["eq"] + ops["ne"]
    rel = ops["lt"] + ops["gt"] + ops["le"] + ops["ge"]
    assign = ops["assign"] + ops["init"]
    callarg = ops["call_arg"]
    ret = ops["return"]
    arith = ops["arith"] + ops["incdec"]
    bitops = ops["bitand"] + ops["bitor"] + ops["bitxor"]
    packed = ops["packed"]
    bit_index = ops["bit_index"]
    read = ops["read"]

    all_vals = set(vals)
    sent = sentinel_values(width, all_vals)
    eval_vals = all_vals - sent
    n_eval = len(eval_vals)
    non_sent = sorted(eval_vals)

    if not all_vals and sw == 0 and bitops == 0 and packed == 0:
        return "no_values", 0.0, ["no-constant-domain"]

    # Packed-bitfield extraction: route to separate bucket unless the symbol is
    # dominated by ordinary bit-set/bit-test operations (flags arrays often
    # also extract one packed bit).
    if packed > 0 and bitops <= max(packed * 2, 4):
        score = 10 + min(packed, 10)
        if bitops:
            score += 3
        if NAME_BONUS_RE.search(e.get("name", "")):
            score += 5
        return "packed_bitfield", score, ["packed-shift-mask"]

    # Pure two-valued boolean fields only; single-value {0}/{1} counters/lengths
    # are not bool candidates, and empty-value non-const bitops stay bitflags.
    if all_vals == {0, 1} and switch_cases < 2:
        return "bool_candidate", 0.0, ["pure-0/1"]

    # Bitflag candidates: bitwise ops must dominate switch cases, and any
    # non-zero mask (including combined/negated masks) counts.
    masks = set(values_with_mask(e))
    nonzero_masks = {v for v in masks if v != 0}
    switch_vals = e["op_values"].get("switch_case", set())
    dominates_switch = not (switch_cases >= 2 and bitops < switch_cases * 2)
    if bitops > 0 and (nonzero_masks or not all_vals) and dominates_switch:
        power_masks = [v for v in nonzero_masks if is_power_of_two(v)]
        score = 18.0 + min(bitops, 12) * 1.5
        score += min(len(power_masks), 8) * 3
        if bit_index:
            score += min(bit_index, 5) * 2
        if arith:
            score -= min(arith, 6) * 2
        if kind == "local":
            score -= 10
        if NAME_BONUS_RE.search(e.get("name", "")):
            score += 6
        notes = ["bitwise-ops", f"masks={len(nonzero_masks)}",
                 f"power-masks={len(power_masks)}"]
        return "bitflags", max(0.0, score), notes

    # Nominal (state/mode/type/return/param/local) candidate.
    assign_vals = e["op_values"].get("assign", set()) | e["op_values"].get("init", set())
    eq_vals = e["op_values"].get("eq", set()) | e["op_values"].get("ne", set())
    call_vals = e["op_values"].get("call_arg", set())
    ret_vals = e["op_values"].get("return", set())
    switch_vals = e["op_values"].get("switch_case", set())

    strong_domain = (
        len(switch_vals) >= 2
        or len(eq_vals) >= 2
        or len(assign_vals) >= 2
        or len(call_vals) >= 2
        or len(ret_vals) >= 2
    )
    candidate = False
    domain_limit_ok = n_eval <= 64 or (len(switch_vals) >= 4 and n_eval <= 512)
    if width <= 8 and 2 <= n_eval and domain_limit_ok:
        if strong_domain or (n_eval >= 2 and (assign >= 2 or callarg >= 2 or ret >= 2)):
            candidate = True
        if kind == "local" and len(switch_vals) < 2 and eqc < 2:
            # Avoid noisy locals unless they drive a switch or multi-eq state.
            candidate = False
    if not candidate:
        return "not_candidate", 0.0, ["weak-domain"]

    score = 0.0
    if len(switch_vals) >= 2:
        score += 45 + min(len(switch_vals), 10) * 3
    if eqc >= 2:
        score += 25 + min(eqc, 10) * 2
    if len(assign_vals) >= 2:
        score += 12 + min(len(assign_vals), 8) * 1.5
    if len(call_vals) >= 2:
        score += 18 + min(len(call_vals), 8) * 2
    if len(ret_vals) >= 2:
        score += 15 + min(len(ret_vals), 8) * 2
    score += min(n_eval, 12) * 2
    if n_eval <= 8:
        score += 4
    if sent:
        score += 2
        notes.append(f"sentinel={','.join(fmt_val(v) for v in sorted(sent))}")
    if NAME_BONUS_RE.search(e.get("name", "")):
        score += 8
    if kind in ("param", "return"):
        score += 4
    if kind == "local":
        score -= 28
    if arith:
        score -= min(arith, 8) * 4
        notes.append(f"arith={arith}")
    if rel and not switch_vals and eqc < 2:
        score -= 10
    if len(switch_vals) > 64:
        notes.append(f"large-switch={len(switch_vals)}")
    return "nominal", max(0.0, score), notes


def values_with_mask(e: dict) -> set[int]:
    out = set()
    for op in ("bitand", "bitor", "bitxor"):
        out |= e["op_values"].get(op, set())
    return out


ENUM_DOMAIN_OPS = {"assign", "init", "eq", "ne", "switch_case", "call_arg",
                   "return", "bitand", "bitor", "bitxor"}


def analyze(root: pathlib.Path, manifest_path: pathlib.Path, out_dir: pathlib.Path,
            targets_path: pathlib.Path | None = None) -> dict:
    manifest = load_manifest(manifest_path)
    raw_dir = root / "raw"
    decls: dict[str, dict] = {}
    enum_map: dict[str, dict] = {}
    uses_seen: set[tuple] = set()
    uses: list[dict] = []
    edges_seen: set[tuple] = set()
    edges: list[dict] = []
    constsets: dict[tuple, dict] = {}
    key_tus: dict[str, set[str]] = collections.defaultdict(set)
    orphan_keys: collections.Counter = collections.Counter()
    bad_json = 0

    for m in manifest:
        slug = m.get("slug")
        if not slug:
            continue
        p = raw_dir / (slug + ".jsonl")
        if not p.exists():
            continue
        with p.open() as fh:
            for line in fh:
                try:
                    x = json.loads(line)
                except Exception:
                    bad_json += 1
                    continue
                t = x.get("t")
                if t == "decl":
                    usr = norm_key(x.get("usr"))
                    if usr:
                        if usr != x.get("usr"):
                            x = dict(x)
                            x["usr"] = usr
                        decls[usr] = merge_decl(decls.get(usr), x)
                elif t == "enum":
                    usr = norm_key(x.get("usr"))
                    if usr and usr not in enum_map:
                        if usr != x.get("usr"):
                            x = dict(x)
                            x["usr"] = usr
                        enum_map[usr] = x
                elif t == "use":
                    key = norm_key(x.get("key"))
                    if not key:
                        continue
                    if key != x.get("key"):
                        x = dict(x)
                        x["key"] = key
                    sig = (
                        key, x.get("op"), x.get("value"), x.get("value_unsigned"),
                        x.get("shift"), x.get("macro"), x.get("enum_usr"),
                        x.get("file"), x.get("line"), x.get("col"),
                    )
                    key_tus[key].add(slug)
                    if sig in uses_seen:
                        continue
                    uses_seen.add(sig)
                    uses.append(x)
                elif t == "edge":
                    src = norm_key(x.get("src"))
                    dst = norm_key(x.get("dst"))
                    if src != x.get("src") or dst != x.get("dst"):
                        x = dict(x)
                        x["src"] = src
                        x["dst"] = dst
                    sig = (
                        src, dst, x.get("op"),
                        x.get("file"), x.get("line"), x.get("col"),
                    )
                    if sig in edges_seen:
                        continue
                    edges_seen.add(sig)
                    edges.append(x)
                elif t == "constset":
                    usr = x.get("usr") or (x.get("file"), x.get("line"), x.get("name"))
                    ck = (usr, tuple(x.get("values") or []))
                    if ck not in constsets:
                        constsets[ck] = x

    # Build entities from candidate decl kinds plus scoped array keys.
    entities: dict[str, dict] = {}
    for key, d in decls.items():
        if d.get("kind") in ("field", "param", "return", "local", "global",
                             "field_array", "local_array", "global_array"):
            e = make_entity(key, decls)
            if e:
                e["ops"] = collections.Counter()
                e["values"] = collections.defaultdict(int)
                e["op_values"] = collections.defaultdict(set)
                e["evidence"] = []
                e["macros"] = set()
                e["enum_usrs"] = set()
                e["tus"] = set()
                entities[key] = e

    for x in uses:
        key = x["key"]
        e = entities.get(key)
        if e is None:
            e = make_entity(key, decls)
            if e is not None:
                e["ops"] = collections.Counter()
                e["values"] = collections.defaultdict(int)
                e["op_values"] = collections.defaultdict(set)
                e["evidence"] = []
                e["macros"] = set()
                e["enum_usrs"] = set()
                e["tus"] = set()
                entities[key] = e
        if e is None:
            # A call-expression return use (`#ret`) can reference an implicit
            # template specialization whose FunctionDecl was not emitted as a
            # candidate decl (e.g. ml::FixStr<N>::size). Do not count that as
            # an orphan entity use; direct return entities still exist normally.
            if key.endswith("#ret") and key not in decls:
                continue
            orphan_keys[key] += 1
            continue
        op = x.get("op", "?")
        e["ops"][op] += 1
        if x.get("macro"):
            e["macros"].add(x["macro"])
        if x.get("enum_usr") and op in ENUM_DOMAIN_OPS:
            e["enum_usrs"].add(x["enum_usr"])
        if "value" in x and op in USEFUL_VALUE_OPS:
            v = int(x["value"])
            e["values"][v] += 1
            e["op_values"][op].add(v)
        if op != "read" and len(e["evidence"]) < 12:
            ev = {
                "op": op,
                "file": x.get("file"),
                "line": x.get("line"),
                "col": x.get("col"),
            }
            if "value" in x:
                ev["value"] = x["value"]
            if x.get("shift") is not None:
                ev["shift"] = x["shift"]
            if x.get("macro"):
                ev["macro"] = x["macro"]
            if x.get("enum_usr"):
                ev["enum_usr"] = x["enum_usr"]
            e["evidence"].append(ev)
    for key, e in entities.items():
        e["tus"] = key_tus.get(key, set())
        e["tu_count"] = len(e["tus"])

    # Phase-1 one-hop alias propagation: copy domain facts from a local/return
    # alias endpoint onto the field/param/global it is copied to or from. Uses
    # a snapshot so chains cannot collapse unrelated call graphs (Phase 2 builds
    # the full scored graph).
    alias_ops = {"init", "assign", "return"}
    prop_ops = sorted({
        "assign", "init", "eq", "ne", "switch", "switch_case",
        "call_arg", "return", "bitand", "bitor", "bitxor", "packed",
        "bit_index",
    })
    scalar_kinds = {"field", "param", "global"}
    alias_kinds = {"local", "return"}
    additions: dict[str, dict] = {}
    donors: dict[str, set[str]] = collections.defaultdict(set)
    donor_targets: dict[str, set[str]] = collections.defaultdict(set)
    prop_pairs: list[tuple[str, str]] = []

    def add_from(target_key: str, donor_key: str) -> None:
        donor = entities[donor_key]
        add = additions.setdefault(target_key, {
            "ops": collections.Counter(),
            "values": collections.defaultdict(int),
            "op_values": collections.defaultdict(set),
            "macros": set(),
            "enum_usrs": set(),
            "evidence": [],
        })
        for op in prop_ops:
            cnt = donor["ops"].get(op, 0)
            if cnt > add["ops"][op]:
                add["ops"][op] = cnt
            vs = donor["op_values"].get(op, set())
            if vs:
                add["op_values"][op] |= vs
                for v in vs:
                    add["values"][v] = max(add["values"][v], donor["values"].get(v, 0))
        add["macros"] |= donor["macros"]
        add["enum_usrs"] |= donor["enum_usrs"]
        for ev in donor["evidence"]:
            if len(add["evidence"]) < 12:
                tagged = dict(ev)
                tagged.setdefault("via", donor.get("display") or donor_key)
                add["evidence"].append(tagged)
        donors[target_key].add(donor_key)

    for ed in edges:
        if ed.get("op") not in alias_ops:
            continue
        src, dst = ed.get("src"), ed.get("dst")
        if src not in entities or dst not in entities:
            continue
        sk = entities[src].get("kind")
        dk = entities[dst].get("kind")
        pair = None
        if sk in scalar_kinds and dk in alias_kinds:
            pair = (src, dst)
        elif sk in alias_kinds and dk in scalar_kinds:
            pair = (dst, src)
        elif ed.get("op") in ("assign", "init") and sk == "param" and dk == "field":
            pair = (dst, src)
        elif ed.get("op") in ("assign", "init") and sk == "field" and dk == "param":
            pair = (src, dst)
        if pair:
            prop_pairs.append(pair)
            donor_targets[pair[1]].add(pair[0])

    # Generic helper returns can have hundreds of scalar targets; copying their
    # domains turns unrelated fields into false positives. Only use dedicated
    # small-fanout alias donors. Direct tu_count stays untouched.
    for target, donor in dict.fromkeys(prop_pairs):
        if len(donor_targets[donor]) <= 3:
            add_from(target, donor)

    for key, add in additions.items():
        e = entities[key]
        merged_ops = collections.Counter(e["ops"])
        for op, cnt in add["ops"].items():
            merged_ops[op] = max(merged_ops[op], cnt)
        merged_vals = collections.defaultdict(int, e["values"])
        for v, cnt in add["values"].items():
            merged_vals[v] = max(merged_vals[v], cnt)
        merged_op_vals = collections.defaultdict(
            set, {op: set(vs) for op, vs in e["op_values"].items()}
        )
        for op, vs in add["op_values"].items():
            merged_op_vals[op] |= vs
        for op, vs in merged_op_vals.items():
            merged_ops[op] = max(merged_ops[op], len(vs))
        e["ops"] = merged_ops
        e["values"] = merged_vals
        e["op_values"] = merged_op_vals
        e["macros"] |= add["macros"]
        e["enum_usrs"] |= add["enum_usrs"]
        merged_ev = []
        seen_ev = set()
        for ev in e["evidence"] + add["evidence"]:
            ek = json.dumps(ev, sort_keys=True, separators=(",", ":"))
            if ek not in seen_ev:
                seen_ev.add(ek)
                merged_ev.append(ev)
            if len(merged_ev) >= 20:
                break
        e["evidence"] = merged_ev
    for key, e in entities.items():
        for op, vs in e["op_values"].items():
            e["ops"][op] = max(e["ops"][op], len(vs))
        e["alias_size"] = 1 + len(donors.get(key, set()))
        e.pop("tus", None)

    tpath = targets_path or (REPO_ROOT / "tools" / "coop" / "targets.json")
    target_index = enum_domains.build_target_index(tpath)
    domains_data, comp_by_entity, comp_enum = enum_domains.build_domains(
        entities, edges, list(constsets.values()), enum_map
    )
    comp_sizes = {
        c["id"]: c["size"] for c in domains_data.get("equivalence_components", [])
    }

    results = []
    buckets: collections.Counter = collections.Counter()
    for e in entities.values():
        klass, score, notes = classify(e)
        e2 = {
            "key": e["key"],
            "base_key": e["base_key"],
            "display": e.get("display"),
            "kind": e.get("kind"),
            "name": e.get("name"),
            "qname": e.get("qname"),
            "file": e.get("file"),
            "line": e.get("line"),
            "col": e.get("col"),
            "type": e.get("type"),
            "canonical": e.get("canonical"),
            "width": e.get("width"),
            "sign": e.get("sign"),
            "is_enum": e.get("is_enum", False),
            "volatile": e.get("volatile", False),
            "const": e.get("const", False),
            "virtual": e.get("virtual", False),
            "scoped": e.get("scoped", False),
            "array_elem": e.get("array_elem", False),
            "array_len": e.get("array_len"),
            "bitfield": e.get("bitfield", False),
            "bitwidth": e.get("bitwidth", 0),
            "tu_count": e["tu_count"],
            "alias_size": e.get("alias_size", 1),
            "ops": dict(sorted(e["ops"].items())),
            "values": sorted(e["values"]),
            "value_counts": {str(k): v for k, v in sorted(e["values"].items())},
            "op_values": {k: sorted(e["op_values"][k]) for k in sorted(e["op_values"])},
            "macros": sorted(e["macros"]),
            "enum_usrs": sorted(e["enum_usrs"]),
            "evidence": e["evidence"],
            "class": klass,
            "score": round(score, 2),
            "notes": notes,
        }
        results.append(e2)
        buckets[klass] += 1

    enum_domains.join_targets(results, target_index)
    actions: collections.Counter = collections.Counter()
    for r in results:
        root = comp_by_entity.get(r["key"])
        reuse_usrs = enum_domains.enum_reuse_for(r, comp_by_entity, comp_enum, enum_map)
        r["component_id"] = root
        r["component_size"] = comp_sizes.get(root, 1) if root else 1
        r["reuse_enum_usrs"] = reuse_usrs
        r["reuse_enums"] = [
            {
                "usr": u,
                "name": enum_map.get(u, {}).get("name"),
                "qname": enum_map.get(u, {}).get("qname"),
            }
            for u in reuse_usrs[:6]
        ]
        mode, reason = enum_domains.action_mode(r, reuse_usrs, enum_map)
        abi_mode, abi_reason = enum_domains.storage_mode(r)
        r["action_mode"] = mode
        r["action_reason"] = reason
        r["abi_mode"] = abi_mode
        r["abi_reason"] = abi_reason
        cls = r["class"]
        if mode == enum_domains.MODE_REUSE:
            r["tier"] = "T1"
        elif cls == "nominal":
            if r["ops"].get("switch_case", 0) >= 4 or r["score"] >= 130:
                r["tier"] = "T1"
            elif r["score"] >= 70:
                r["tier"] = "T2"
            else:
                r["tier"] = "T3"
        elif cls == "bitflags":
            r["tier"] = "T1" if r["score"] >= 40 else ("T2" if r["score"] >= 15 else "T3")
        elif cls == "packed_bitfield":
            r["tier"] = "APPENDIX_PACKED"
        elif cls == "bool_candidate":
            r["tier"] = "APPENDIX_BOOL"
        else:
            r["tier"] = ""
        if mode != "NONE":
            actions[mode] += 1

    tier_order = {"T1": 0, "T2": 1, "T3": 2, "APPENDIX_PACKED": 3,
                  "APPENDIX_BOOL": 4, "": 5}
    results.sort(key=lambda x: (
        tier_order.get(x.get("tier", ""), 9),
        -x["score"], x["display"] or "", x["key"],
    ))
    out_dir.mkdir(parents=True, exist_ok=True)
    (out_dir / "candidates.json").write_text(
        json.dumps(
            {
                "summary": {
                    "tus": len(manifest),
                    "decls": len(decls),
                    "entities": len(entities),
                    "unique_uses": len(uses),
                    "unique_edges": len(edges),
                    "constsets": len(constsets),
                    "enums": len(enum_map),
                    "buckets": dict(sorted(buckets.items())),
                    "actions": dict(sorted(actions.items())),
                    "constant_clusters": len(domains_data.get("constant_clusters", [])),
                    "equivalence_components": len(domains_data.get("equivalence_components", [])),
                    "component_stats": domains_data.get("component_stats", {}),
                    "orphan_use_keys": len(orphan_keys),
                    "orphan_use_key_samples": sorted(orphan_keys)[:10],
                    "bad_json_lines": bad_json,
                },
                "candidates": results,
            },
            separators=(",", ":"),
        ) + "\n"
    )
    (out_dir / "domains.json").write_text(
        json.dumps(domains_data, separators=(",", ":")) + "\n"
    )

    with (out_dir / "candidates.csv").open("w", newline="") as fh:
        w = csv.writer(fh)
        w.writerow([
            "class", "tier", "action_mode", "abi_mode", "score", "kind", "display", "type",
            "width", "sign", "tu_count", "n_values", "values", "ops", "reuse_enums",
            "file", "line",
        ])
        for r in results:
            if r["class"] in ("skip", "not_candidate", "no_values"):
                continue
            w.writerow([
                r["class"], r["tier"], r["action_mode"], r.get("abi_mode"),
                r["score"], r["kind"], r["display"],
                r["type"], r["width"], r["sign"], r["tu_count"], len(r["values"]),
                ",".join(fmt_val(v) for v in r["values"][:16]),
                ",".join(f"{k}:{v}" for k, v in sorted(r["ops"].items())),
                ",".join((e.get("qname") or e.get("name") or e.get("usr") or "")
                         for e in r.get("reuse_enums", [])[:3]),
                r["file"], r["line"],
            ])

    compact = {"separators": (",", ":")}
    (out_dir / "enums.json").write_text(
        json.dumps({k: enum_map[k] for k in sorted(enum_map)}, **compact) + "\n"
    )
    (out_dir / "edges.json").write_text(
        json.dumps(sorted(edges, key=lambda e: (
            str(e.get("src")), str(e.get("dst")), str(e.get("op")),
            str(e.get("file")), int(e.get("line") or 0), int(e.get("col") or 0),
        )), **compact) + "\n"
    )
    (out_dir / "constsets.json").write_text(
        json.dumps(sorted(constsets.values(), key=lambda c: (
            str(c.get("file")), int(c.get("line") or 0), str(c.get("name")),
            tuple(c.get("values") or []),
        )), **compact) + "\n"
    )

    md = ["# Enum candidates (Phase 2)", ""]
    md.append(f"- TUs: {len(manifest)}; decls: {len(decls)}; entities: {len(entities)}; "
              f"unique uses: {len(uses)}; unique edges: {len(edges)}")
    md.append(f"- Buckets: {dict(sorted(buckets.items()))}")
    md.append(f"- Actions: {dict(sorted(actions.items()))}")
    cstats = domains_data.get("component_stats", {})
    md.append(f"- Equivalence components: {len(domains_data.get('equivalence_components', []))}; "
              f"constant clusters: {len(domains_data.get('constant_clusters', []))}; "
              f"excluded hubs: {cstats.get('excluded_hub_count', 0)}; "
              f"skipped edges: {cstats.get('skipped_cap_edges', 0)}")
    md.append(f"- Orphan use keys: {len(orphan_keys)}; malformed JSON lines: {bad_json}")
    md.append("")
    for klass in ("nominal", "bitflags", "packed_bitfield", "bool_candidate"):
        items = [r for r in results if r["class"] == klass]
        if not items:
            continue
        md.append(f"## {klass} ({len(items)})")
        md.append("")
        md.append("| tier | score | action (abi) | kind | name | type | values | ops | file:line | TUs |")
        md.append("|---|---:|---|---|---|---|---|---|---|---:|")
        limit = 80 if klass == "nominal" else 40
        for r in items[:limit]:
            vals = ", ".join(fmt_val(v) for v in r["values"][:12])
            ops = ", ".join(f"{k}:{v}" for k, v in sorted(r["ops"].items()) if k != "read")
            reuse = ", ".join(e.get("qname") or e.get("name") or "" for e in r.get("reuse_enums", [])[:2])
            if reuse:
                ops += f" -> {reuse}"
            action = r["action_mode"]
            if r.get("abi_mode") and r["abi_mode"] != action:
                action += f" ({r['abi_mode']})"
            md.append(
                f"| {r['tier']} | {r['score']} | {action} | {r['kind']} | "
                f"`{r['display']}` | {r['type']} | {vals} | {ops} | "
                f"{r['file']}:{r['line']} | {r['tu_count']} |"
            )
        md.append("")
    clusters = domains_data.get("constant_clusters", [])
    if clusters:
        md.append(f"## constant_clusters ({len(clusters)})")
        md.append("")
        md.append("| members | values | idf_weight |")
        md.append("|---:|---|---:|")
        for cl in clusters[:40]:
            vals = ", ".join(fmt_val(v) for v in cl["values"][:12])
            names = ", ".join(str(m.get("name")) for m in cl["members"][:6])
            md.append(f"| {len(cl['members'])} | {vals} | {cl['idf_weight']} |")
            md.append(f"| | {names} | |")
        md.append("")
    (out_dir / "REPORT.md").write_text("\n".join(md) + "\n")

    return {
        "summary": {
            "tus": len(manifest),
            "entities": len(entities),
            "buckets": dict(sorted(buckets.items())),
            "actions": dict(sorted(actions.items())),
            "constant_clusters": len(domains_data.get("constant_clusters", [])),
            "equivalence_components": len(domains_data.get("equivalence_components", [])),
            "component_stats": domains_data.get("component_stats", {}),
            "orphan_use_keys": len(orphan_keys),
            "bad_json_lines": bad_json,
        },
        "top": [r for r in results if r["class"] in ("nominal", "bitflags")][:20],
    }


def main() -> int:
    ap = argparse.ArgumentParser()
    ap.add_argument("--root", default=str(DEFAULT_ROOT))
    ap.add_argument("--manifest")
    ap.add_argument("--out", default=str(DEFAULT_ROOT / "analysis"))
    ap.add_argument("--json", action="store_true")
    args = ap.parse_args()
    root = pathlib.Path(args.root)
    manifest = pathlib.Path(args.manifest) if args.manifest else root / "manifest.json"
    out = pathlib.Path(args.out)
    res = analyze(root, manifest, out)
    if args.json:
        print(json.dumps(res, indent=2))
    else:
        print(json.dumps(res["summary"], indent=2))
        print("\nTop candidates:")
        for r in res["top"]:
            print(f"{r['score']:6.1f} {r['class']:10s} {r['kind']:7s} "
                  f"{r['display']}  [{r['type']}] vals={r['values'][:12]}")
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
