"""Whole-tree measurement snapshot for the land gate.

A snapshot is a JSON dict::

    {"units": {unit: {"fns": {retail_symbol: mark},
                      "data": {section: identical_bytes},
                      "extab": bool | None,
                      "hard": {category: n}}},
     "headers": {"hdr/...": {"hard": {...}}},
     "build_ok": bool, "errors": {unit: str}}

Objects must already be built (the caller runs one locked full build);
hexdiff runs with ``--no-build`` so units can be measured in parallel.
"""
from __future__ import annotations

import json
import os
import re
import subprocess
import sys
from concurrent.futures import ThreadPoolExecutor
from pathlib import Path

from tools.coop.land import bans

ROOT = Path(__file__).resolve().parents[3]
PY = sys.executable
_IDENT = re.compile(r"(\d+) bytes identical")
_TAIL = re.compile(r"\+ 0x([0-9A-Fa-f]+) retail link tail padding")


def _project(root: Path = ROOT):
    from tools.coop.lib.config import load_config
    from tools.coop.lib.project import Project
    cfg = load_config(None, root)
    return Project(cfg), cfg


def section_identical(detail: str) -> int:
    """Identical bytes credited for one data-section result line."""
    m = _IDENT.search(detail)
    if not m:
        return 0
    t = _TAIL.search(detail)
    return int(m.group(1)) + (int(t.group(1), 16) if t else 0)


FN_CACHE = ROOT / "tools" / "coop" / "land" / "state" / "fn_cache.json"
# Inputs that change any unit's hexdiff verdict besides its own two objects.
# Per-tree inputs come from *root* (e.g. an isolated landtree); tool scripts
# always come from the main repo ROOT.
# symbols.txt and targets.json are NOT whole-file inputs: hexdiff only looks
# them up by name/address, so each unit keys on the slice that can reach it
# (see _UnitSlices).
# splits.txt and ldscript.lcf are not whole-file inputs either.  hexdiff reads
# them in exactly two ways:
#   * reloc_canon.LinkerLayout: the per-section min/max bounds over all units
#     and the linker-script absolutes evaluated from them -> _layout_digest()
#     (part of the global key);
#   * the unit's own split entry (full_match.unit_section_bases, the weak_dedup
#     owner test and dead-strip coverage, the object_size .text budget), resolved
#     by unit name -> _UnitSlices.  weak_dedup's owner test only asks whether a
#     weak symbol's retail address is in *this* unit's ranges (another unit and
#     no unit are treated alike), so it needs nothing beyond those ranges and
#     the symbol's symbols.txt line.
# The data/extab cache reads the whole link (weak dedup + linked layout), so it
# still keys on both files whole (_DATA_INPUTS).
# Everything else here is still all-or-nothing.
_ROOT_GLOBAL_INPUTS = (
    "objdiff.json",
    "coop.json",
)
_DATA_INPUTS = (
    "config/{r}/splits.txt",
    "build/{r}/ldscript.lcf",
)
_TOOL_GLOBAL_INPUTS = (
    "tools/coop/hexdiff.py",
    "tools/coop/lib/*.py",
)
_GLOBAL_INPUTS = _ROOT_GLOBAL_INPUTS + _TOOL_GLOBAL_INPUTS


def fn_cache_path(root: Path = ROOT) -> Path:
    """Per-tree hexdiff function-mark cache (isolated landtrees get their own file)."""
    if root.resolve() == ROOT.resolve():
        return FN_CACHE
    return root / "build" / "fn_cache.json"


def _sha(path: Path) -> str:
    import hashlib
    try:
        return hashlib.sha1(path.read_bytes()).hexdigest()
    except OSError:
        return "-"


def _files_key(region: str, pats, root: Path = ROOT) -> str:
    import hashlib
    h = hashlib.sha1()
    for p in pats:
        pat = p.format(r=region)
        for f in sorted(root.glob(pat)) or [root / pat]:
            h.update(f"{f.name}:{_sha(f)}".encode())
    return h.hexdigest()


def _layout_digest(region: str, root: Path = ROOT) -> str:
    """What reloc_canon.LinkerLayout takes from splits.txt and ldscript.lcf:
    per-section bounds and the linker absolutes.  Moving a range between units
    leaves both unchanged.  Falls back to the whole files if they don't load."""
    from tools.coop.lib.reloc_canon import LinkerLayout
    try:
        lay = LinkerLayout.load(root, region)
        return repr((sorted((k, v.start, v.end) for k, v in lay.sections.items()),
                     sorted(lay.linker_absolutes.items())))
    except Exception:
        return "raw:" + _files_key(region, _DATA_INPUTS, root)


