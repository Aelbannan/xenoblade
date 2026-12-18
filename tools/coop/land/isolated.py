"""Isolated build/measurement tree for the land gate.

Lets ``tools.coop.land apply --isolated`` gate and land plans while in-flight
matching agents are editing other files in the main working tree:

* Maintains a persistent mirror at ``.scratch/landtree`` (gitignored) with its
  own ``build/us`` directory and read-only symlinks to ``orig/``, ``.venv/``,
  ``build/{compilers,tools,binutils}``, and read-only ``tools/`` entries.
* Syncs gated files in ``landtree`` to their **ledgered** state (never copying
  unledgered in-flight edits from the main tree), reconstructing dirty files
  from ``state/blobs/`` or read-only ``.git/objects`` without invoking ``git``.
* Only rewrites files whose bytes actually changed so incremental ``ninja``
  in ``landtree`` stays fast.
* Before copying a passing plan's files back to the main tree, checks that no
  plan file in the main tree differs from its pre-group ledgered state
  (reporting ``CONFLICT`` and skipping the plan if an in-flight agent owns it).
"""
from __future__ import annotations

import json
import contextlib
import fcntl
import os
import subprocess
import tempfile
import struct
import zlib
from dataclasses import dataclass, field
from pathlib import Path
from typing import Iterable

from tools.coop.land import ledger

ROOT = ledger.ROOT
DEFAULT_LANDTREE = ROOT / ".scratch" / "landtree"

_TOP_SYMLINKS = ("orig", ".venv", "ninja", "coop.json", "docs", "assets")
_BUILD_SYMLINKS = ("compilers", "tools", "binutils")
_TOOLS_SKIP = frozenset({"coop", "__pycache__", "pi_harness"})
_COOP_SKIP_EXACT = frozenset({"__pycache__", "targets.json"})
_COOP_SKIP_PREFIX = ("targets.json.",)

_IGNORED_SUFFIXES = (".ctx.c", ".ctx.d", ".d", ".o", ".tmp", ".orig", ".rej", ".bak")
_PACK_IDX_MAGIC = b"\xfftOc"
_OBJ_BLOB = 3
_OBJ_OFS_DELTA = 6
_OBJ_REF_DELTA = 7


class SyncError(RuntimeError):
    """Raised when a dirty main-tree file's ledgered state cannot be reconstructed."""


@dataclass
class SyncReport:
    written: list[str] = field(default_factory=list)
    removed: list[str] = field(default_factory=list)
    dirty_synced: list[str] = field(default_factory=list)
    dirty_skipped_new: list[str] = field(default_factory=list)
    needs_configure: bool = False


# --------------------------------------------------------------------------- read-only git object store
def _resolve_git_dir(git_path: Path) -> Path | None:
    if git_path.is_dir():
        return git_path
    if git_path.is_file():
        txt = git_path.read_text(encoding="utf-8", errors="replace").strip()
        if txt.startswith("gitdir:"):
            target = txt.split(":", 1)[1].strip()
            p = Path(target)
            return p if p.is_absolute() else (git_path.parent / p).resolve()
    return None


def _read_varint_le(buf: bytes, pos: int) -> tuple[int, int]:
    val = 0
    shift = 0
    while True:
        b = buf[pos]
        pos += 1
        val |= (b & 0x7F) << shift
        if not (b & 0x80):
            return val, pos
        shift += 7


def _apply_git_delta(base: bytes, delta: bytes) -> bytes:
    pos = 0
    src_size, pos = _read_varint_le(delta, pos)
    if src_size != len(base):
        raise ValueError(f"delta base size mismatch: {src_size} != {len(base)}")
    dst_size, pos = _read_varint_le(delta, pos)
    out = bytearray()
    n = len(delta)
    while pos < n:
        cmd = delta[pos]
        pos += 1
        if cmd & 0x80:
            cp_off = 0
            cp_size = 0
            if cmd & 0x01:
                cp_off |= delta[pos]; pos += 1
            if cmd & 0x02:
                cp_off |= delta[pos] << 8; pos += 1
            if cmd & 0x04:
                cp_off |= delta[pos] << 16; pos += 1
            if cmd & 0x08:
                cp_off |= delta[pos] << 24; pos += 1
            if cmd & 0x10:
                cp_size |= delta[pos]; pos += 1
            if cmd & 0x20:
                cp_size |= delta[pos] << 8; pos += 1
            if cmd & 0x40:
                cp_size |= delta[pos] << 16; pos += 1
            if cp_size == 0:
                cp_size = 0x10000
            out.extend(base[cp_off:cp_off + cp_size])
        elif cmd > 0:
            out.extend(delta[pos:pos + cmd])
            pos += cmd
        else:
            raise ValueError("invalid delta opcode 0")
    if len(out) != dst_size:
        raise ValueError(f"delta result size mismatch: {len(out)} != {dst_size}")
    return bytes(out)


