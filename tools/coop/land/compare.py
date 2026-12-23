"""Pure before/after snapshot comparison (the land gate's verdict)."""
from __future__ import annotations

import os
import re
from dataclasses import dataclass, field
from pathlib import Path

from tools.coop.land import bans, ledger

PASS_MARK = "✓"
_STALE_SOURCE_DIRS = ("src", "include", "libs")
_LINE_COMMENT = re.compile(r"//[^\n]*")


def find_stale_rename_refs(
    renames: dict[str, str],
    root: Path,
    *,
    overrides: dict[str, str | None] | None = None,
) -> dict[str, list[str]]:
    """Return ``{old_sym: [repo-relative files...]}`` still referencing *old_sym* after renames apply.

    Scans all gated source/header files under ``src/``, ``include/``, and ``libs/``
    (with comments and string literals masked via ``bans.mask``) plus every
    ``config/*/symbols.txt`` (with ``//`` comments stripped).  *overrides* may supply
    in-memory post-patch / post-rename text (or ``None`` for deleted files) without
    modifying *root* on disk.
    """
    active = {old: new for old, new in renames.items() if old and new and old != new}
    targets = set(active.values())
    olds = sorted(old for old in active if old not in targets)
    if not olds:
        return {}
    quick = re.compile("|".join(re.escape(o) for o in olds))
    sym_res = {
        o: re.compile(r"(?<![A-Za-z0-9_@$])" + re.escape(o) + r"(?![A-Za-z0-9_@$])")
        for o in olds
    }
    ov = overrides or {}
    hits: dict[str, set[str]] = {o: set() for o in olds}
    seen_rels: set[str] = set()

    # ``foo=foo__Q22cf3BarFv`` (unmangled name -> its own mangled member/overload): the bare
    # identifier legitimately stays in C++ source, so only symbols.txt can hold a stale ref
    # (a leftover extern "C" foo would still fail the link gate).
    src_skip = {o for o in olds if active[o].startswith(o + "__")}

    def _scan_source(rel: str, text: str) -> None:
        if not quick.search(text):
            return
        masked = bans.mask(text)
        for o, pat in sym_res.items():
            if o not in src_skip and pat.search(masked):
                hits[o].add(rel)

    def _scan_symbols(rel: str, text: str) -> None:
        if not quick.search(text):
            return
        stripped = _LINE_COMMENT.sub("", text)
        for o, pat in sym_res.items():
            if pat.search(stripped):
                hits[o].add(rel)

    for top in _STALE_SOURCE_DIRS:
        top_dir = root / top
        if not top_dir.is_dir():
            continue
        for dp, dns, fns in os.walk(top_dir):
            dns[:] = [d for d in dns if not d.startswith(".")]
            for fn in fns:
                if fn.startswith("."):
                    continue
                rel = os.path.relpath(os.path.join(dp, fn), root).replace(os.sep, "/")
                if not ledger.is_gated(rel):
                    continue
                seen_rels.add(rel)
                if rel in ov:
                    txt = ov[rel]
                    if txt is None:
                        continue
                else:
                    txt = (root / rel).read_text(encoding="utf-8", errors="replace")
                _scan_source(rel, txt)

    cfg_dir = root / "config"
    if cfg_dir.is_dir():
        for sp in sorted(cfg_dir.glob("*/symbols.txt")):
            if not sp.is_file():
                continue
            rel = sp.relative_to(root).as_posix()
            seen_rels.add(rel)
            if rel in ov:
                txt = ov[rel]
                if txt is None:
                    continue
            else:
                txt = sp.read_text(encoding="utf-8", errors="replace")
            _scan_symbols(rel, txt)

    # Also inspect override-only files (e.g. newly added files not yet on disk).
    for rel, txt in ov.items():
        if rel in seen_rels or txt is None:
            continue
        norm = rel.replace(os.sep, "/")
        if norm.startswith("config/") and norm.endswith("/symbols.txt"):
            _scan_symbols(norm, txt)
        elif norm.split("/", 1)[0] in _STALE_SOURCE_DIRS and ledger.is_gated(norm):
            _scan_source(norm, txt)

    return {o: sorted(fs) for o, fs in hits.items() if fs}


