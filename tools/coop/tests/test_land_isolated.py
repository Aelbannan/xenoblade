"""Unit tests for isolated landtree sync, CONFLICT detection, and copy-back."""
from __future__ import annotations

import hashlib
import os
import struct
import tempfile
import unittest
import zlib
from pathlib import Path
from unittest import mock

from tools.coop.land import isolated, ledger, runner


def _write(path: Path, text: str | bytes) -> None:
    path.parent.mkdir(parents=True, exist_ok=True)
    if isinstance(text, bytes):
        path.write_bytes(text)
    else:
        path.write_text(text, encoding="utf-8")


def _write_loose_git_blob(git_dir: Path, data: bytes) -> str:
    sha = ledger.blob_sha(data)
    raw = (b"blob %d\0" % len(data)) + data
    dst = git_dir / "objects" / sha[:2] / sha[2:]
    dst.parent.mkdir(parents=True, exist_ok=True)
    dst.write_bytes(zlib.compress(raw))
    return sha


def _write_pack_v2(git_dir: Path, blobs: list[bytes], *, with_ofs_delta: tuple[int, bytes] | None = None) -> list[str]:
    """Build a minimal git pack v2 (.pack + .idx) containing *blobs* and an optional OFS_DELTA."""
    entries: list[tuple[bytes, int]] = []  # (sha_bytes, pack_offset)
    pack = bytearray(b"PACK")
    count = len(blobs) + (1 if with_ofs_delta is not None else 0)
    pack += struct.pack(">II", 2, count)

    def _encode_type_size(obj_type: int, size: int) -> bytes:
        first = ((obj_type & 7) << 4) | (size & 0x0F)
        size >>= 4
        out = bytearray()
        if size:
            out.append(first | 0x80)
            while size:
                b = size & 0x7F
                size >>= 7
                out.append(b | (0x80 if size else 0))
        else:
            out.append(first)
        return bytes(out)

    def _varint_le(val: int) -> bytes:
        out = bytearray()
        while True:
            b = val & 0x7F
            val >>= 7
            if val:
                out.append(b | 0x80)
            else:
                out.append(b)
                return bytes(out)

    for b in blobs:
        ofs = len(pack)
        sha = bytes.fromhex(ledger.blob_sha(b))
        entries.append((sha, ofs))
        pack += _encode_type_size(3, len(b)) + zlib.compress(b)

    if with_ofs_delta is not None:
        base_idx, target = with_ofs_delta
        base = blobs[base_idx]
        base_ofs = entries[base_idx][1]
        cur_ofs = len(pack)
        neg = cur_ofs - base_ofs
        # Encode OFS_DELTA negative offset (git format)
        enc = [neg & 0x7F]
        neg >>= 7
        while neg:
            neg -= 1
            enc.append((neg & 0x7F) | 0x80)
            neg >>= 7
        enc.reverse()
        # Simple delta: copy prefix of base + insert literal tail
        prefix = min(len(base), 4)
        delta = bytearray()
        delta += _varint_le(len(base))
        delta += _varint_le(len(target))
        if prefix and target[:prefix] == base[:prefix]:
            delta.append(0x80 | 0x10)  # copy at offset 0, size byte follows
            delta.append(prefix)
            tail = target[prefix:]
        else:
            tail = target
        while tail:
            chunk = tail[:127]
            delta.append(len(chunk))
            delta += chunk
            tail = tail[127:]
        sha = bytes.fromhex(ledger.blob_sha(target))
        entries.append((sha, cur_ofs))
        pack += _encode_type_size(6, len(delta)) + bytes(enc) + zlib.compress(bytes(delta))

    pack_sha = hashlib.sha1(pack).digest()
    pack += pack_sha

    # Build .idx v2
    sorted_entries = sorted(entries, key=lambda e: e[0])
    fanout = [0] * 256
    for sha_b, _ in sorted_entries:
        for i in range(sha_b[0], 256):
            fanout[i] += 1
    idx = bytearray(b"\xfftOc")
    idx += struct.pack(">I", 2)
    idx += struct.pack(">256I", *fanout)
    for sha_b, _ in sorted_entries:
        idx += sha_b
    for _ in sorted_entries:
        idx += struct.pack(">I", 0)  # crc32 unused by reader
    for _, ofs in sorted_entries:
        idx += struct.pack(">I", ofs)
    idx += pack_sha
    idx += hashlib.sha1(idx).digest()

    pdir = git_dir / "objects" / "pack"
    pdir.mkdir(parents=True, exist_ok=True)
    stem = f"pack-{pack_sha.hex()}"
    (pdir / f"{stem}.pack").write_bytes(bytes(pack))
    (pdir / f"{stem}.idx").write_bytes(bytes(idx))
    return [sha_b.hex() for sha_b, _ in entries]