class _PackIndex:
    """Minimal read-only reader for git pack index v2 (.idx) + .pack."""

    def __init__(self, idx_path: Path):
        self.idx_path = idx_path
        self.pack_path = idx_path.with_suffix(".pack")
        self._data = idx_path.read_bytes()
        if len(self._data) < 8 + 256 * 4 or self._data[:4] != _PACK_IDX_MAGIC:
            raise ValueError(f"unsupported pack index: {idx_path}")
        (ver,) = struct.unpack_from(">I", self._data, 4)
        if ver != 2:
            raise ValueError(f"unsupported pack index version {ver}: {idx_path}")
        self.fanout = struct.unpack_from(">256I", self._data, 8)
        self.total = self.fanout[255]
        self.names_off = 8 + 256 * 4
        self.crc_off = self.names_off + self.total * 20
        self.ofs32_off = self.crc_off + self.total * 4
        self.ofs64_off = self.ofs32_off + self.total * 4

    def find_offset(self, sha_bytes: bytes) -> int | None:
        first = sha_bytes[0]
        lo = self.fanout[first - 1] if first > 0 else 0
        hi = self.fanout[first]
        data = self._data
        base = self.names_off
        while lo < hi:
            mid = (lo + hi) // 2
            p = base + mid * 20
            cur = data[p:p + 20]
            if cur == sha_bytes:
                (ofs,) = struct.unpack_from(">I", data, self.ofs32_off + mid * 4)
                if ofs & 0x80000000:
                    idx64 = ofs & 0x7FFFFFFF
                    (ofs,) = struct.unpack_from(">Q", data, self.ofs64_off + idx64 * 8)
                return ofs
            if cur < sha_bytes:
                lo = mid + 1
            else:
                hi = mid
        return None


