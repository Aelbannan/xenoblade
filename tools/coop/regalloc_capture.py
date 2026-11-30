#!/usr/bin/env python3
"""Safe Docker-isolated MWCC Wii/1.1 register-allocator capture wrapper.

Given a Xenoblade (unit, symbol), parses the unit's exact source path and
compiler flags from build.ninja, runs Wii/1.1 mwcceppc.exe inside a locked-down
Linux Docker container under qemu-i386 + Linux i386 wibo + gdb-multiarch, and
writes the captured mwcc-coloring-snapshot-v1 JSON to
/tmp/xb/regalloc/<symbol>.json.

SAFETY: Never runs lldb, gdb, or any debugger on the macOS host, and never
touches build/ outputs in the xenoblade working tree (mounted read-only).
"""

from __future__ import annotations

import argparse
import dataclasses
import hashlib
import json
import os
import shlex
import shutil
import subprocess
import sys
import tempfile
import uuid
from pathlib import Path


REPO_ROOT = Path(__file__).resolve().parents[2]
DEFAULT_SISTER_REPO = Path.home() / "projects" / "mwcc-wii-1.1"
DEFAULT_DETOUR_REPO = Path.home() / "projects" / "mwcc-tools"
DEFAULT_OUTPUT_ROOT = Path("/tmp/xb/regalloc")
DEFAULT_IMAGE = "mwcc-wii-capture:latest"
DEFAULT_PLATFORM = "linux/arm64"
WII_1_1_SHA256 = "14f99570099c6ddee35759d7f9f668ee014c460758f89e0cdf2a51f8f4d8fbe5"
DETOUR_COMPILERS = {
    "Wii/1.1": "Wii_1_1",
    "Wii/1.0a": "Wii_1_0a",
    "GC/3.0a5.2": "GC_3_0a5_2",
}
MWCC_RULES = frozenset({"mwcc", "mwcc_sjis", "mwcc_extab", "mwcc_sjis_extab"})


@dataclasses.dataclass(frozen=True)
class CompileUnit:
    unit: str
    object_target: str
    rule: str
    source: str
    mw_version: str
    cflags: list[str]


def resolve_object_target(unit: str) -> str:
    """Map a Xenoblade unit name to its build.ninja object target."""
    normalized = unit.strip().replace("\\", "/")
    if normalized.startswith("build/") and normalized.endswith(".o"):
        return normalized
    if normalized.endswith(".o"):
        normalized = normalized[:-2]
    if normalized.startswith("main/"):
        normalized = normalized[len("main/") :]
    return f"build/us/src/{normalized}.o"


def _join_ninja_lines(ninja_text: str) -> list[str]:
    """Join ninja `$` line continuations (dropping leading indent on next line)."""
    joined: list[str] = []
    buffer: list[str] = []
    for raw_line in ninja_text.splitlines():
        if buffer:
            raw_line = raw_line.lstrip(" ")
        if raw_line.endswith("$") and not raw_line.endswith("$$"):
            buffer.append(raw_line[:-1])
        else:
            buffer.append(raw_line)
            joined.append("".join(buffer))
            buffer.clear()
    if buffer:
        joined.append("".join(buffer))
    return joined