def _global_key(region: str, root: Path = ROOT) -> str:
    import hashlib
    h = hashlib.sha1()
    h.update(_files_key(region, _ROOT_GLOBAL_INPUTS, root).encode())
    h.update(_files_key(region, _TOOL_GLOBAL_INPUTS, ROOT).encode())
    h.update(_layout_digest(region, root).encode())
    return h.hexdigest()


def _elf_names(path: Path) -> set[str]:
    """Every string in the object's STRTAB sections (symbol names, defined or
    referenced).  Over-approximates the names hexdiff can look up for it."""
    import struct
    try:
        data = path.read_bytes()
    except OSError:
        return set()
    if data[:4] != b"\x7fELF" or len(data) < 0x34:
        return set()
    end = ">" if data[5] == 2 else "<"
    shoff, = struct.unpack_from(end + "I", data, 0x20)
    shentsize, shnum = struct.unpack_from(end + "HH", data, 0x2E)
    names: set[str] = set()
    for i in range(shnum):
        off = shoff + i * shentsize
        if off + 0x28 > len(data):
            break
        _n, typ, _f, _a, sh_off, sh_size = struct.unpack_from(end + "IIIIII", data, off)
        if typ == 3:  # SHT_STRTAB
            names.update(x.decode("latin-1") for x in data[sh_off:sh_off + sh_size].split(b"\0") if x)
    return names


class _UnitSlices:
    """Per-unit digest of the symbols.txt lines, targets.json rows and
    splits.txt entry a unit's hexdiff verdict can depend on: entries named in
    either of its objects (also by the short/prefix spellings that full_match's
    alias lookup and weak_dedup's retail-name test accept), entries whose
    address falls inside its split ranges, targets rows owned by the unit, and
    the unit's own split ranges as hexdiff resolves them.  A rename, or a range
    moved between two other units, leaves the digest unchanged."""

    def __init__(self, region: str, root: Path = ROOT):
        import bisect
        self._bisect = bisect
        self.sym_by_name: dict[str, list[str]] = {}
        self.sym_by_short: dict[str, list[str]] = {}
        self.sym_by_addr: list[tuple[int, str]] = []
        try:
            for line in (root / "config" / region / "symbols.txt").read_text(encoding="utf-8", errors="replace").splitlines():
                m = re.match(r"^(\S+)\s*=\s*(\S+?):(0x[0-9A-Fa-f]+)", line)
                if not m:
                    continue
                self.sym_by_name.setdefault(m.group(1), []).append(line)
                short = m.group(1).split("__", 1)[0]
                if short:
                    self.sym_by_short.setdefault(short, []).append(line)
                self.sym_by_addr.append((int(m.group(3), 16), line))
        except OSError:
            pass
        self.sym_by_addr.sort()
        self.sym_addrs = [a for a, _ in self.sym_by_addr]
        self.rows_by_name: dict[str, list[str]] = {}
        self.rows_by_unit: dict[str, list[str]] = {}
        self.rows_by_addr: list[tuple[int, str]] = []
        try:
            rows = json.loads((root / "tools" / "coop" / "targets.json").read_text(encoding="utf-8")).get("targets", [])
        except (OSError, ValueError):
            rows = []
        for row in rows:
            txt = json.dumps(row, sort_keys=True)
            for k in ("symbol", "function"):
                v = row.get(k)
                if isinstance(v, str) and v:
                    self.rows_by_name.setdefault(v, []).append(txt)
            u = row.get("unit")
            if isinstance(u, str) and u:
                self.rows_by_unit.setdefault(u.removeprefix("main/"), []).append(txt)
            a = row.get("address")
            try:
                a = int(a, 16) if isinstance(a, str) else a
            except ValueError:
                a = None
            if isinstance(a, int):
                self.rows_by_addr.append((a, txt))
        self.rows_by_addr.sort()
        self.row_addrs = [a for a, _ in self.rows_by_addr]
        # The unit's own split entry, resolved the way hexdiff resolves it.
        from tools.coop.lib.weak_dedup import load_unit_ranges
        from tools.symbolrecover.lib.xref import load_splits
        splits = root / "config" / region / "splits.txt"
        try:
            self.unit_ranges = load_unit_ranges(splits)
            self.split_units = load_splits(splits)
        except OSError:
            self.unit_ranges, self.split_units = [], []
        self.owner_ranges: dict[str, list[tuple[str, int, int]]] = {}
        for u, sec, a, b in self.unit_ranges:
            self.owner_ranges.setdefault(u, []).append((sec, a, b))
        self.ranges: dict[str, list[tuple[int, int]]] = {}
        unit = None
        try:
            for line in (root / "config" / region / "splits.txt").read_text(encoding="utf-8").splitlines():
                m = re.match(r"^(\S.*):\s*$", line)
                if m:
                    unit = None if m.group(1) == "Sections" else re.sub(r"\.[^./]+$", "", m.group(1))
                    continue
                m = re.match(r"^\s+(\S+)\s+start:(0x[0-9A-Fa-f]+)\s+end:(0x[0-9A-Fa-f]+)", line)
                if m and unit is not None:
                    self.ranges.setdefault(unit, []).append((int(m.group(2), 16), int(m.group(3), 16)))
        except OSError:
            pass

    def _span(self, addrs, items, lo, hi):
        i = self._bisect.bisect_left(addrs, lo)
        j = self._bisect.bisect_left(addrs, hi)
        return [t for _, t in items[i:j]]

    def _split_entry(self, unit_name: str) -> str:
        from tools.coop.lib.object_size import find_split_unit
        from tools.coop.lib.weak_dedup import resolve_unit
        owner = resolve_unit(self.unit_ranges, unit_name)
        su = find_split_unit(self.split_units, unit_name)
        budget = (su.path, su.text_start, su.text_end) if su is not None else None
        return "split:" + repr((owner, sorted(self.owner_ranges.get(owner, ())), budget))

    def digest(self, unit_name: str, names: set[str]) -> str:
        import hashlib
        u = unit_name.removeprefix("main/")
        picked: set[str] = set()
        for n in names:
            picked.update(self.sym_by_name.get(n, ()))
            picked.update(self.rows_by_name.get(n, ()))
            # full_match._named_address: symbols whose short name is n, and
            # n's own short name.  weak_dedup._has_retail_name: every
            # "__"-prefix of n.
            picked.update(self.sym_by_short.get(n, ()))
            short = n.split("__", 1)[0]
            if short and short != n:
                picked.update(self.sym_by_name.get(short, ()))
                picked.update(self.sym_by_short.get(short, ()))
            pos = n.find("__", 1)
            while pos != -1:
                picked.update(self.sym_by_name.get(n[:pos], ()))
                pos = n.find("__", pos + 1)
        picked.update(self.rows_by_unit.get(u, ()))
        for lo, hi in self.ranges.get(u, ()):
            picked.update(self._span(self.sym_addrs, self.sym_by_addr, lo, hi))
            picked.update(self._span(self.row_addrs, self.rows_by_addr, lo, hi))
        picked.add(self._split_entry(unit_name))
        h = hashlib.sha1()
        for t in sorted(picked):
            h.update(t.encode())
            h.update(b"\n")
        return h.hexdigest()


