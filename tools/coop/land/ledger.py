"""Content-hash ledger of gated files whose state passed the land gate.

The ledger is a set of ``(path, git-blob-sha1)`` pairs (JSON lines with the
task and time).  ``verify_staged`` is used by the pre-commit hook: every
staged gated file must carry a content hash that the gate has seen pass.
Blob hashes match ``git hash-object`` so the hook can compare staged blobs
without re-reading the working tree.
"""
from __future__ import annotations

import hashlib
import json
import os
import time
import zlib
from pathlib import Path

ROOT = Path(__file__).resolve().parents[3]
STATE = ROOT / "tools" / "coop" / "land" / "state"
LEDGER = STATE / "ledger.jsonl"
BLOBS = STATE / "blobs"
LAST_TREE = STATE / "last_tree.json"

GATED_DIRS = ("src", "include", "libs", "config")
GATED_FILES = ("configure.py",)
GATED_EXT = (".c", ".cc", ".cpp", ".cp", ".h", ".hpp", ".inl", ".inc", ".txt", ".yml", ".yaml", ".py", ".s", ".S")
_NON_HEADER_NAMES = frozenset({"README", "LICENSE", "NOTICE", "COPYING", "AUTHORS", "CHANGELOG"})
_NON_HEADER_PREFIXES = ("MODULE_LICENSE_",)


def _is_extensionless_header(rel: str) -> bool:
    """True for extensionless C/C++ headers under ``include/`` or ``libs/**/include/`` (e.g. ``stl/new``)."""
    parts = rel.split("/")
    if len(parts) < 2:
        return False
    name = parts[-1]
    if not name or "." in name or name in _NON_HEADER_NAMES or name.startswith(_NON_HEADER_PREFIXES):
        return False
    if parts[0] == "include":
        return True
    if parts[0] == "libs" and "include" in parts[1:-1]:
        return True
    return False


def is_gated(rel: str) -> bool:
    rel = rel.replace(os.sep, "/")
    if rel.endswith(".ctx.c"):
        return False
    if rel in GATED_FILES:
        return True
    if rel.split("/", 1)[0] not in GATED_DIRS:
        return False
    return rel.endswith(GATED_EXT) or _is_extensionless_header(rel)


def blob_sha(data: bytes) -> str:
    return hashlib.sha1(b"blob %d\0" % len(data) + data).hexdigest()


def tree_hashes(root: Path = ROOT) -> dict[str, str]:
    """{repo-relative gated path: blob sha} for the current working tree."""
    out: dict[str, str] = {}
    for top in GATED_DIRS:
        top_dir = root / top
        if not top_dir.is_dir():
            continue
        for dp, dns, fns in os.walk(top_dir):
            dns[:] = [d for d in dns if not d.startswith(".")]
            for fn in fns:
                if fn.startswith("."):
                    continue
                rel = os.path.relpath(os.path.join(dp, fn), root).replace(os.sep, "/")
                if is_gated(rel):
                    out[rel] = blob_sha((root / rel).read_bytes())
    for rel in GATED_FILES:
        if (root / rel).is_file():
            out[rel] = blob_sha((root / rel).read_bytes())
    return out


def tree_id(hashes: dict[str, str]) -> str:
    h = hashlib.sha1()
    for k in sorted(hashes):
        h.update(f"{k}\0{hashes[k]}\n".encode())
    return h.hexdigest()


def load(ledger: Path = LEDGER) -> set[tuple[str, str]]:
    seen: set[tuple[str, str]] = set()
    if ledger.is_file():
        for line in ledger.read_text().splitlines():
            if line.strip():
                rec = json.loads(line)
                seen.add((rec["path"], rec["sha"]))
    return seen


def latest_hashes(ledger: Path = LEDGER) -> dict[str, str]:
    """{path: most recently recorded sha} from the ledger."""
    latest: dict[str, str] = {}
    if ledger.is_file():
        for line in ledger.read_text().splitlines():
            if line.strip():
                rec = json.loads(line)
                latest[rec["path"]] = rec["sha"]
    return latest


def save_blob(sha: str, data: bytes, blobs_dir: Path = BLOBS) -> None:
    """Cache raw file bytes under *blobs_dir* keyed by git blob SHA-1."""
    if len(sha) < 4:
        return
    dst = blobs_dir / sha[:2] / sha[2:]
    if dst.is_file():
        return
    dst.parent.mkdir(parents=True, exist_ok=True)
    tmp = dst.parent / f".{dst.name}.tmp.{os.getpid()}"
    tmp.write_bytes(zlib.compress(data, level=1))
    os.replace(tmp, dst)


def load_blob(sha: str, blobs_dir: Path = BLOBS) -> bytes | None:
    """Return cached bytes for *sha* (verified against blob_sha), or None."""
    if len(sha) < 4:
        return None
    p = blobs_dir / sha[:2] / sha[2:]
    if not p.is_file():
        return None
    try:
        data = zlib.decompress(p.read_bytes())
    except (OSError, zlib.error):
        return None
    return data if blob_sha(data) == sha else None


def save_last_tree(hashes: dict[str, str], path: Path = LAST_TREE) -> None:
    """Record the latest full passing gated-tree {path: sha} map."""
    path.parent.mkdir(parents=True, exist_ok=True)
    tmp = path.with_suffix(".tmp")
    tmp.write_text(json.dumps(hashes, sort_keys=True))
    os.replace(tmp, path)


def load_last_tree(path: Path = LAST_TREE) -> dict[str, str]:
    try:
        data = json.loads(path.read_text())
        return data if isinstance(data, dict) else {}
    except (OSError, json.JSONDecodeError):
        return {}


def record(hashes: dict[str, str], task: str, kind: str = "gate", reason: str = "",
           ledger: Path = LEDGER, root: Path | None = None,
           blobs_dir: Path | None = None) -> int:
    """Append every (path, sha) not yet in the ledger; returns the count added.

    When *root* is supplied, newly recorded file bytes are also cached in
    *blobs_dir* (default ``STATE/blobs``) so isolated landtree sync can always
    reconstruct uncommitted ledgered states even if an in-flight agent later
    modifies the main tree.
    """
    ledger.parent.mkdir(parents=True, exist_ok=True)
    seen = load(ledger)
    now = time.strftime("%Y-%m-%dT%H:%M:%S")
    new = [(p, s) for p, s in sorted(hashes.items()) if (p, s) not in seen]
    with open(ledger, "a") as fh:
        for p, s in new:
            fh.write(json.dumps({"path": p, "sha": s, "task": task, "kind": kind,
                                 "reason": reason, "time": now}) + "\n")
    if root is not None and new:
        bdir = blobs_dir if blobs_dir is not None else BLOBS
        for p, s in new:
            fp = root / p
            if fp.is_file():
                data = fp.read_bytes()
                if blob_sha(data) == s:
                    save_blob(s, data, blobs_dir=bdir)
    return len(new)


def verify(pairs: list[tuple[str, str | None]], ledger: Path = LEDGER) -> list[str]:
    """Paths whose (path, sha) never passed the gate.  sha None = deletion (allowed)."""
    seen = load(ledger)
    return [p for p, s in pairs if is_gated(p) and s is not None and (p, s) not in seen]


def unledgered(hashes: dict[str, str] | None = None, ledger: Path = LEDGER) -> list[str]:
    """Gated tree files whose current content never passed the gate."""
    hashes = tree_hashes() if hashes is None else hashes
    return verify(sorted(hashes.items()), ledger=ledger)