def _make_mock_repo(root: Path) -> tuple[Path, Path, Path]:
    """Create a tiny repo tree + ledger + blobs dir for isolated tests."""
    _write(root / "src/a.cpp", "int a() { return 1; }\n")
    _write(root / "src/b.cpp", "int b() { return 2; }\n")
    _write(root / "src/a.ctx.c", "// generated context - must not be synced\n")
    _write(root / "include/macros.inc", ".macro FOO\n.endm\n")
    _write(root / "libs/PowerPC_EABI_Support/include/stl/cmath", "// stl header\n")
    _write(root / "libs/PowerPC_EABI_Support/src/Runtime/New.cp", "// cp source\n")
    _write(root / "config/us/symbols.txt", "a__Fv = .text:0x80001000;\n")
    _write(root / "config/eu/symbols.txt", "a__Fv = .text:0x80001000;\n")
    _write(root / "config/jp/symbols.txt", "a__Fv = .text:0x80001000;\n")
    _write(root / "config/us/build.sha1", "deadbeef\n")
    _write(root / "configure.py", "# configure\n")
    _write(root / "orig/us/sys/main.dol", b"DOL")
    _write(root / "build/compilers/info.txt", "mwcc")
    _write(root / "build/tools/wibo", b"WIBO")
    _write(root / "build/binutils/powerpc-eabi-nm", b"NM")
    _write(root / "tools/project.py", "# project\n")
    _write(root / "tools/coop/hexdiff.py", "# hexdiff\n")
    _write(root / "tools/coop/targets.json", '{"targets": []}\n')

    state = root / "state"
    lp = state / "ledger.jsonl"
    blobs = state / "blobs"
    last_tree = state / "last_tree.json"
    hashes = ledger.tree_hashes(root=root)
    ledger.record(hashes, task="init", kind="adopt", ledger=lp, root=root, blobs_dir=blobs)
    ledger.save_last_tree(hashes, path=last_tree)
    return lp, blobs, last_tree


class GitObjectStoreTests(unittest.TestCase):
    def test_reads_loose_and_pack_v2_including_ofs_delta(self):
        with tempfile.TemporaryDirectory() as td:
            git_dir = Path(td) / ".git"
            loose_data = b"int loose_fn() { return 42; }\n"
            loose_sha = _write_loose_git_blob(git_dir, loose_data)

            base_data = b"int packed_fn() { return 1; }\n"
            delta_target = b"int packed_fn() { return 999; }\n"
            shas = _write_pack_v2(git_dir, [base_data], with_ofs_delta=(0, delta_target))

            store = isolated.GitObjectStore(git_dir)
            self.assertEqual(store.read_blob(loose_sha), loose_data)
            self.assertEqual(store.read_blob(shas[0]), base_data)
            self.assertEqual(store.read_blob(shas[1]), delta_target)
            self.assertIsNone(store.read_blob("0" * 40))