def _unit_key(project, unit, gkey: str, root: Path = ROOT, slices: "_UnitSlices | None" = None) -> str | None:
    if unit.base_path is None or unit.target_path is None:
        return None
    b = unit.base_path if Path(unit.base_path).is_absolute() else root / unit.base_path
    t = unit.target_path if Path(unit.target_path).is_absolute() else root / unit.target_path
    if not b.is_file() or not t.is_file():
        return None
    key = f"{gkey}:{_sha(b)}:{_sha(t)}"
    if slices is not None:
        key += ":" + slices.digest(unit.name, _elf_names(b) | _elf_names(t))
    return key


def _load_fn_cache(path: Path = FN_CACHE) -> dict:
    try:
        return json.loads(path.read_text())
    except (OSError, json.JSONDecodeError):
        return {}


def _save_fn_cache(cache: dict, path: Path = FN_CACHE) -> None:
    path.parent.mkdir(parents=True, exist_ok=True)
    tmp = path.with_name(f".{path.name}.tmp.{os.getpid()}")
    tmp.write_text(json.dumps(cache))
    tmp.replace(path)


def measure_functions(unit: str, timeout: int = 300, root: Path = ROOT) -> tuple[dict[str, str] | None, str]:
    """{retail symbol: mark} from hexdiff --all --json --no-build."""
    env = dict(os.environ)
    env["XB_REPO_ROOT"] = str(root)
    try:
        r = subprocess.run(
            [PY, str(ROOT / "tools" / "coop" / "hexdiff.py"), unit, "--all", "--json", "--no-build", "--no-baseline"],
            cwd=root, env=env, capture_output=True, text=True, timeout=timeout)
    except subprocess.TimeoutExpired:
        return None, "hexdiff timeout"
    try:
        d = json.loads(r.stdout)
    except json.JSONDecodeError:
        return None, (r.stderr or r.stdout).strip()[-300:]
    return {f["symbol"]: f.get("mark", "?") for f in d.get("functions", [])}, ""