class GitObjectStore:
    """Read-only git blob reader (loose + packfile v2), zero ``git`` calls."""

    def __init__(self, git_path: Path):
        self.git_dir = _resolve_git_dir(git_path)
        self.objects_dir = (self.git_dir / "objects") if self.git_dir else None
        self._packs: list[_PackIndex] | None = None

    def _load_packs(self) -> list[_PackIndex]:
        if self._packs is not None:
            return self._packs
        packs: list[_PackIndex] = []
        if self.objects_dir is not None:
            pdir = self.objects_dir / "pack"
            if pdir.is_dir():
                for idx in sorted(pdir.glob("*.idx")):
                    if idx.with_suffix(".pack").is_file():
                        try:
                            packs.append(_PackIndex(idx))
                        except (OSError, ValueError):
                            continue
        self._packs = packs
        return packs

    def _read_loose(self, sha_hex: str) -> tuple[int, bytes] | None:
        if self.objects_dir is None or len(sha_hex) != 40:
            return None
        p = self.objects_dir / sha_hex[:2] / sha_hex[2:]
        if not p.is_file():
            return None
        try:
            raw = zlib.decompress(p.read_bytes())
        except (OSError, zlib.error):
            return None
        hdr, sep, body = raw.partition(b"\x00")
        if not sep:
            return None
        kind = hdr.split(b" ", 1)[0]
        if kind == b"blob":
            return _OBJ_BLOB, body
        return None

    def _decompress_stream(self, fh) -> bytes:
        dobj = zlib.decompressobj()
        chunks: list[bytes] = []
        while not dobj.eof:
            buf = fh.read(65536)
            if not buf:
                break
            chunks.append(dobj.decompress(buf))
        chunks.append(dobj.flush())
        return b"".join(chunks)

    def _read_pack_at(self, pack: _PackIndex, offset: int) -> tuple[int, bytes]:
        with pack.pack_path.open("rb") as fh:
            return self._read_pack_at_fh(pack, fh, offset)

    def _read_pack_at_fh(self, pack: _PackIndex, fh, offset: int) -> tuple[int, bytes]:
        fh.seek(offset)
        b = fh.read(1)[0]
        obj_type = (b >> 4) & 7
        while b & 0x80:
            b = fh.read(1)[0]
        if obj_type == _OBJ_OFS_DELTA:
            b = fh.read(1)[0]
            neg = b & 0x7F
            while b & 0x80:
                b = fh.read(1)[0]
                neg = ((neg + 1) << 7) | (b & 0x7F)
            delta = self._decompress_stream(fh)
            base_type, base_data = self._read_pack_at_fh(pack, fh, offset - neg)
            return base_type, _apply_git_delta(base_data, delta)
        if obj_type == _OBJ_REF_DELTA:
            base_sha = fh.read(20).hex()
            delta = self._decompress_stream(fh)
            base_obj = self._read_object(base_sha)
            if base_obj is None:
                raise KeyError(f"missing delta base {base_sha}")
            base_type, base_data = base_obj
            return base_type, _apply_git_delta(base_data, delta)
        return obj_type, self._decompress_stream(fh)

    def _read_object(self, sha_hex: str) -> tuple[int, bytes] | None:
        loose = self._read_loose(sha_hex)
        if loose is not None:
            return loose
        try:
            sha_bytes = bytes.fromhex(sha_hex)
        except ValueError:
            return None
        if len(sha_bytes) != 20:
            return None
        for pack in self._load_packs():
            ofs = pack.find_offset(sha_bytes)
            if ofs is not None:
                try:
                    return self._read_pack_at(pack, ofs)
                except (OSError, ValueError, KeyError, zlib.error):
                    continue
        return None

    def read_blob(self, sha_hex: str) -> bytes | None:
        obj = self._read_object(sha_hex)
        if obj is None:
            return None
        obj_type, body = obj
        if obj_type != _OBJ_BLOB:
            return None
        return body if ledger.blob_sha(body) == sha_hex else None


# --------------------------------------------------------------------------- landtree setup & sync
def _is_ignored_name(name: str) -> bool:
    if name.startswith("."):
        return True
    if name.endswith(_IGNORED_SUFFIXES):
        return True
    if ".bak_" in name or ".bak-" in name:
        return True
    return False


def _write_if_changed(dst: Path, data: bytes) -> bool:
    """Write *data* to *dst* only if missing or content differs (preserves mtime)."""
    if dst.is_file() and not dst.is_symlink():
        try:
            if dst.read_bytes() == data:
                return False
        except OSError:
            pass
    elif dst.is_symlink():
        dst.unlink()
    dst.parent.mkdir(parents=True, exist_ok=True)
    tmp = dst.parent / f".{dst.name}.sync_tmp.{os.getpid()}"
    tmp.write_bytes(data)
    os.replace(tmp, dst)
    return True


def _ensure_symlink(link: Path, target: Path) -> None:
    if link.is_symlink():
        if link.resolve() == target.resolve():
            return
        link.unlink()
    elif link.exists():
        raise SyncError(f"expected symlink at {link}, found real file/dir")
    link.parent.mkdir(parents=True, exist_ok=True)
    link.symlink_to(target)


def ensure_links(main_root: Path, land_root: Path) -> None:
    """Ensure read-only symlinks and private build/targets layout in *land_root*."""
    land_root.mkdir(parents=True, exist_ok=True)
    (land_root / "build").mkdir(parents=True, exist_ok=True)

    for name in _TOP_SYMLINKS:
        src = main_root / name
        if src.exists() or src.is_symlink():
            _ensure_symlink(land_root / name, src)

    for name in _BUILD_SYMLINKS:
        src = main_root / "build" / name
        if src.exists() or src.is_symlink():
            _ensure_symlink(land_root / "build" / name, src)

    # tools/ is a real dir of symlinks so tools/coop/targets.json can stay
    # isolated (rename_syms.py mutates it in place).
    src_tools = main_root / "tools"
    if src_tools.is_dir():
        dst_tools = land_root / "tools"
        dst_tools.mkdir(parents=True, exist_ok=True)
        for entry in sorted(src_tools.iterdir()):
            if entry.name in _TOOLS_SKIP or entry.name.startswith("."):
                continue
            _ensure_symlink(dst_tools / entry.name, entry)

        src_coop = src_tools / "coop"
        if src_coop.is_dir():
            dst_coop = dst_tools / "coop"
            dst_coop.mkdir(parents=True, exist_ok=True)
            for entry in sorted(src_coop.iterdir()):
                if (entry.name in _COOP_SKIP_EXACT
                        or entry.name.startswith(".")
                        or entry.name.startswith(_COOP_SKIP_PREFIX)):
                    continue
                _ensure_symlink(dst_coop / entry.name, entry)
            targets_src = src_coop / "targets.json"
            if targets_src.is_file():
                _write_if_changed(dst_coop / "targets.json", targets_src.read_bytes())


