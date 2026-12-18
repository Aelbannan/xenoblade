#!/usr/bin/env python3
"""Run the enum-scan LibTooling extractor over compile_commands.json.

Writes one NDJSON file per TU under /tmp/xb/enum_scan/raw/ plus manifest.json.
Cache keys include the extractor binary hash, clang args hash, and TU mtime/size.
"""
from __future__ import annotations

import argparse
import concurrent.futures
import hashlib
import json
import pathlib
import shlex
import subprocess
import sys
import time

HERE = pathlib.Path(__file__).resolve().parent
ROOT = pathlib.Path(__file__).resolve().parents[3]
OUT_DEFAULT = pathlib.Path("/tmp/xb/enum_scan")
SCOPE_PREFIXES = {
    "kyoshin": ["src/kyoshin/", "include/kyoshin/"],
    "kyoshin_monolib": ["src/kyoshin/", "include/kyoshin/", "libs/monolib/"],
    "monolib": ["libs/monolib/"],
    "all": ["src/", "libs/", "include/"],
}


def load_entries(root: pathlib.Path) -> list[dict]:
    return json.loads((root / "compile_commands.json").read_text())


def is_cpp(entry: dict, include_c: bool = False) -> bool:
    args = entry.get("arguments") or []
    f = entry["file"]
    if "--language=c++" in args or f.endswith((".cpp", ".cc", ".cxx", ".cp")):
        return True
    if include_c and ("--language=c" in args or f.endswith(".c")):
        return True
    return False


def match_suffix(file: str, p: str) -> bool:
    p = p.lstrip("/")
    return file == p or file.endswith("/" + p)


def select_entries(entries: list[dict], scope: str, files: list[str] | None,
                   include_c: bool = False) -> list[dict]:
    out = []
    for e in entries:
        if not is_cpp(e, include_c=include_c):
            continue
        f = e["file"]
        if files:
            if not any(match_suffix(f, p) for p in files):
                continue
        elif scope == "kyoshin":
            if "/src/kyoshin/" not in f:
                continue
        elif scope == "kyoshin_monolib":
            if "/src/kyoshin/" not in f and "/libs/monolib/" not in f:
                continue
        elif scope == "monolib":
            if "/libs/monolib/" not in f:
                continue
        elif scope == "all":
            if "/src/" not in f and "/libs/" not in f:
                continue
        out.append(e)
    return out


def clang_args(entry: dict) -> list[str]:
    raw = list(entry.get("arguments") or [])
    if not raw:
        raw = shlex.split(entry.get("command", ""))
    args = raw[1:] if raw else []
    file = entry["file"]
    out: list[str] = []
    skip = False
    for a in args:
        if skip:
            skip = False
            continue
        if a == "-o":
            skip = True
            continue
        if a in ("-c", file):
            continue
        if a == "--std=c++98":
            a = "--std=c++11"
        out.append(a)
    out.extend(["-I.", "-fno-access-control", "-fms-compatibility", "-fsyntax-only", "-w"])
    return out


def slug_for(file: str) -> str:
    try:
        rel = pathlib.Path(file).resolve().relative_to(ROOT.resolve())
        return str(rel).replace("/", "__")
    except Exception:
        return hashlib.sha1(file.encode()).hexdigest()[:16]


def args_hash(entry: dict, prefixes: list[str]) -> str:
    payload = json.dumps([prefixes, clang_args(entry)], separators=(",", ":"))
    return hashlib.sha256(payload.encode()).hexdigest()[:16]


def headers_hash(entry: dict) -> str:
    """Fingerprint the resolved include closure's mtimes/sizes."""
    try:
        from . import verify_blast  # type: ignore
    except Exception:
        try:
            import verify_blast  # type: ignore
        except Exception:
            return "no-verify-blast"
    try:
        dirs = verify_blast.include_dirs(entry)
        closure = verify_blast._closure(str(pathlib.Path(entry["file"]).resolve()), dirs)
    except Exception:
        return "closure-error"
    h = hashlib.sha256()
    for path in sorted(closure):
        try:
            st = pathlib.Path(path).stat()
            h.update(path.encode())
            h.update(b"\0")
            h.update(str(st.st_mtime_ns).encode())
            h.update(b":")
            h.update(str(st.st_size).encode())
            h.update(b"\n")
        except OSError:
            pass
    return h.hexdigest()[:16]