def measure_data(project, cfg, unit_obj, layout, root: Path = ROOT) -> tuple[dict[str, int], bool | None]:
    from tools.coop import run as runmod
    from tools.coop.lib.data_match import check_data_sections, check_extab_sections, has_data_sections

    retail, decomp = runmod._data_object_paths(project, unit_obj)
    if retail is None or decomp is None:
        return {}, None
    retail_p = Path(retail) if Path(retail).is_absolute() else root / retail
    decomp_p = Path(decomp) if Path(decomp).is_absolute() else root / decomp
    if not retail_p.is_file() or not decomp_p.is_file():
        return {}, None
    if not has_data_sections(decomp_p) and not has_data_sections(retail_p):
        data = {}
    else:
        view = runmod._linked_object(project, cfg, unit_obj, decomp_p)
        res = check_data_sections(retail_p, view.path)
        data = {s.name: section_identical(s.detail) for s in res.sections}
        decomp_p = view.path
    ex = check_extab_sections(retail_p, decomp_p, layout=layout)
    return data, bool(ex.ok)


def measure_hard(root: Path = ROOT) -> tuple[dict[str, dict[str, int]], dict[str, dict[str, int]]]:
    """Per-unit and per-unpaired-header hard counts: faithful HARD + extra bans."""
    from tools.coop import faithful
    memo = _load_text_memo()
    faithful.SMELL_MEMO = memo.setdefault("smells", {})
    bans_memo = memo.setdefault("bans", {})
    try:
        m = faithful.measure("us", root=root)
        hdr = faithful.measure_unpaired_headers(m, root=root)
    finally:
        faithful.SMELL_MEMO = None

    def ban_count(text: str, path: str) -> dict[str, int]:
        import hashlib
        key = hashlib.sha1(text.encode("utf-8", "surrogatepass")).hexdigest()
        # path-scoped counters (bans.pseudo_member) make the result depend on
        # the file's kind, not just its text: key on that too
        if not bans.pseudo_member_applies(path):
            key += ":np"
        hit = bans_memo.get(key)
        if hit is None:
            hit = bans_memo[key] = bans.count(text, path)
        bans_memo.setdefault("__used__", set()).add(key)
        return hit

    def ban_counts(paths):
        tot: dict[str, int] = {}
        for p in paths:
            if not p:
                continue
            f = root / p
            if f.is_file():
                for k, v in ban_count(f.read_text(encoding="utf-8", errors="replace"), str(p)).items():
                    tot["ban:" + k] = tot.get("ban:" + k, 0) + v
        return tot

    units = {u: {**dict(v["hard"]), **ban_counts([v.get("source"), v.get("header")])} for u, v in m.items()}
    headers = {}
    for name, v in hdr.items():
        src = name.removeprefix(faithful.HEADER_PSEUDO_PREFIX)
        headers[name] = {**dict(v["hard"]), **ban_counts([src])}
    _save_text_memo(memo)
    return units, headers


TEXT_MEMO = ROOT / "tools" / "coop" / "land" / "state" / "text_memo.json"
# Counter code: a change here drops the whole memo.
_TEXT_MEMO_TOOLS = ("tools/coop/faithful.py", "tools/coop/land/bans.py")


def _text_memo_tools_key() -> str:
    return ":".join(_sha(ROOT / p) for p in _TEXT_MEMO_TOOLS)


def _load_text_memo() -> dict:
    """Per-text smell/ban counts from earlier runs (content-hash keyed)."""
    try:
        d = json.loads(TEXT_MEMO.read_text())
    except (OSError, json.JSONDecodeError):
        return {}
    return d if d.get("tools") == _text_memo_tools_key() else {}


def _save_text_memo(memo: dict) -> None:
    out = {"tools": _text_memo_tools_key()}
    for k in ("smells", "bans"):
        d = memo.get(k, {})
        used = d.pop("__used__", set())
        out[k] = {h: v for h, v in d.items() if h in used}  # prune texts no longer present
    TEXT_MEMO.parent.mkdir(parents=True, exist_ok=True)
    tmp = TEXT_MEMO.with_name(f".{TEXT_MEMO.name}.tmp.{os.getpid()}")
    tmp.write_text(json.dumps(out))
    tmp.replace(TEXT_MEMO)