class LandtreeSyncTests(unittest.TestCase):
    def test_sync_reconstructs_dirty_files_and_symlinks_readonly_inputs(self):
        with tempfile.TemporaryDirectory() as td:
            main = Path(td) / "main"
            land = Path(td) / "landtree"
            lp, blobs, last_tree = _make_mock_repo(main)

            orig_b = (main / "src/b.cpp").read_bytes()
            # Simulate an in-flight agent editing src/b.cpp and creating a brand-new unledgered file
            _write(main / "src/b.cpp", "int b() { return 999; } // dirty agent edit\n")
            _write(main / "src/new_unledgered.cpp", "int stray() { return 0; }\n")

            rep = isolated.sync_landtree(main, land, ledger_path=lp, blobs_dir=blobs, last_tree_path=last_tree)
            self.assertTrue(rep.needs_configure)
            self.assertEqual(rep.dirty_synced, ["src/b.cpp"])
            self.assertEqual(rep.dirty_skipped_new, ["src/new_unledgered.cpp"])

            # Landtree has ledgered src/b.cpp, NOT the dirty main copy
            self.assertEqual((land / "src/b.cpp").read_bytes(), orig_b)
            self.assertFalse((land / "src/new_unledgered.cpp").exists())
            # Ignored .ctx.c not copied; non-gated tracked sources (.cp, .inc, STL, .sha1) copied
            self.assertFalse((land / "src/a.ctx.c").exists())
            self.assertTrue((land / "include/macros.inc").is_file())
            self.assertTrue((land / "libs/PowerPC_EABI_Support/include/stl/cmath").is_file())
            self.assertTrue((land / "libs/PowerPC_EABI_Support/src/Runtime/New.cp").is_file())
            self.assertTrue((land / "config/us/build.sha1").is_file())

            # Read-only inputs are symlinks; targets.json is an isolated real file
            self.assertTrue((land / "orig").is_symlink())
            self.assertTrue((land / "build/compilers").is_symlink())
            self.assertTrue((land / "build/tools").is_symlink())
            self.assertTrue((land / "build/binutils").is_symlink())
            self.assertTrue((land / "tools/project.py").is_symlink())
            self.assertTrue((land / "tools/coop/hexdiff.py").is_symlink())
            self.assertFalse((land / "tools/coop/targets.json").is_symlink())
            self.assertTrue((land / "tools/coop/targets.json").is_file())

            # Re-sync preserves mtimes on unchanged files (incremental ninja)
            _write(land / "build.ninja", "# ninja\n")
            _write(land / "objdiff.json", '{"units": []}\n')
            mtime_a = (land / "src/a.cpp").stat().st_mtime_ns
            mtime_b = (land / "src/b.cpp").stat().st_mtime_ns
            rep2 = isolated.sync_landtree(main, land, ledger_path=lp, blobs_dir=blobs, last_tree_path=last_tree)
            self.assertEqual(rep2.written, [])
            self.assertEqual(rep2.removed, [])
            self.assertFalse(rep2.needs_configure)
            self.assertEqual((land / "src/a.cpp").stat().st_mtime_ns, mtime_a)
            self.assertEqual((land / "src/b.cpp").stat().st_mtime_ns, mtime_b)

    def test_sync_falls_back_to_git_objects_when_blobs_cache_empty(self):
        with tempfile.TemporaryDirectory() as td:
            main = Path(td) / "main"
            land = Path(td) / "landtree"
            lp, _blobs, last_tree = _make_mock_repo(main)
            empty_blobs = Path(td) / "empty_blobs"

            orig_a = (main / "src/a.cpp").read_bytes()
            _write_loose_git_blob(main / ".git", orig_a)
            _write(main / "src/a.cpp", "int a() { return 123; } // dirty\n")

            rep = isolated.sync_landtree(main, land, ledger_path=lp, blobs_dir=empty_blobs, last_tree_path=last_tree)
            self.assertEqual(rep.dirty_synced, ["src/a.cpp"])
            self.assertEqual((land / "src/a.cpp").read_bytes(), orig_a)

    def test_sync_raises_if_dirty_blob_unrecoverable(self):
        with tempfile.TemporaryDirectory() as td:
            main = Path(td) / "main"
            land = Path(td) / "landtree"
            lp, _blobs, last_tree = _make_mock_repo(main)
            empty_blobs = Path(td) / "empty_blobs"
            _write(main / "src/a.cpp", "int a() { return 999; } // dirty\n")
            with self.assertRaises(isolated.SyncError):
                isolated.sync_landtree(main, land, ledger_path=lp, blobs_dir=empty_blobs, last_tree_path=last_tree)