def parse_ninja_compile_unit(
    ninja_text: str,
    unit: str,
    *,
    supported_versions: frozenset[str] = frozenset({"Wii/1.1"}),
) -> CompileUnit:
    """Extract source path, rule, mw_version, and cflags for one unit."""
    target = resolve_object_target(unit)
    default_mw_version = ""
    lines = _join_ninja_lines(ninja_text)

    prefix = f"build {target}:"
    for index, line in enumerate(lines):
        if line.startswith("mw_version ="):
            default_mw_version = line.split("=", 1)[1].strip()
            continue
        if not line.startswith(prefix):
            continue

        rest = line[len(prefix) :].strip()
        # Drop implicit dependencies (`| ...`) and order-only deps (`|| ...`).
        before_pipe = rest.split("|", 1)[0].strip()
        tokens = before_pipe.split()
        if len(tokens) < 2:
            raise ValueError(f"malformed ninja build line for {target}: {line!r}")
        rule, source = tokens[0], tokens[1]
        if rule not in MWCC_RULES:
            raise ValueError(
                f"unit {unit!r} uses non-MWCC ninja rule {rule!r} (expected one of {sorted(MWCC_RULES)})"
            )

        mw_version = default_mw_version
        cflags_raw = ""
        for subline in lines[index + 1 :]:
            if not subline or not subline[0].isspace():
                break
            stripped = subline.strip()
            if stripped.startswith("mw_version ="):
                mw_version = stripped.split("=", 1)[1].strip()
            elif stripped.startswith("cflags ="):
                cflags_raw = stripped.split("=", 1)[1].strip()

        if mw_version not in supported_versions:
            allowed = ", ".join(repr(v) for v in sorted(supported_versions))
            raise ValueError(
                f"unit {unit!r} uses compiler {mw_version!r}; live capture supports only {allowed}"
            )
        if not cflags_raw:
            raise ValueError(f"unit {unit!r} has empty cflags in build.ninja")

        return CompileUnit(
            unit=unit,
            object_target=target,
            rule=rule,
            source=source,
            mw_version=mw_version,
            cflags=shlex.split(cflags_raw),
        )

    raise KeyError(f"unit {unit!r} ({target}) not found in build.ninja")


def build_compiler_args(
    compile_unit: CompileUnit, output_object: str = "/output/out.o"
) -> list[str]:
    """Build mwcceppc.exe argv for compiling inside the container."""
    return [*compile_unit.cflags, "-c", compile_unit.source, "-o", output_object]


def sanitize_symbol_filename(symbol: str) -> str:
    safe = symbol.replace("/", "_").replace("\\", "_").strip()
    if not safe or safe in (".", ".."):
        raise ValueError(f"invalid symbol name: {symbol!r}")
    return safe


def default_output_path(
    symbol: str, output_root: Path = DEFAULT_OUTPUT_ROOT
) -> Path:
    return output_root / f"{sanitize_symbol_filename(symbol)}.json"


def _bind_mount(source: Path, destination: str, read_only: bool) -> str:
    opts = ["type=bind", f"src={source.resolve()}", f"dst={destination}"]
    if read_only:
        opts.append("readonly")
    return ",".join(opts)


def build_docker_command(
    *,
    compile_unit: CompileUnit,
    symbol: str | None,
    repo_root: Path,
    sister_repo: Path,
    compiler_path: Path,
    work_output_dir: Path,
    image: str = DEFAULT_IMAGE,
    platform: str = DEFAULT_PLATFORM,
    classes: str = "gpr,fpr,vr",
    cpus: str = "1",
    memory: str = "512m",
    pids_limit: int = 64,
) -> list[str]:
    """Construct the locked-down Docker command for live Wii/1.1 capture."""
    tools_dir = sister_repo / "tools"
    compiler_args = build_compiler_args(compile_unit)
    return [
        "docker",
        "run",
        "--rm",
        "--pull",
        "never",
        "--platform",
        platform,
        "--network",
        "none",
        "--read-only",
        "--cap-drop",
        "ALL",
        "--security-opt",
        "no-new-privileges",
        "--pids-limit",
        str(pids_limit),
        "--memory",
        memory,
        "--cpus",
        cpus,
        "--tmpfs",
        "/tmp:rw,noexec,nosuid,nodev,size=64m",
        "--env",
        "HOME=/tmp",
        "--workdir",
        "/work",
        "--mount",
        _bind_mount(compiler_path, "/candidate/mwcceppc.exe", True),
        "--mount",
        _bind_mount(tools_dir, "/tools", True),
        "--mount",
        _bind_mount(repo_root, "/work", True),
        "--mount",
        _bind_mount(work_output_dir, "/output", False),
        image,
        "python3",
        "/tools/gdb/run_wii_capture_container.py",
        "--out",
        "/output/snapshots",
        "--symbol",
        symbol or "-",
        "--classes",
        classes,
        "--",
        *compiler_args,
    ]