def take(units: list[str] | None = None, jobs: int | None = None, build_ok: bool = True, root: Path = ROOT) -> dict:
    from tools.coop import run as runmod
    project, cfg = _project(root)
    all_units = project.load_objdiff_units()
    if units is not None:
        want = {u.removeprefix("main/") for u in units}
        all_units = [u for u in all_units if u.name.removeprefix("main/") in want]
    layout = runmod._extab_layout(project, cfg)
    out: dict = {"units": {}, "headers": {}, "errors": {}, "build_ok": build_ok}

    # hexdiff subprocesses in parallel; data/extab in-process and sequential
    # (weak_dedup's linked view writes a cache, so keep it single-threaded).
    # Function marks are cached per unit by (decomp object, retail object,
    # global inputs) so unchanged units are not re-diffed.
    import time
    jobs = jobs or os.cpu_count() or 4
    t0 = time.monotonic()
    gkey = _global_key(cfg.region, root=root)
    cache_path = fn_cache_path(root)
    cache = _load_fn_cache(cache_path)
    slices = _UnitSlices(cfg.region, root=root)
    keys = {u.name: _unit_key(project, u, gkey, root=root, slices=slices) for u in all_units}
    verify = os.environ.get("XB_FN_CACHE_VERIFY") == "1"  # re-diff everything, report cache disagreements
    todo = [u for u in all_units if verify or not (keys[u.name] and cache.get(u.name, [None])[0] == keys[u.name])]
    stale_hits = {u.name: cache[u.name][1] for u in todo
                  if verify and keys[u.name] and cache.get(u.name, [None])[0] == keys[u.name]}
    fn_results = {u.name: (cache[u.name][1], "") for u in all_units if u not in todo}
    with ThreadPoolExecutor(max_workers=jobs) as ex:
        fn_results.update(zip([u.name for u in todo], ex.map(lambda u: measure_functions(u.name, root=root), todo)))
    for name, cached in stale_hits.items():
        fresh = fn_results[name][0]
        if fresh is not None and fresh != cached:
            print(f"[fn-cache] STALE HIT {name}: cache disagrees with a fresh diff", file=sys.stderr)
    for u in todo:
        fns, err = fn_results[u.name]
        if fns is not None and not err and keys[u.name]:
            cache[u.name] = [keys[u.name], fns]
    out["measured"] = len(todo)
    print(f"[time] hexdiff {len(todo)}/{len(all_units)} units {time.monotonic() - t0:.0f}s", file=sys.stderr, flush=True)
    t0 = time.monotonic()
    # Data/extab results are cached on the same per-unit key (plus run.py,
    # which owns the linked-view / extab plumbing).
    dcache = cache.setdefault("__data__", {})
    run_sha = _sha(ROOT / "tools" / "coop" / "run.py") + ":" + _files_key(cfg.region, _DATA_INPUTS, root)
    for u in all_units:
        fns, err = fn_results[u.name]
        dkey = f"{keys[u.name]}:{run_sha}" if keys[u.name] else None
        hit = dcache.get(u.name)
        if dkey and hit and hit[0] == dkey and not verify:
            data, extab = hit[1], hit[2]
        else:
            try:
                data, extab = measure_data(project, cfg, u, layout, root=root)
                if verify and dkey and hit and hit[0] == dkey and [hit[1], hit[2]] != [data, extab]:
                    print(f"[fn-cache] STALE DATA HIT {u.name}", file=sys.stderr)
                if dkey:
                    dcache[u.name] = [dkey, data, extab]
            except Exception as exc:  # measurement failure is recorded, never treated as a pass
                data, extab, err = {}, None, (err + f" data:{exc!r}").strip()
                dcache.pop(u.name, None)
        out["units"][u.name] = {"fns": fns or {}, "data": data, "extab": extab}
        if fns is None or err:
            out["errors"][u.name] = err or "no hexdiff result"
    _save_fn_cache(cache, cache_path)
    print(f"[time] data/extab {time.monotonic() - t0:.0f}s", file=sys.stderr, flush=True)
    t0 = time.monotonic()
    hard, headers = measure_hard(root=root)
    print(f"[time] hard/bans {time.monotonic() - t0:.0f}s", file=sys.stderr, flush=True)
    for name, rec in out["units"].items():
        rec["hard"] = hard.get(name, {})
    out["headers"] = {k: {"hard": v} for k, v in headers.items()}
    out["ban_keys"] = list(bans.KEYS)
    return out


def save(snap: dict, path: Path) -> None:
    path.parent.mkdir(parents=True, exist_ok=True)
    tmp = path.with_suffix(path.suffix + ".tmp")
    tmp.write_text(json.dumps(snap, sort_keys=True))
    tmp.replace(path)


def load(path: Path) -> dict:
    return json.loads(Path(path).read_text())