def _iter_tree_files(root: Path) -> list[str]:
    rels: list[str] = []
    for top in ledger.GATED_DIRS:
        top_dir = root / top
        if not top_dir.is_dir():
            continue
        for dp, dns, fns in os.walk(top_dir):
            dns[:] = sorted(d for d in dns if not d.startswith("."))
            for fn in sorted(fns):
                if _is_ignored_name(fn):
                    continue
                rel = os.path.relpath(os.path.join(dp, fn), root).replace(os.sep, "/")
                rels.append(rel)
    for rel in ledger.GATED_FILES:
        if (root / rel).is_file():
            rels.append(rel)
    return rels


def baseline_cache_path(land_root: Path) -> Path:
    """Per-landtree baseline snapshot cache (never shared with the main tree)."""
    return land_root / "build" / "land_snapshot.json"


def tree_state_id(root: Path) -> str:
    """Order-independent content hash of all non-ignored files in *root* (gated + non-gated)."""
    hashes = {rel: ledger.blob_sha((root / rel).read_bytes()) for rel in _iter_tree_files(root)}
    return ledger.tree_id(hashes)


def configure_cmd(main_root: Path, py: str) -> list[str]:
    """Build the ``configure.py`` command for an isolated landtree.

    Passes explicit paths to the main tree's pre-downloaded tools so ninja
    never tries to re-download ``dtk``/``wibo``/``compilers``/``binutils`` when
    ``.ninja_log`` is fresh.
    """
    cmd = [py, "configure.py"]
    mapping = (
        ("--binutils", main_root / "build" / "binutils"),
        ("--compilers", main_root / "build" / "compilers"),
        ("--wrapper", main_root / "build" / "tools" / "wibo"),
        ("--dtk", main_root / "build" / "tools" / "dtk"),
        ("--objdiff", main_root / "build" / "tools" / "objdiff-cli"),
        ("--sjiswrap", main_root / "build" / "tools" / "sjiswrap.exe"),
    )
    for flag, path in mapping:
        if path.exists():
            cmd += [flag, str(path)]
    return cmd