def verify_compiler_sha256(compiler_path: Path) -> str:
    if not compiler_path.is_file():
        raise FileNotFoundError(f"Wii/1.1 compiler not found: {compiler_path}")
    digest = hashlib.sha256()
    with compiler_path.open("rb") as stream:
        while chunk := stream.read(1024 * 1024):
            digest.update(chunk)
    actual = digest.hexdigest()
    if actual != WII_1_1_SHA256:
        raise ValueError(
            f"{compiler_path}: SHA-256 mismatch (expected {WII_1_1_SHA256}, got {actual})"
        )
    return actual


def select_snapshot_from_manifest(
    snapshot_dir: Path, symbol: str, reg_class: str = "gpr"
) -> Path:
    """Pick the final-attempt after-snapshot matching (symbol, reg_class)."""
    manifest = json.loads(
        (snapshot_dir / "manifest.json").read_text(encoding="utf-8")
    )
    exact: list[tuple[dict, dict]] = []
    fallback: list[tuple[dict, dict]] = []
    for fn in manifest.get("functions", []):
        if not fn.get("captured"):
            continue
        ident = fn.get("function_identity") or {}
        snaps = [
            s
            for s in fn.get("snapshots", [])
            if s.get("register_class") == reg_class and s.get("after")
        ]
        if not snaps:
            continue
        final_snap = snaps[-1]
        if symbol in (ident.get("mangled_name"), ident.get("name")):
            exact.append((fn, final_snap))
        elif symbol == ident.get("base_name") or (
            ident.get("base_name") and symbol.startswith(ident["base_name"] + "__")
        ):
            fallback.append((fn, final_snap))

    chosen = exact or fallback
    if not chosen:
        seen = [
            (f["function_identity"].get("name"), [s["register_class"] for s in f["snapshots"]])
            for f in manifest.get("functions", [])
        ]
        raise LookupError(
            f"no captured {reg_class} snapshot found for {symbol!r}; seen: {seen}"
        )
    if len(chosen) > 1:
        names = [f["function_identity"].get("name") for f, _ in chosen]
        raise LookupError(f"symbol {symbol!r} matched multiple functions: {names}")
    return snapshot_dir / chosen[0][1]["after"]


def verify_detour_parity_cached(
    *,
    detour_exe: Path,
    stock_exe: Path,
    image: str,
    platform: str,
    cache_root: Path = DEFAULT_OUTPUT_ROOT / ".parity_cache",
    timeout: int = 60,
) -> None:
    """Verify once per detoured-exe SHA-256 that it produces bit-identical .o vs stock."""
    det_sha = hashlib.sha256(detour_exe.read_bytes()).hexdigest()
    stk_sha = hashlib.sha256(stock_exe.read_bytes()).hexdigest()
    stamp = cache_root / f"{det_sha}_{stk_sha}.ok"
    if stamp.is_file():
        return

    canary = (
        "inline int f(int a, int b) { return a * b + 1; }\n"
        "int g(int x, int y) { int buf[4]; buf[0] = f(x, y); return buf[0] + x; }\n"
    )
    with tempfile.TemporaryDirectory(prefix="mwcc_parity_") as td:
        td_path = Path(td)
        (td_path / "canary.cpp").write_text(canary, encoding="utf-8")

        def _compile(exe: Path, out_name: str, with_trace: bool) -> bytes:
            cname = f"mwcc-parity-{uuid.uuid4().hex[:10]}"
            cmd = [
                "docker", "run", "--rm", "--pull", "never",
                "--name", cname,
                "--platform", platform,
                "--network", "none",
                "--read-only",
                "--cap-drop", "ALL",
                "--security-opt", "no-new-privileges",
                "--pids-limit", "64",
                "--memory", "512m",
                "--cpus", "1",
                "--mount", _bind_mount(exe, "/comp/mwcceppc.exe", read_only=True),
                "--mount", _bind_mount(td_path, "/work", read_only=False),
            ]
            if with_trace:
                cmd += ["-e", "MWCC_ORACLE_TRACE_FILE=/work/canary.trace"]
            cmd += [
                image,
                "qemu-i386", "/usr/local/bin/wibo", "/comp/mwcceppc.exe",
                "-O4,p", "-proc", "gekko", "-c", "/work/canary.cpp", "-o", f"/work/{out_name}",
            ]
            try:
                res = subprocess.run(cmd, capture_output=True, text=True, timeout=timeout)
            except subprocess.TimeoutExpired:
                subprocess.run(["docker", "kill", cname], capture_output=True, text=True)
                raise
            if res.returncode != 0:
                raise RuntimeError(f"Parity canary compile failed ({exe}): {res.stderr}")
            return (td_path / out_name).read_bytes()

        det_o = _compile(detour_exe, "det.o", True)
        stk_o = _compile(stock_exe, "stk.o", False)
        if hashlib.sha256(det_o).hexdigest() != hashlib.sha256(stk_o).hexdigest():
            raise RuntimeError(
                f"Detoured compiler {detour_exe} failed bit-identical parity check against {stock_exe}"
            )
    cache_root.mkdir(parents=True, exist_ok=True)
    stamp.write_text("ok\n", encoding="utf-8")