@dataclass(frozen=True)
class Violation:
    kind: str      # lost | data | extab | hard | missing | error | link | stale_rename
    unit: str
    detail: str


@dataclass
class Allowance:
    """An explicit, reasoned exception: ``unit kind:key +n -- reason``."""
    unit: str
    kind: str
    key: str
    amount: int
    reason: str

    @classmethod
    def parse(cls, text: str) -> "Allowance":
        head, _, reason = text.partition("--")
        if not reason.strip():
            raise ValueError(f"allowance needs a '-- reason': {text!r}")
        unit, spec, amt = head.split()
        kind, _, key = spec.partition(":")
        return cls(unit.removeprefix("main/"), kind, key, int(amt.lstrip("+")), reason.strip())


@dataclass
class Verdict:
    violations: list[Violation] = field(default_factory=list)
    gains: list[str] = field(default_factory=list)
    used_allowances: list[Allowance] = field(default_factory=list)

    @property
    def ok(self) -> bool:
        return not self.violations


def _norm(u: str) -> str:
    return u.removeprefix("main/")


def compare(before: dict, after: dict, renames: dict[str, str] | None = None,
            allowances: list[Allowance] | None = None,
            stale_refs: dict[str, list[str]] | None = None) -> Verdict:
    """Reject any regression anywhere in the tree.

    * every function ✓ before must be ✓ after (keys mapped through *renames*)
    * per section, the whole-tree sum of identical bytes must not fall
      (bytes moving between units, e.g. a split move, are conserved)
    * a unit whose extab passed must still pass (or name the still-unmatched function whose
      record changed: ``unit extab:SYMBOL 0 -- reason``)
    * no unit / unpaired header may gain a hard faithful category or ban
    * a unit present and measurable before must still be measurable after
    * the final link gains no missing / multiply-defined symbol
    """
    renames = renames or {}
    allow = {(a.unit, a.kind, a.key): a for a in (allowances or [])}
    v = Verdict()
    bu = {_norm(k): x for k, x in before.get("units", {}).items()}
    au = {_norm(k): x for k, x in after.get("units", {}).items()}
    berr = {_norm(k) for k in before.get("errors", {})}
    aerr = {_norm(k): e for k, e in after.get("errors", {}).items()}

    if before.get("build_ok", True) and not after.get("build_ok", True):
        v.violations.append(Violation("error", "*", "full build failed"))

    for old, files in sorted((stale_refs or {}).items()):
        if not files:
            continue
        target = renames.get(old, "?")
        shown = ", ".join(files[:10]) + (f" (+{len(files) - 10} more)" if len(files) > 10 else "")
        v.violations.append(
            Violation("stale_rename", old, f"stale-xref-rename ({old} -> {target}): still referenced in {shown}")
        )

    # Final link (link_gate result): no new missing / multiply-defined name,
    # no rise in any link error count.  Skipped when either side lacks it.
    if before.get("link") is not None and after.get("link") is not None:
        from tools.coop import link_gate
        regress, improve = link_gate.compare(before["link"], after["link"])
        v.violations += [Violation("link", "*", r) for r in regress]
        v.gains += [f"link {i}" for i in improve]

    # Split corrections: ``SRC merge:DST 0 -- reason`` folds unit SRC into DST
    # (evidence-backed TU merge).  SRC's functions are then checked in DST and
    # DST's hard baseline is the sum of both units.
    merge_al = [a for a in (allowances or []) if a.kind == "merge"]
    merges = {a.unit: _norm(a.key) for a in merge_al}
    # Documented ✓ drops: ``UNIT lost:SYMBOL 0 -- reason`` (design-approved real
    # class/header landings whose regain is logged; see docs/orchestrator_followups.md).
    lost_al = {(a.unit, a.key): a for a in (allowances or []) if a.kind == "lost"}
    extab_al = [a for a in (allowances or []) if a.kind == "extab"]
    v.used_allowances += [a for a in merge_al if a.unit in bu and a.unit not in au and merges[a.unit] in au]
    # Split corrections: ``SRC split:DST 0 -- reason`` (evidence-backed TU split, e.g. a
    # retail split that covered two TUs).  A function that left SRC may be ✓ in any of its
    # DST units, and the hard ratchet compares SRC+DSTs as one group.
    split_al = [a for a in (allowances or []) if a.kind == "split"]
    splits: dict[str, list[str]] = {}
    for a in split_al:
        splits.setdefault(a.unit, []).append(_norm(a.key))
    v.used_allowances += split_al

    for u, b in bu.items():
        a = au.get(u)
        if a is None and u in merges and merges[u] in au:
            a = {"fns": au[merges[u]].get("fns", {}), "extab": None}
        if a is None and u in splits and all(d in au for d in splits[u]):
            # SRC was split completely into its DSTs (the SRC unit is gone): its
            # functions are checked across the DSTs' union.
            fns: dict = {}
            for d in splits[u]:
                fns.update(au[d].get("fns", {}))
            # extab: the SRC's state must hold in every DST it was split into.
            a = {"fns": fns, "extab": not any(au[d].get("extab") is False for d in splits[u])}
        if a is None:
            v.violations.append(Violation("missing", u, "unit no longer measured"))
            continue
        if u in aerr and u not in berr:
            v.violations.append(Violation("error", u, aerr[u][:200]))
        afns = a.get("fns", {})
        for sym, mark in b.get("fns", {}).items():
            new = renames.get(sym, sym)
            am = afns.get(new)
            if am is None and u in splits:
                todo, seen = list(splits[u]), {u}
                while todo and am is None:
                    dst = todo.pop(0)
                    if dst in seen:
                        continue
                    seen.add(dst)
                    am = au.get(dst, {}).get("fns", {}).get(new)
                    todo += splits.get(dst, [])
            if mark == PASS_MARK and am != PASS_MARK and (u, sym) in lost_al:
                v.used_allowances.append(lost_al[(u, sym)])
            elif mark == PASS_MARK and am != PASS_MARK:
                v.violations.append(Violation("lost", u, f"{sym}{'' if new == sym else ' -> ' + new}: ✓ -> {am or 'absent'}"))
            elif mark != PASS_MARK and am == PASS_MARK:
                v.gains.append(f"{u}: {new} -> ✓")
        # A merge DST inherits its SRCs' extab state: the baseline passes only
        # if DST and every unit merged into it passed.
        b_extab = b.get("extab")
        for src, dst in merges.items():
            if dst == u and src in bu and bu[src].get("extab") is False:
                b_extab = False
        if b_extab is True and a.get("extab") is False:
            # `UNIT extab:SYMBOL 0 -- reason`: the changed exception record belongs to SYMBOL, which
            # is unmatched on both sides, so its record cannot be judged against retail yet.
            eal = [x for x in extab_al if x.unit == u]
            bad = [x.key for x in eal
                   if b.get("fns", {}).get(x.key, PASS_MARK) == PASS_MARK
                   or afns.get(renames.get(x.key, x.key), PASS_MARK) == PASS_MARK]
            if eal and not bad:
                v.used_allowances += eal
            else:
                note = f" (extab allowance needs a function unmatched before and after: {', '.join(bad)})" if bad else ""
                v.violations.append(Violation("extab", u, "extab/extabindex now mismatch" + note))

    # whole-tree data conservation per section
    secs: set[str] = set()
    for x in list(bu.values()) + list(au.values()):
        secs |= set(x.get("data", {}))
    for s in sorted(secs):
        tb = sum(x.get("data", {}).get(s, 0) for x in bu.values())
        ta = sum(x.get("data", {}).get(s, 0) for x in au.values())
        if ta < tb:
            drops = sorted(
                ((u, bu[u].get("data", {}).get(s, 0) - au.get(u, {}).get("data", {}).get(s, 0)) for u in bu),
                key=lambda t: -t[1])
            who = ", ".join(f"{u} -{d}" for u, d in drops if d > 0)[:300]
            # `UNIT data:SECTION N -- reason`: a reviewed drop of up to N identical bytes in SECTION,
            # covering the named units' drops (net-gain lane patches, policy 2026-12-05).
            dal = [a for a in (allowances or []) if a.kind == "data" and a.key == s]
            covered = {a.unit: a.amount for a in dal}
            uncovered = [(u, d) for u, d in drops if d > 0 and d > covered.get(u, 0)]
            if dal and not uncovered:
                v.used_allowances += dal
            else:
                v.violations.append(Violation("data", "*", f"{s}: {tb} -> {ta} identical bytes ({who})"))
        elif ta > tb:
            v.gains.append(f"data {s}: +{ta - tb} identical bytes")

    # hard faithful categories + bans: per-unit and per-unpaired-header ratchet
    # ban counters the *baseline* measured (older snapshots predate some)
    known_bans = set(before.get("ban_keys") or [
        k[4:] for grp in ("units", "headers") for u in before.get(grp, {}).values()
        for k in u.get("hard", {}) if k.startswith("ban:")])

    def ratchet(bmap: dict, amap: dict):
        for name, a in amap.items():
            b = bmap.get(name, {})
            for cat, n in a.get("hard", {}).items():
                if cat.startswith("ban:") and cat[4:] not in known_bans:
                    continue  # counter the baseline never measured
                rise = n - b.get("hard", {}).get(cat, 0)
                if rise <= 0:
                    continue
                al = allow.get((name, "hard", cat))
                if al and rise <= al.amount:
                    v.used_allowances.append(al)
                    continue
                v.violations.append(Violation("hard", name, f"{cat} +{rise}"))
    hb = dict(bu)
    # A merge SRC may also be an unpaired-header pseudo-unit (``hdr/...``) that the
    # patch deletes by inlining it into its only includer: its hard baseline then
    # moves into DST.
    hdr_before = {_norm(k): x for k, x in before.get("headers", {}).items()}
    hdr_after = {_norm(k) for k in after.get("headers", {})}
    for src, dst in merges.items():
        srcrec = bu.get(src)
        if srcrec is None and src in hdr_before and src not in hdr_after:
            srcrec = hdr_before[src]
            v.used_allowances += [a for a in merge_al if a.unit == src]
        if srcrec is not None and dst in bu:
            tot = dict(hb[dst].get("hard", {}))
            for cat, n in srcrec.get("hard", {}).items():
                tot[cat] = tot.get(cat, 0) + n
            hb[dst] = {**hb[dst], "hard": tot}
    ha = dict(au)
    # union split groups (a unit may be both a split source and a destination)
    parent: dict[str, str] = {}
    def find(x: str) -> str:
        while parent.get(x, x) != x:
            x = parent[x]
        return x
    for src, dsts in splits.items():
        for d in dsts:
            parent[find(d)] = find(src)
    groups: dict[str, list[str]] = {}
    for nm in set(parent) | set(splits):
        groups.setdefault(find(nm), []).append(nm)
    def tot(m, names):
        t: dict[str, int] = {}
        for nm in names:
            for cat, n in m.get(nm, {}).get("hard", {}).items():
                t[cat] = t.get(cat, 0) + n
        return t
    for rep, names in groups.items():
        gb, ga = tot(hb, names), tot(au, names)
        for nm in names:
            hb[nm] = {**hb.get(nm, {}), "hard": {}}
            ha[nm] = {**ha.get(nm, {}), "hard": {}}
        hb[rep] = {**hb[rep], "hard": gb}
        ha[rep] = {**ha[rep], "hard": ga}
    ratchet(hb, ha)
    ratchet({_norm(k): x for k, x in before.get("headers", {}).items()},
            {_norm(k): x for k, x in after.get("headers", {}).items()})
    return v


def format_verdict(v: Verdict) -> str:
    lines = [f"LAND GATE: {'PASS' if v.ok else 'REJECT'}"]
    for x in v.violations:
        lines.append(f"  [{x.kind}] {x.unit}: {x.detail}")
    for a in v.used_allowances:
        lines.append(f"  [allowed] {a.unit} {a.kind}:{a.key} +{a.amount} -- {a.reason}")
    if v.gains:
        lines.append(f"  gains: {len(v.gains)}")
        lines += [f"    {g}" for g in v.gains[:40]]
    return "\n".join(lines)