def sync_landtree(
    main_root: Path,
    land_root: Path,
    *,
    ledger_path: Path = ledger.LEDGER,
    blobs_dir: Path = ledger.BLOBS,
    last_tree_path: Path = ledger.LAST_TREE,
) -> SyncReport:
    """Sync *land_root* to the repository's ledgered state.

    Clean files (matching any entry in the ledger) are copied from *main_root*
    only when their bytes differ from *land_root*. Unledgered (dirty) files in
    *main_root* are never copied; their ledgered bytes are kept or restored from
    ``state/blobs/`` or read-only ``.git/objects``.
    """
    ensure_links(main_root, land_root)
    report = SyncReport()

    ledger_seen = ledger.load(ledger_path)
    ledger_latest = ledger.latest_hashes(ledger_path)
    last_tree = ledger.load_last_tree(last_tree_path)
    git_store = GitObjectStore(main_root / ".git")

    desired: set[str] = set()
    for rel in _iter_tree_files(main_root):
        main_p = main_root / rel
        land_p = land_root / rel
        if not ledger.is_gated(rel):
            desired.add(rel)
            if _write_if_changed(land_p, main_p.read_bytes()):
                report.written.append(rel)
            continue

        main_bytes = main_p.read_bytes()
        main_sha = ledger.blob_sha(main_bytes)
        if (rel, main_sha) in ledger_seen:
            desired.add(rel)
            if _write_if_changed(land_p, main_bytes):
                report.written.append(rel)
            continue

        # Dirty in main_root: reconstruct ledgered state instead.
        lt_sha = last_tree.get(rel)
        want_sha = lt_sha if (lt_sha and (rel, lt_sha) in ledger_seen) else ledger_latest.get(rel)
        if want_sha is None:
            # Brand-new unledgered file in main_root -> omit from landtree.
            report.dirty_skipped_new.append(rel)
            continue

        desired.add(rel)
        report.dirty_synced.append(rel)

        if land_p.is_file() and not land_p.is_symlink():
            if ledger.blob_sha(land_p.read_bytes()) == want_sha:
                continue  # already exact ledgered state; preserve mtime

        data = ledger.load_blob(want_sha, blobs_dir=blobs_dir)
        if data is None:
            data = git_store.read_blob(want_sha)
        if data is not None:
            if _write_if_changed(land_p, data):
                report.written.append(rel)
            continue

        # Fallback: if landtree already holds a ledgered state (e.g. file was
        # previously reverted to an earlier ledger entry not in blobs/git), keep it.
        if land_p.is_file() and not land_p.is_symlink():
            if (rel, ledger.blob_sha(land_p.read_bytes())) in ledger_seen:
                continue

        raise SyncError(
            f"cannot reconstruct ledgered blob {want_sha} for dirty main-tree file {rel}"
        )

    # A gated file the last landed tree had but main_root lacks is an in-flight (unledgered)
    # deletion by a lane, not a landed one: keep/restore its ledgered bytes in landtree.
    for rel, want_sha in last_tree.items():
        if rel in desired or (main_root / rel).exists() or not ledger.is_gated(rel):
            continue
        land_p = land_root / rel
        if land_p.is_file() and not land_p.is_symlink() and ledger.blob_sha(land_p.read_bytes()) == want_sha:
            desired.add(rel)
            report.dirty_synced.append(rel)
            continue
        data = ledger.load_blob(want_sha, blobs_dir=blobs_dir) or git_store.read_blob(want_sha)
        if data is None:
            continue  # cannot reconstruct; fall through to removal as before
        land_p.parent.mkdir(parents=True, exist_ok=True)
        _write_if_changed(land_p, data)
        desired.add(rel)
        report.dirty_synced.append(rel)

    # Remove stale files in landtree that no longer exist in the desired set.
    for rel in _iter_tree_files(land_root):
        if rel not in desired:
            (land_root / rel).unlink(missing_ok=True)
            report.removed.append(rel)

    changed = set(report.written) | set(report.removed)
    report.needs_configure = (
        not (land_root / "build.ninja").is_file()
        or not (land_root / "objdiff.json").is_file()
        or any(f == "configure.py" or f.startswith("config/") for f in changed)
    )
    return report


# --------------------------------------------------------------------------- conflict check & copy-back
def file_blob_sha(path: Path) -> str | None:
    return ledger.blob_sha(path.read_bytes()) if path.is_file() else None


def snapshot_hashes(files: Iterable[str], root: Path) -> dict[str, str | None]:
    return {rel: file_blob_sha(root / rel) for rel in sorted(set(files))}


def find_main_conflicts(
    files: Iterable[str],
    main_root: Path,
    ledger_seen: set[tuple[str, str]],
    pre_hashes: dict[str, str | None] | None = None,
    mergeable: bool = True,
) -> list[str]:
    """Return sorted paths in *files* whose main-tree copy conflicts.

    Line-oriented config files (``is_mergeable``) that an in-flight lane has edited are
    not conflicts: ``copy_back`` merges the landed change into them three-way.

    A file conflicts if:
    * it is gated, exists in *main_root*, and its current content hash is not in
      *ledger_seen* (an in-flight agent owns it); or
    * *pre_hashes* is provided and *main_root*'s current hash (or absence)
      differs from the pre-group state *land_root* tested against.
    """
    conflicts: list[str] = []
    for rel in sorted(set(files)):
        cur_sha = file_blob_sha(main_root / rel)
        if mergeable and is_mergeable(rel) and cur_sha is not None and (rel, cur_sha) not in ledger_seen:
            continue  # lane-owned config edit: copy_back merges it three-way instead
        if ledger.is_gated(rel) and cur_sha is not None and (rel, cur_sha) not in ledger_seen:
            conflicts.append(rel)
            continue
        if pre_hashes is not None and rel in pre_hashes and cur_sha != pre_hashes[rel]:
            conflicts.append(rel)
    return conflicts