class ConflictAndCopyBackTests(unittest.TestCase):
    def test_conflict_detection_and_atomic_copy_back(self):
        with tempfile.TemporaryDirectory() as td:
            main = Path(td) / "main"
            land = Path(td) / "landtree"
            lp, blobs, last_tree = _make_mock_repo(main)
            isolated.sync_landtree(main, land, ledger_path=lp, blobs_dir=blobs, last_tree_path=last_tree)
            seen = ledger.load(lp)

            pre = isolated.snapshot_hashes(["src/a.cpp", "src/b.cpp"], land)
            # Apply passing edits in landtree
            _write(land / "src/a.cpp", "int a() { return 10; }\n")
            _write(land / "src/b.cpp", "int b() { return 20; }\n")

            # Simulate an in-flight agent dirtying src/b.cpp in main
            dirty_b = b"int b() { return 777; } // agent\n"
            _write(main / "src/b.cpp", dirty_b)

            # Atomic copy-back must refuse and leave BOTH src/a.cpp and src/b.cpp untouched in main
            orig_a = (main / "src/a.cpp").read_bytes()
            conflicts = isolated.copy_back(["src/a.cpp", "src/b.cpp"], pre, land, main, seen)
            self.assertEqual(conflicts, ["src/b.cpp"])
            self.assertEqual((main / "src/a.cpp").read_bytes(), orig_a)
            self.assertEqual((main / "src/b.cpp").read_bytes(), dirty_b)

            # Copying back only clean src/a.cpp succeeds and leaves dirty src/b.cpp intact
            conflicts_a = isolated.copy_back(["src/a.cpp"], pre, land, main, seen)
            self.assertEqual(conflicts_a, [])
            self.assertEqual((main / "src/a.cpp").read_text(), "int a() { return 10; }\n")
            self.assertEqual((main / "src/b.cpp").read_bytes(), dirty_b)

    def test_isolated_repo_passes_with_unrelated_dirty_and_bisects_midbuild_conflict(self):
        with tempfile.TemporaryDirectory() as td:
            root = Path(td)
            main = root / "main"
            land = root / "landtree"
            plans_dir = root / "plans"
            plans_dir.mkdir()
            lp, blobs, last_tree = _make_mock_repo(main)
            _write(main / "src/c.cpp", "int c() { return 3; }\n")
            hashes = ledger.tree_hashes(root=main)
            ledger.record(hashes, task="init2", kind="adopt", ledger=lp, root=main, blobs_dir=blobs)
            ledger.save_last_tree(hashes, path=last_tree)

            # Unrelated file src/c.cpp is dirty in main throughout the run
            dirty_c = b"int c() { return 333; } // in-flight WREG5\n"
            _write(main / "src/c.cpp", dirty_c)

            isolated.sync_landtree(main, land, ledger_path=lp, blobs_dir=blobs, last_tree_path=last_tree)
            self.assertEqual((land / "src/c.cpp").read_text(), "int c() { return 3; }\n")

            p1_patch = plans_dir / "P1.patch"
            p1_patch.write_text(
                "--- src/a.cpp\n+++ src/a.cpp\n@@ -1 +1 @@\n"
                "-int a() { return 1; }\n+int a() { return 11; }\n"
            )
            p2_patch = plans_dir / "P2.patch"
            p2_patch.write_text(
                "--- src/b.cpp\n+++ src/b.cpp\n@@ -1 +1 @@\n"
                "-int b() { return 2; }\n+int b() { return 22; }\n"
            )
            p1 = runner.resolve(runner.Plan("P1", patch=str(p1_patch)))
            p2 = runner.resolve(runner.Plan("P2", patch=str(p2_patch)))

            # Seed baseline snapshot matching landtree's tree_id
            cache = root / "last_snapshot.json"
            base_hashes = ledger.tree_hashes(root=land)
            base_snap = {
                "units": {"main/a": {"fns": {"a": "✓"}, "data": {}, "extab": True, "hard": {}}},
                "headers": {},
                "errors": {},
                "build_ok": True,
                "ban_keys": list(runner.snapshot.bans.KEYS),
                "tree": ledger.tree_id(base_hashes),
            }
            runner.snapshot.save(base_snap, cache)

            measure_calls = 0

            def fake_measure(jobs, root=None):
                nonlocal measure_calls
                measure_calls += 1
                self.assertEqual(root, land)
                # On the first (grouped [P1, P2]) measurement, simulate an agent dirtying src/b.cpp mid-build!
                if measure_calls == 1:
                    _write(main / "src/b.cpp", "int b() { return 888; } // mid-build agent edit\n")
                h = ledger.tree_hashes(root=land)
                s = dict(base_snap)
                s["tree"] = ledger.tree_id(h)
                return s, h

            repo = runner.Repo(
                jobs=1,
                cache=cache,
                work_root=land,
                main_root=main,
                isolated_mode=True,
                ledger_path=lp,
                blobs_dir=blobs,
                last_tree_path=last_tree,
                snapdir=root / "restore",
            )
            ok: list[str] = []
            conf: list[str] = []
            rev: list[str] = []

            def on_fail(p, r):
                if r and r.startswith("CONFLICT:"):
                    conf.append(p.task)
                else:
                    rev.append(p.task)

            with mock.patch.object(runner, "measure", side_effect=fake_measure):
                runner.bisect_apply(
                    [p1, p2],
                    repo.try_group,
                    lambda gg: [ok.append(p.task) for p in gg],
                    on_fail,
                )

            # P1 landed despite dirty src/c.cpp AND mid-build conflict on P2; P2 skipped as CONFLICT
            self.assertEqual(ok, ["P1"])
            self.assertEqual(conf, ["P2"])
            self.assertEqual(rev, [])
            self.assertEqual((main / "src/a.cpp").read_text(), "int a() { return 11; }\n")
            self.assertEqual((main / "src/b.cpp").read_text(), "int b() { return 888; } // mid-build agent edit\n")
            self.assertEqual((main / "src/c.cpp").read_bytes(), dirty_c)
            # Landtree reverted P2 cleanly and kept P1
            self.assertEqual((land / "src/a.cpp").read_text(), "int a() { return 11; }\n")
            self.assertEqual((land / "src/b.cpp").read_text(), "int b() { return 2; }\n")
            # New P1 state is ledgered and its blob cached
            seen = ledger.load(lp)
            self.assertIn(("src/a.cpp", ledger.blob_sha(b"int a() { return 11; }\n")), seen)
            self.assertIsNotNone(ledger.load_blob(ledger.blob_sha(b"int a() { return 11; }\n"), blobs_dir=blobs))

    def test_isolated_renames_compose_copy_back_and_conflict_on_symbols_txt(self):
        with tempfile.TemporaryDirectory() as td:
            root = Path(td)
            main = root / "main"
            land = root / "landtree"
            plans_dir = root / "plans"
            plans_dir.mkdir()
            lp, blobs, last_tree = _make_mock_repo(main)
            syms = (
                "a__Fv = .text:0x80001000;\n"
                "lbl_eu_80520000 = .data:0x80520000;\n"
                "b__Fv = .text:0x80002000;\n"
                "lbl_eu_80520100 = .data:0x80520100;\n"
            )
            _write(main / "config/us/symbols.txt", syms)
            _write(main / "config/eu/symbols.txt", syms)
            _write(main / "tools/coop/targets.json", '{"targets": [{"symbol": "a__Fv"}, {"symbol": "b__Fv"}]}\n')
            _write(main / "src/c.cpp", "int c() { return 3; }\n")
            hashes = ledger.tree_hashes(root=main)
            ledger.record(hashes, task="init_ren", kind="adopt", ledger=lp, root=main, blobs_dir=blobs)
            ledger.save_last_tree(hashes, path=last_tree)

            # Unrelated dirty file in main throughout
            dirty_c = b"int c() { return 333; } // unrelated in-flight edit\n"
            _write(main / "src/c.cpp", dirty_c)

            isolated.sync_landtree(main, land, ledger_path=lp, blobs_dir=blobs, last_tree_path=last_tree)

            (plans_dir / "R1.patch").write_text(
                "--- src/a.cpp\n+++ src/a.cpp\n@@ -1 +1 @@\n-int a() { return 1; }\n+int a() { return 11; }\n"
            )
            (plans_dir / "R2.patch").write_text(
                "--- src/b.cpp\n+++ src/b.cpp\n@@ -1 +1 @@\n-int b() { return 2; }\n+int b() { return 22; }\n"
            )
            q = (
                "R1\ta__Fv=a_new__Fv lbl_eu_80520000=__vt__1A\t\t\t\n"
                "R2\tlbl_eu_80520100=__vt__1B\t\t\t\n"
            )
            plans = [runner.resolve(p) for p in runner.parse_queue(q, str(plans_dir))]

            cache = root / "last_snapshot.json"
            base_hashes = ledger.tree_hashes(root=land)
            base_snap = {
                "units": {"main/a": {"fns": {"a__Fv": "✓"}, "data": {}, "extab": True, "hard": {}}},
                "headers": {},
                "errors": {},
                "build_ok": True,
                "ban_keys": list(runner.snapshot.bans.KEYS),
                "tree": ledger.tree_id(base_hashes),
            }
            runner.snapshot.save(base_snap, cache)

            def fake_measure(jobs, root=None):
                us_txt = (root / "config/us/symbols.txt").read_text()
                a_sym = "a_new__Fv" if "a_new__Fv = " in us_txt else "a__Fv"
                h = ledger.tree_hashes(root=root)
                s = {
                    **base_snap,
                    "units": {"main/a": {"fns": {a_sym: "✓"}, "data": {}, "extab": True, "hard": {}}},
                    "tree": ledger.tree_id(h),
                }
                return s, h

            repo = runner.Repo(
                jobs=1,
                cache=cache,
                work_root=land,
                main_root=main,
                isolated_mode=True,
                ledger_path=lp,
                blobs_dir=blobs,
                last_tree_path=last_tree,
                snapdir=root / "restore",
            )
            with mock.patch.object(runner, "measure", side_effect=fake_measure):
                ok, reason = repo.try_group(plans)

            self.assertTrue(ok, reason)
            # Both source files AND composed US/EU symbols.txt + targets.json copied back to main
            self.assertEqual((main / "src/a.cpp").read_text(), "int a() { return 11; }\n")
            self.assertEqual((main / "src/b.cpp").read_text(), "int b() { return 22; }\n")
            self.assertEqual((main / "src/c.cpp").read_bytes(), dirty_c)
            for reg in ("us", "eu"):
                txt = (main / f"config/{reg}/symbols.txt").read_text()
                self.assertIn("a_new__Fv = .text:0x80001000;", txt)
                self.assertIn("__vt__1A = .data:0x80520000;", txt)
                self.assertIn("__vt__1B = .data:0x80520100;", txt)
            self.assertIn("a_new__Fv", (main / "tools/coop/targets.json").read_text())
            seen = ledger.load(lp)
            self.assertIn(("config/us/symbols.txt", ledger.blob_sha((main / "config/us/symbols.txt").read_bytes())), seen)
            self.assertIn(("config/eu/symbols.txt", ledger.blob_sha((main / "config/eu/symbols.txt").read_bytes())), seen)

            # Now test mid-build CONFLICT when main's config/us/symbols.txt becomes dirty during measure
            (plans_dir / "R3.patch").write_text(
                "--- src/b.cpp\n+++ src/b.cpp\n@@ -1 +1 @@\n-int b() { return 22; }\n+int b() { return 33; }\n"
            )
            p3 = runner.resolve(runner.parse_queue("R3\tb__Fv=b_new__Fv\t\t\t\n", str(plans_dir))[0])
            pre_land_us = (land / "config/us/symbols.txt").read_bytes()
            pre_main_b = (main / "src/b.cpp").read_bytes()
            dirty_us = (main / "config/us/symbols.txt").read_text() + "# dirty edit\n"

            def conflict_measure(jobs, root=None):
                _write(main / "config/us/symbols.txt", dirty_us)
                return fake_measure(jobs, root=root)

            with mock.patch.object(runner, "measure", side_effect=conflict_measure):
                ok3, reason3 = repo.try_group([p3])

            self.assertFalse(ok3)
            self.assertIn("CONFLICT:", reason3 or "")
            self.assertIn("config/us/symbols.txt", reason3 or "")
            # Atomic refusal: src/b.cpp NOT copied to main, dirty symbols.txt untouched in main, landtree reverted
            self.assertEqual((main / "src/b.cpp").read_bytes(), pre_main_b)
            self.assertEqual((main / "config/us/symbols.txt").read_text(), dirty_us)
            self.assertEqual((land / "config/us/symbols.txt").read_bytes(), pre_land_us)
            self.assertEqual((land / "src/b.cpp").read_text(), "int b() { return 22; }\n")

    def test_isolated_gate_rejection_reverts_symbols_txt_in_landtree(self):
        with tempfile.TemporaryDirectory() as td:
            root = Path(td)
            main = root / "main"
            land = root / "landtree"
            plans_dir = root / "plans"
            plans_dir.mkdir()
            lp, blobs, last_tree = _make_mock_repo(main)
            syms = "a__Fv = .text:0x80001000;\nlbl_eu_80520000 = .data:0x80520000;\n"
            _write(main / "config/us/symbols.txt", syms)
            _write(main / "config/eu/symbols.txt", syms)
            hashes = ledger.tree_hashes(root=main)
            ledger.record(hashes, task="init_rev", kind="adopt", ledger=lp, root=main, blobs_dir=blobs)
            ledger.save_last_tree(hashes, path=last_tree)
            isolated.sync_landtree(main, land, ledger_path=lp, blobs_dir=blobs, last_tree_path=last_tree)

            (plans_dir / "R1.patch").write_text(
                "--- src/a.cpp\n+++ src/a.cpp\n@@ -1 +1 @@\n-int a() { return 1; }\n+int a() { return 99; }\n"
            )
            p1 = runner.resolve(runner.parse_queue("R1\tlbl_eu_80520000=__vt__1A\t\t\t\n", str(plans_dir))[0])

            cache = root / "last_snapshot.json"
            base_hashes = ledger.tree_hashes(root=land)
            base_snap = {
                "units": {"main/a": {"fns": {"a__Fv": "✓"}, "data": {}, "extab": True, "hard": {}}},
                "headers": {},
                "errors": {},
                "build_ok": True,
                "ban_keys": list(runner.snapshot.bans.KEYS),
                "tree": ledger.tree_id(base_hashes),
            }
            runner.snapshot.save(base_snap, cache)

            def failing_measure(jobs, root=None):
                h = ledger.tree_hashes(root=root)
                s = {
                    **base_snap,
                    "units": {"main/a": {"fns": {"a__Fv": "✗"}, "data": {}, "extab": True, "hard": {}}},
                    "tree": ledger.tree_id(h),
                }
                return s, h

            repo = runner.Repo(
                jobs=1,
                cache=cache,
                work_root=land,
                main_root=main,
                isolated_mode=True,
                ledger_path=lp,
                blobs_dir=blobs,
                last_tree_path=last_tree,
                snapdir=root / "restore",
            )
            with mock.patch.object(runner, "measure", side_effect=failing_measure):
                ok, reason = repo.try_group([p1])

            self.assertFalse(ok)
            self.assertIn("lost:a", reason or "")
            # Both landtree and main still have original symbols.txt and src/a.cpp
            self.assertEqual((land / "config/us/symbols.txt").read_text(), syms)
            self.assertEqual((land / "config/eu/symbols.txt").read_text(), syms)
            self.assertEqual((land / "src/a.cpp").read_text(), "int a() { return 1; }\n")
            self.assertEqual((main / "config/us/symbols.txt").read_text(), syms)
            self.assertEqual((main / "src/a.cpp").read_text(), "int a() { return 1; }\n")


if __name__ == "__main__":
    unittest.main()
