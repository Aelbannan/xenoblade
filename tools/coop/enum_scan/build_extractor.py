#!/usr/bin/env python3
"""Build tools/coop/enum_scan/extractor.cpp against Homebrew LLVM.

Output is cached in /tmp/xb/enum_scan/bin/enum_extractor keyed by source hash
and LLVM prefix.
"""
from __future__ import annotations

import hashlib
import os
import pathlib
import shlex
import subprocess
import sys

SRC = pathlib.Path(__file__).with_name("extractor.cpp")
LLVM = pathlib.Path(os.environ.get("LLVM_PREFIX", "/opt/homebrew/opt/llvm"))
OUT_DIR = pathlib.Path("/tmp/xb/enum_scan/bin")


def run(cmd: list[str]) -> str:
    return subprocess.check_output(cmd, text=True).strip()


def build(force: bool = False) -> pathlib.Path:
    OUT_DIR.mkdir(parents=True, exist_ok=True)
    out = OUT_DIR / "enum_extractor"
    digest_src = hashlib.sha256(SRC.read_bytes())
    digest_src.update(str(LLVM).encode())
    digest = digest_src.hexdigest()[:16]
    stamp = OUT_DIR / "enum_extractor.sha"
    if not force and out.exists() and stamp.exists() and stamp.read_text().strip() == digest:
        return out

    llvm_config = LLVM / "bin" / "llvm-config"
    if not llvm_config.exists():
        raise SystemExit(f"missing {llvm_config}; set LLVM_PREFIX")
    cxxflags = shlex.split(run([str(llvm_config), "--cxxflags"]))
    ldflags = shlex.split(run([str(llvm_config), "--ldflags"]))
    tmp = out.with_name(out.name + ".tmp")
    cmd = [
        str(LLVM / "bin" / "clang++"),
        *cxxflags,
        "-O2",
        "-fno-exceptions",
        "-Wall",
        "-Wextra",
        "-Wno-unused-parameter",
        str(SRC),
        *ldflags,
        f"-L{LLVM / 'lib'}",
        "-lclang-cpp",
        "-lLLVM",
        f"-Wl,-rpath,{LLVM / 'lib'}",
        "-o",
        str(tmp),
    ]
    subprocess.run(cmd, check=True)
    os.replace(tmp, out)
    stamp.write_text(digest + "\n")
    return out


if __name__ == "__main__":
    print(build(force="--force" in sys.argv))