# --------------------------------------------------------------------------- config three-way merge
# Lanes own config/*/symbols.txt, config/*/splits.txt and configure.py while they work; a landing
# that also changes them merges three-way (base = ledgered pre-land bytes, ours = the lane's dirty
# main-tree file, theirs = landed bytes) instead of reporting CONFLICT.  The owning lane's
# orig/ copy is advanced to the landed bytes so its harvest diff stays only its own edits.
TARGETS_JSON = "tools/coop/targets.json"


def is_mergeable(rel: str) -> bool:
    return rel in ("configure.py", TARGETS_JSON) or (
        rel.startswith("config/") and rel.endswith(("/symbols.txt", "/splits.txt"))
    )


_JSON_FORMATS = (
    {"indent": 2, "ensure_ascii": False, "nl": "\n"},
    {"indent": None, "ensure_ascii": True, "nl": ""},
    {"indent": None, "ensure_ascii": False, "nl": ""},
    {"indent": 2, "ensure_ascii": True, "nl": "\n"},
)


def _json_dump(data, fmt: dict) -> bytes:
    return (json.dumps(data, indent=fmt["indent"], ensure_ascii=fmt["ensure_ascii"]) + fmt["nl"]).encode()


def _json_format(raw: bytes, data) -> dict | None:
    for fmt in _JSON_FORMATS:
        if _json_dump(data, fmt) == raw:
            return fmt
    return None


def merge_targets_json(ours: bytes, base: bytes, theirs: bytes) -> bytes | None:
    """Three-way merge of targets.json keyed by target ``id``; None on any conflict.

    A whole-file text diff3 cannot merge it: rename_syms rewrites the file indented while the
    ledgered copy is compact.  Each target (and each other top-level key) changed between
    *base* and *theirs* is applied to *ours* only if *ours* still holds the base value; the
    result keeps *ours*' byte format.
    """
    if ours == base:
        return theirs
    try:
        o, b, t = (json.loads(x) for x in (ours, base, theirs))
    except ValueError:
        return None
    fmt = _json_format(ours, o)
    if fmt is None:
        return None
    for k in set(b) | set(t):
        if k == "targets" or b.get(k) == t.get(k) or o.get(k) == t.get(k):
            continue
        if o.get(k) != b.get(k):
            return None
        if k in t:
            o[k] = t[k]
        else:
            o.pop(k, None)
    bt = {x["id"]: x for x in b.get("targets", [])}
    tt = {x["id"]: x for x in t.get("targets", [])}
    ot = {x["id"]: i for i, x in enumerate(o.get("targets", []))}
    out = list(o.get("targets", []))
    drop: set[int] = set()
    for tid in set(bt) | set(tt):
        if bt.get(tid) == tt.get(tid):
            continue
        cur = out[ot[tid]] if tid in ot else None
        if cur == tt.get(tid):
            continue  # same change on both sides
        if cur != bt.get(tid):
            return None
        if tid in tt:
            if tid in ot:
                out[ot[tid]] = tt[tid]
            else:
                out.append(tt[tid])
        else:
            drop.add(ot[tid])
    o["targets"] = [x for i, x in enumerate(out) if i not in drop]
    return _json_dump(o, fmt)


def _blob_bytes(sha: str | None, main_root: Path, blobs_dir: Path | None = None) -> bytes | None:
    if sha is None:
        return None
    data = ledger.load_blob(sha) if blobs_dir is None else ledger.load_blob(sha, blobs_dir=blobs_dir)
    if data is None:
        data = GitObjectStore(main_root / ".git").read_blob(sha)
    return data


def merge3(ours: bytes, base: bytes, theirs: bytes) -> bytes | None:
    """``diff3 -m`` merge; None on any conflict."""
    with tempfile.TemporaryDirectory(prefix="xb_merge3_") as td:
        t = Path(td)
        (t / "ours").write_bytes(ours)
        (t / "base").write_bytes(base)
        (t / "theirs").write_bytes(theirs)
        r = subprocess.run(["diff3", "-m", str(t / "ours"), str(t / "base"), str(t / "theirs")],
                           capture_output=True)
    return r.stdout if r.returncode == 0 else None