def main(argv: list[str] | None = None) -> int:
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument(
        "unit",
        help="Xenoblade unit name (e.g. main/monolib/src/work/CWorkControl)",
    )
    parser.add_argument(
        "symbol",
        help="Mangled or unmangled function symbol to capture",
    )
    parser.add_argument(
        "--reg-class",
        default="gpr",
        choices=("gpr", "fpr", "vr"),
        help="Register class to write to the output snapshot JSON (default: gpr)",
    )
    parser.add_argument(
        "--classes",
        default="gpr,fpr,vr",
        help="Comma-separated register classes captured inside the container",
    )
    parser.add_argument(
        "--output",
        type=Path,
        help="Output snapshot JSON path (default: /tmp/xb/regalloc/<symbol>.json)",
    )
    parser.add_argument(
        "--ninja",
        type=Path,
        default=REPO_ROOT / "build.ninja",
        help="Path to xenoblade build.ninja",
    )
    parser.add_argument(
        "--compiler",
        type=Path,
        default=REPO_ROOT / "build" / "compilers" / "Wii" / "1.1" / "mwcceppc.exe",
        help="Path to Wii/1.1 mwcceppc.exe",
    )
    parser.add_argument(
        "--sister-repo",
        type=Path,
        default=DEFAULT_SISTER_REPO,
        help="Path to mwcc-wii-1.1 repository",
    )
    parser.add_argument(
        "--detour-repo",
        type=Path,
        default=DEFAULT_DETOUR_REPO,
        help="Path to mwcc-tools repository containing wii_detour/ and build/detour/",
    )
    parser.add_argument(
        "--backend",
        choices=("auto", "detour", "gdb"),
        default="auto",
        help="Capture backend: detour (fast in-process PE hook, no GDB), gdb, or auto (default: auto)",
    )
    parser.add_argument("--image", default=DEFAULT_IMAGE)
    parser.add_argument("--platform", default=DEFAULT_PLATFORM)
    parser.add_argument("--timeout", type=int, default=120)
    parser.add_argument(
        "--all-symbols",
        action="store_true",
        help="Capture every function in the TU (still exports the requested symbol)",
    )
    parser.add_argument(
        "--dry-run",
        action="store_true",
        help="Print the constructed Docker command as JSON without running Docker",
    )
    args = parser.parse_args(argv)

    ninja_text = args.ninja.read_text(encoding="utf-8")
    want_detour_parse = args.backend in ("auto", "detour")
    compile_unit = parse_ninja_compile_unit(
        ninja_text,
        args.unit,
        supported_versions=frozenset(DETOUR_COMPILERS) if want_detour_parse else frozenset({"Wii/1.1"}),
    )
    out_path = args.output or default_output_path(args.symbol)
    run_id = f"{os.getpid()}-{uuid.uuid4().hex[:8]}"
    work_dir = out_path.parent / ".work" / f"{sanitize_symbol_filename(args.symbol)}.{run_id}"
    container_name = f"mwcc-cap-{run_id}"

    detour_subdir = DETOUR_COMPILERS.get(compile_unit.mw_version)
    detour_exe = (
        args.detour_repo / "build" / "detour" / detour_subdir / "mwcceppc.exe"
        if detour_subdir
        else None
    )
    use_detour = (
        args.backend == "detour"
        or (args.backend == "auto" and detour_exe is not None and detour_exe.is_file())
    )

    if use_detour:
        if detour_exe is None or not detour_exe.is_file():
            raise FileNotFoundError(
                f"Detoured compiler not found at {detour_exe}; run patch_pe.py or pass --backend gdb"
            )
        command = [
            "docker",
            "run",
            "--rm",
            "--pull",
            "never",
            "--name",
            container_name,
            "--platform",
            args.platform,
            "--network",
            "none",
            "--read-only",
            "--cap-drop",
            "ALL",
            "--security-opt",
            "no-new-privileges",
            "--pids-limit",
            "64",
            "--memory",
            "512m",
            "--cpus",
            "1",
            "-w",
            "/workspace",
            "--mount",
            _bind_mount(REPO_ROOT, "/workspace", read_only=True),
            "--mount",
            _bind_mount(detour_exe, "/candidate/mwcceppc.exe", read_only=True),
            "--mount",
            _bind_mount(work_dir, "/output", read_only=False),
            "-e",
            "MWCC_ORACLE_TRACE_FILE=/output/raw.trace",
            args.image,
            "qemu-i386",
            "/usr/local/bin/wibo",
            "/candidate/mwcceppc.exe",
            *build_compiler_args(compile_unit),
        ]
    else:
        if compile_unit.mw_version != "Wii/1.1":
            raise ValueError(
                f"unit {compile_unit.unit!r} uses compiler {compile_unit.mw_version!r}; "
                f"GDB fallback supports only 'Wii/1.1' (and detoured exe {detour_exe} is missing)"
            )
        command = build_docker_command(
            compile_unit=compile_unit,
            symbol=None if args.all_symbols else args.symbol,
            repo_root=REPO_ROOT,
            sister_repo=args.sister_repo,
            compiler_path=args.compiler,
            work_output_dir=work_dir,
            image=args.image,
            platform=args.platform,
            classes=args.classes,
        )
        # Insert --name right after `docker run` so timeouts can kill the container cleanly.
        command[2:2] = ["--name", container_name]

    if args.dry_run:
        print(
            json.dumps(
                {
                    "unit": compile_unit.unit,
                    "object_target": compile_unit.object_target,
                    "source": compile_unit.source,
                    "output": str(out_path),
                    "backend": "detour" if use_detour else "gdb",
                    "command": command,
                },
                indent=2,
            )
        )
        return 0

    if use_detour:
        stock_exe = REPO_ROOT / "build" / "compilers" / compile_unit.mw_version / "mwcceppc.exe"
        if stock_exe.is_file():
            verify_detour_parity_cached(
                detour_exe=detour_exe,
                stock_exe=stock_exe,
                image=args.image,
                platform=args.platform,
            )
    else:
        verify_compiler_sha256(args.compiler)

    work_dir.mkdir(parents=True, exist_ok=True)
    try:
        try:
            result = subprocess.run(
                command,
                capture_output=True,
                text=True,
                timeout=args.timeout,
            )
        except subprocess.TimeoutExpired:
            subprocess.run(["docker", "kill", container_name], capture_output=True, text=True)
            raise
        if result.returncode != 0:
            sys.stderr.write(result.stdout)
            sys.stderr.write(result.stderr)
            return result.returncode

        snap_dir = work_dir / "snapshots"
        if use_detour:
            detour_dir = args.detour_repo / "wii_detour"
            if str(detour_dir) not in sys.path:
                sys.path.insert(0, str(detour_dir))
            from to_snapshot import write_snapshot_dir  # type: ignore[import-not-found]

            classes = tuple(c.strip() for c in args.classes.split(",") if c.strip())
            write_snapshot_dir(
                work_dir / "raw.trace",
                snap_dir,
                compiler=compile_unit.mw_version,
                capture_classes=classes,
                target_symbol=None if args.all_symbols else args.symbol,
            )

        chosen = select_snapshot_from_manifest(snap_dir, args.symbol, args.reg_class)
        out_path.parent.mkdir(parents=True, exist_ok=True)
        shutil.copyfile(chosen, out_path)
        print(f"Wrote {out_path} (from {chosen}, backend={'detour' if use_detour else 'gdb'})")
        return 0
    finally:
        shutil.rmtree(work_dir, ignore_errors=True)


if __name__ == "__main__":
    raise SystemExit(main())