def run_one(entry: dict, raw_dir: pathlib.Path, extractor: pathlib.Path,
            extractor_sha: str, prefixes: list[str], force: bool) -> dict:
    file = entry["file"]
    slug = slug_for(file)
    dst = raw_dir / (slug + ".jsonl")
    meta_path = raw_dir / (slug + ".jsonl.meta")
    try:
        st = pathlib.Path(file).stat()
        mtime_ns, size = st.st_mtime_ns, st.st_size
    except OSError:
        mtime_ns, size = 0, 0
    key = {
        "extractor_sha": extractor_sha,
        "args_hash": args_hash(entry, prefixes),
        "headers_hash": headers_hash(entry),
        "mtime_ns": mtime_ns,
        "size": size,
    }
    if not force and dst.exists() and meta_path.exists():
        try:
            old = json.loads(meta_path.read_text())
            if all(old.get(k) == v for k, v in key.items()):
                old.update({"tu": file, "slug": slug, "cached": True})
                return old
        except Exception:
            pass

    t0 = time.time()
    cmd = [
        str(extractor),
        entry["directory"],
        file,
        *sum((["--project-prefix", p] for p in prefixes), []),
        "--",
        *clang_args(entry),
    ]
    try:
        proc = subprocess.run(cmd, capture_output=True, text=True, timeout=180)
        rc = proc.returncode
        stdout = proc.stdout
        stderr = proc.stderr
    except subprocess.TimeoutExpired as e:
        rc = -9
        stdout = e.stdout.decode() if isinstance(e.stdout, bytes) else (e.stdout or "")
        stderr = "timeout"

    lines = stdout.splitlines()
    good = []
    bad = 0
    for ln in lines:
        try:
            json.loads(ln)
            good.append(ln)
        except Exception:
            bad += 1
    tmp = dst.with_name(dst.name + ".tmp")
    tmp.write_text("\n".join(good) + ("\n" if good else ""))
    tmp.replace(dst)
    err_lines = [x for x in stderr.splitlines() if x.strip()]
    rec = {
        "tu": file,
        "slug": slug,
        "cached": False,
        "rc": rc,
        "lines": len(good),
        "bad_lines": bad,
        "stderr_lines": len(err_lines),
        "stderr_head": err_lines[:5],
        "sec": round(time.time() - t0, 3),
        **key,
    }
    cacheable = rc in (0, 1) and bad == 0 and len(good) > 0
    if cacheable:
        meta_tmp = meta_path.with_name(meta_path.name + ".tmp")
        meta_tmp.write_text(json.dumps(rec, indent=2) + "\n")
        meta_tmp.replace(meta_path)
    else:
        try:
            meta_path.unlink()
        except FileNotFoundError:
            pass
    return rec


def main() -> int:
    ap = argparse.ArgumentParser()
    ap.add_argument("--scope", choices=["kyoshin", "kyoshin_monolib", "monolib", "all"],
                    default="kyoshin")
    ap.add_argument("--files", nargs="*", help="relative path suffixes to scan")
    ap.add_argument("--out", default=str(OUT_DEFAULT))
    ap.add_argument("--jobs", type=int, default=6)
    ap.add_argument("--limit", type=int)
    ap.add_argument("--force", action="store_true")
    ap.add_argument("--no-build", action="store_true")
    ap.add_argument("--prune", action="store_true",
                    help="delete raw files outside the selected scope")
    ap.add_argument("--include-c", action="store_true",
                    help="also scan .c TUs (default: C++ TUs only)")
    args = ap.parse_args()

    sys.path.insert(0, str(HERE))
    import build_extractor  # noqa: E402

    out = pathlib.Path(args.out)
    raw_dir = out / "raw"
    raw_dir.mkdir(parents=True, exist_ok=True)
    if args.no_build:
        extractor = build_extractor.OUT_DIR / "enum_extractor"
        if not extractor.exists():
            raise SystemExit(f"missing {extractor}; run without --no-build")
    else:
        extractor = build_extractor.build(force=False)
    extractor_sha = hashlib.sha256(extractor.read_bytes()).hexdigest()[:16]

    # --files may target any library; use full repo prefixes so facts from
    # included monolib/nw4r headers are not dropped by the default kyoshin scope.
    prefixes = SCOPE_PREFIXES["all"] if args.files else SCOPE_PREFIXES[args.scope]
    entries = select_entries(load_entries(ROOT), args.scope, args.files,
                             include_c=args.include_c)
    if args.limit:
        entries = entries[: args.limit]
    selected_slugs = {slug_for(e["file"]) for e in entries}
    manifest = []
    t0 = time.time()
    with concurrent.futures.ThreadPoolExecutor(max_workers=max(1, args.jobs)) as ex:
        futs = {
            ex.submit(run_one, e, raw_dir, extractor, extractor_sha, prefixes, args.force): e
            for e in entries
        }
        for fut in concurrent.futures.as_completed(futs):
            r = fut.result()
            manifest.append(r)
            if not r.get("cached"):
                fatal = r.get("rc", 0) != 0 and not (r.get("rc") == 1 and r.get("lines", 0) > 0 and r.get("bad_lines", 0) == 0)
                fatal = fatal or r.get("bad_lines", 0) > 0 or r.get("lines", 0) == 0
                status = "FAIL" if fatal else ("warn" if r.get("rc", 0) != 0 else "ok")
                print(f"[{status}] {r['tu']} rc={r['rc']} lines={r['lines']} "
                      f"bad={r.get('bad_lines',0)} err={r.get('stderr_lines',0)} "
                      f"({r.get('sec',0)}s)", flush=True)

    if args.prune and not args.files and not args.limit:
        for p in list(raw_dir.iterdir()):
            name = p.name
            if name.endswith(".jsonl") or name.endswith(".jsonl.meta"):
                slug = name.replace(".jsonl.meta", "").replace(".jsonl", "")
                if slug not in selected_slugs:
                    p.unlink()

    manifest.sort(key=lambda x: x["tu"])
    (out / "manifest.json").write_text(json.dumps(manifest, indent=2) + "\n")
    fatal = [
        m for m in manifest
        if (m.get("rc", 0) not in (0, 1))
        or (m.get("rc") == 1 and (m.get("lines", 0) == 0 or m.get("bad_lines", 0) > 0))
        or m.get("bad_lines", 0) > 0
        or m.get("lines", 0) == 0
    ]
    warned = [m for m in manifest if m.get("rc") == 1 and m not in fatal]
    print(f"scanned {len(manifest)} TUs in {time.time()-t0:.1f}s; "
          f"parse_diag={len(warned)}; fatal={len(fatal)}; "
          f"total lines={sum(m.get('lines',0) for m in manifest)}")
    return 1 if fatal else 0


if __name__ == "__main__":
    raise SystemExit(main())