def _lane_origs(rel: str, waves_dir: Path | None = None) -> list[Path]:
    from tools.coop.land import wave
    base = wave.WAVES if waves_dir is None else waves_dir
    out: list[Path] = []
    for w in wave.in_flight_waves(base):
        for fp in sorted((base / w).glob("*.files")):
            claims = {l.strip() for l in fp.read_text(encoding="utf-8", errors="replace").splitlines()}
            o = base / w / fp.stem / "orig" / rel
            if rel in claims and o.is_file():
                out.append(o)
    return out

@contextlib.contextmanager
def _maybe_symbols_lock(main_root: Path, need_lock: bool):
    if not need_lock:
        yield
        return
    lock_path = main_root / "build" / ".symbols_edit.lock"
    lock_path.parent.mkdir(parents=True, exist_ok=True)
    with open(lock_path, "a+") as fh:
        fcntl.flock(fh, fcntl.LOCK_EX)
        try:
            yield
        finally:
            fcntl.flock(fh, fcntl.LOCK_UN)


def copy_back(
    files: Iterable[str],
    pre_hashes: dict[str, str | None],
    land_root: Path,
    main_root: Path,
    ledger_seen: set[tuple[str, str]],
    symf: Iterable[str] = (),
    blobs_dir: Path | None = None,
) -> list[str]:
    """Atomically copy passing *files* from *land_root* into *main_root*.

    Checks every file against *pre_hashes* and *ledger_seen* before writing
    anything. Returns the sorted list of conflicting paths (non-empty => zero
    files written to *main_root*).
    """
    file_list = sorted(set(files))
    symf_set = set(symf)
    need_sym_lock = any(
        rel in symf_set and file_blob_sha(land_root / rel) != pre_hashes.get(rel)
        for rel in file_list
    )
    with _maybe_symbols_lock(main_root, need_sym_lock):
        conflicts = find_main_conflicts(file_list, main_root, ledger_seen, pre_hashes=pre_hashes)
        # three-way merges for lane-owned config files (all computed before anything is written)
        merged: dict[str, bytes] = {}
        for rel in file_list:
            src, dst = land_root / rel, main_root / rel
            cur = file_blob_sha(dst)
            if not (is_mergeable(rel) and src.is_file() and cur is not None and (rel, cur) not in ledger_seen):
                continue
            if cur == pre_hashes.get(rel):
                continue  # main matches the tested pre-state: a plain copy is safe
            theirs = src.read_bytes()
            if ledger.blob_sha(theirs) == pre_hashes.get(rel):
                continue  # landing does not change it; the lane's edit stays as is
            base = _blob_bytes(pre_hashes.get(rel), main_root, blobs_dir)
            merge = merge_targets_json if rel == TARGETS_JSON else merge3
            m = merge(dst.read_bytes(), base, theirs) if base is not None else None
            if m is None:
                conflicts.append(rel)
            else:
                merged[rel] = m
        if conflicts:
            return sorted(set(conflicts))

        real_repo = main_root.resolve() == ledger.ROOT.resolve()
        for rel, data in merged.items():
            for o in (_lane_origs(rel) if real_repo else []):
                o.write_bytes((land_root / rel).read_bytes())
            dst = main_root / rel
            tmp = dst.parent / f".{dst.name}.land_tmp.{os.getpid()}"
            tmp.write_bytes(data)
            os.replace(tmp, dst)

        for rel in file_list:
            if rel in merged:
                continue
            src = land_root / rel
            dst = main_root / rel
            if src.is_file():
                data = src.read_bytes()
                if ledger.blob_sha(data) == pre_hashes.get(rel):
                    continue  # unchanged in landtree; preserve main_root mtime
                dst.parent.mkdir(parents=True, exist_ok=True)
                tmp = dst.parent / f".{dst.name}.land_tmp.{os.getpid()}"
                tmp.write_bytes(data)
                os.replace(tmp, dst)
            elif pre_hashes.get(rel) is not None and dst.is_file():
                dst.unlink()
    return []
