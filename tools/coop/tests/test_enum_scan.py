"""Regression tests for tools/coop/enum_scan.

Synthetic C++98-style fixtures exercise the LibTooling extractor and the
reducer end to end. Extractor tests build the real executable (cached under
/tmp/xb/enum_scan/bin) and run it on temporary TUs; reducer-only tests feed
synthetic NDJSON directly.
"""
from __future__ import annotations

import json
import pathlib
import subprocess
import sys
import tempfile
import unittest

ROOT = pathlib.Path(__file__).resolve().parents[3]
sys.path.insert(0, str(ROOT))

from tools.coop.enum_scan import analyze as enum_analyze  # noqa: E402
from tools.coop.enum_scan import build_extractor  # noqa: E402
from tools.coop.enum_scan import scan as enum_scan  # noqa: E402

LLVM_CLANG = pathlib.Path("/opt/homebrew/opt/llvm/bin/clang++")


def _extract_files(sources: dict[str, str]) -> tuple[list[dict], list[str], dict[str, list[dict]]]:
    """Write sources, run the extractor on each, and return (records, uses, raw)."""
    with tempfile.TemporaryDirectory(prefix="enum_scan_test_") as td:
        root = pathlib.Path(td).resolve()
        extractor = build_extractor.build(force=False)
        prefix = str(root) + "/"
        raw: dict[str, list[dict]] = {}
        for name, text in sources.items():
            p = root / name
            p.parent.mkdir(parents=True, exist_ok=True)
            p.write_text(text)
            cmd = [
                str(extractor),
                str(root),
                str(p),
                "--project-prefix",
                prefix,
                "--",
                "-nostdinc",
                "--target=powerpc-eabi",
                "--language=c++",
                "--std=c++11",
                "-I",
                str(root),
                "-I.",
                "-fno-access-control",
                "-fms-compatibility",
                "-fsyntax-only",
                "-w",
            ]
            proc = subprocess.run(cmd, capture_output=True, text=True, timeout=60)
            recs = []
            for line in proc.stdout.splitlines():
                try:
                    recs.append(json.loads(line))
                except Exception:
                    pass
            if proc.returncode not in (0, 1) or not recs:
                raise AssertionError(
                    f"extractor failed for {name}: rc={proc.returncode} "
                    f"stderr={proc.stderr[:400]}"
                )
            raw[name] = recs
        return [r for recs in raw.values() for r in recs], list(raw), raw


def _analyze_raw(raw: dict[str, list[dict]]) -> dict:
    with tempfile.TemporaryDirectory(prefix="enum_scan_an_") as td:
        root = pathlib.Path(td) / "scan"
        raw_dir = root / "raw"
        raw_dir.mkdir(parents=True)
        manifest = []
        for i, (name, recs) in enumerate(raw.items()):
            slug = f"tu{i}__{pathlib.Path(name).name.replace('/', '__')}"
            (raw_dir / f"{slug}.jsonl").write_text(
                "\n".join(json.dumps(r) for r in recs) + "\n"
            )
            manifest.append({"tu": name, "slug": slug, "rc": 0, "lines": len(recs)})
        (root / "manifest.json").write_text(json.dumps(manifest))
        out = root / "analysis"
        enum_analyze.analyze(root, root / "manifest.json", out,
                             targets_path=root / "no-targets.json")
        return json.loads((out / "candidates.json").read_text())


def _by_display(data: dict, needle: str) -> list[dict]:
    return [c for c in data["candidates"] if needle in (c.get("display") or "")]


@unittest.skipUnless(LLVM_CLANG.exists(), "Homebrew LLVM not installed")
class ExtractorAnalyzerTests(unittest.TestCase):
    def test_same_named_fields_stay_distinct(self):
        src = """
        typedef unsigned char u8;
        class A {
        public:
            u8 mState;
            A() { mState = 0; }
            void f() { if (mState == 1) mState = 2; if (mState == 3) mState = 0; }
        };
        class B {
        public:
            u8 mState;
            B() { mState = 10; }
            void f() { if (mState == 20) mState = 30; }
        };
        """
        _, _, raw = _extract_files({"a.cpp": src})
        data = _analyze_raw(raw)
        a = _by_display(data, "A::mState")
        b = _by_display(data, "B::mState")
        self.assertEqual(len(a), 1)
        self.assertEqual(len(b), 1)
        self.assertNotEqual(a[0]["key"], b[0]["key"])
        self.assertEqual(a[0]["values"], [0, 1, 2, 3])
        self.assertEqual(b[0]["values"], [10, 20, 30])

    def test_array_subscript_flags_split(self):
        src = """
        typedef unsigned int u32;
        struct Flags { u32 flags; };
        struct C {
            Flags mFlagsArray[2];
            void init();
        };
        void C::init() {
            mFlagsArray[0].flags = 0;
            mFlagsArray[1].flags = 0;
            if (mFlagsArray[0].flags & 0x10) mFlagsArray[0].flags |= 0x20;
            if (mFlagsArray[1].flags & 0x100) mFlagsArray[1].flags |= 0x200;
        }
        """
        _, _, raw = _extract_files({"flags.cpp": src})
        data = _analyze_raw(raw)
        f0 = [c for c in data["candidates"] if "mFlagsArray[@0]" in (c.get("display") or "")]
        f1 = [c for c in data["candidates"] if "mFlagsArray[@1]" in (c.get("display") or "")]
        self.assertEqual(len(f0), 1)
        self.assertEqual(len(f1), 1)
        self.assertNotEqual(f0[0]["key"], f1[0]["key"])
        self.assertEqual(f0[0]["class"], "bitflags")
        self.assertEqual(f1[0]["class"], "bitflags")
        self.assertIn(0x10, f0[0]["values"])
        self.assertIn(0x100, f1[0]["values"])
        self.assertNotIn(0x100, f0[0]["values"])

    def test_sentinel_and_param_alias(self):
        src = """
        typedef signed char s8;
        struct Talk {
            s8 mEntryType;
            Talk() { mEntryType = -1; }
            void set(s8 t) { mEntryType = t; }
        };
        void g() {
            Talk t;
            t.set(0); t.set(1); t.set(2); t.set(3);
        }
        """
        _, _, raw = _extract_files({"talk.cpp": src})
        data = _analyze_raw(raw)
        hits = [c for c in data["candidates"] if c.get("name") == "mEntryType"]
        self.assertEqual(len(hits), 1)
        self.assertEqual(hits[0]["class"], "nominal")
        self.assertEqual(set(hits[0]["values"]), {-1, 0, 1, 2, 3})
        self.assertEqual(hits[0]["sign"], "signed")

    def test_pure_bool_bucket_and_loop_rejected(self):
        src = """
        typedef unsigned char u8;
        struct S {
            u8 mReady;
            S() { mReady = 0; }
            void f() { if (mReady == 1) mReady = 0; }
        };
        void loop() { for (int i = 0; i < 4; i++) {} }
        """
        _, _, raw = _extract_files({"b.cpp": src})
        data = _analyze_raw(raw)
        ready = [c for c in data["candidates"] if c.get("name") == "mReady"]
        self.assertEqual(len(ready), 1)
        self.assertEqual(ready[0]["class"], "bool_candidate")
        loops = [c for c in data["candidates"] if c.get("name") == "i"]
        self.assertTrue(all(c["class"] not in ("nominal", "bitflags") for c in loops))

    def test_packed_bitfield_keeps_shift(self):
        src = """
        typedef unsigned int u32;
        struct S {
            u32 mFlags;
            S() { mFlags = 0; }
            int f() {
                if (mFlags & 0x100) mFlags |= 0x100;
                return (mFlags >> 8) & 0xFF;
            }
        };
        """
        recs, _, raw = _extract_files({"packed.cpp": src})
        packed = [r for r in recs if r.get("t") == "use" and r.get("op") == "packed"]
        self.assertTrue(packed)
        self.assertEqual(packed[0]["shift"], 8)
        data = _analyze_raw(raw)
        hits = [c for c in data["candidates"] if c.get("name") == "mFlags"]
        self.assertTrue(hits)
        self.assertEqual(hits[0]["class"], "packed_bitfield")

    def test_return_dataflow_and_macro_enum_provenance(self):
        src = """
        #define STATE_ON 2
        typedef unsigned char u8;
        enum State { ST_OFF = 0, ST_IDLE = 1, ST_ON = 2 };
        struct S {
            u8 mState;
            S() { mState = 0; }
            u8 getState() { return mState; }
            void f() { if (getState() == STATE_ON) mState = ST_ON; }
        };
        """
        recs, _, raw = _extract_files({"ret.cpp": src})
        uses = [r for r in recs if r.get("t") == "use"]
        sw = [r for r in uses if r.get("op") == "eq" and r.get("macro") == "STATE_ON"]
        self.assertTrue(sw)
        prov = [r for r in uses if r.get("op") == "assign" and r.get("enum_usr")]
        self.assertTrue(prov)
        edges = [r for r in recs if r.get("t") == "edge" and "mState" in r.get("src", "")]
        self.assertTrue(any(e.get("op") == "return" for e in edges))
        data = _analyze_raw(raw)
        hits = [c for c in data["candidates"] if c.get("name") == "mState"]
        self.assertTrue(hits)
        self.assertIn(2, hits[0]["values"])

    def test_compound_bitops_and_not_mask(self):
        src = """
        typedef unsigned int u32;
        struct S {
            u32 mFlags;
            void setFlag(u32 bit) { mFlags |= (1u << bit); }
            void clrFlag(u32 mask) { mFlags &= ~mask; }
            void clrBit(u32 bit) { mFlags &= ~(1u << bit); }
        };
        """
        recs, _, raw = _extract_files({"bit.cpp": src})
        uses = [r for r in recs if r.get("t") == "use"]
        edges = [r for r in recs if r.get("t") == "edge"]
        setp = [r for r in uses if r.get("op") == "bitor" and "#p0" in r.get("key", "")]
        clrp = [r for r in uses if r.get("op") == "bitand" and "#p0" in r.get("key", "")]
        self.assertTrue(setp)
        self.assertTrue(any("clrFlag" in r.get("fn", "") for r in clrp))
        self.assertTrue(any("clrBit" in r.get("fn", "") for r in clrp))
        self.assertTrue(any(e.get("op") == "bitor" and "#p0" in e.get("src", "") for e in edges))
        self.assertTrue(any(e.get("op") == "bitand" and "#p0" in e.get("src", "") for e in edges))
        data = _analyze_raw(raw)
        for needle in ("setFlag::param0", "clrFlag::param0", "clrBit::param0"):
            hits = _by_display(data, needle)
            self.assertTrue(hits)
            self.assertEqual(hits[0]["class"], "bitflags")

    def test_scoped_integer_array_element_promoted(self):
        src = """
        typedef unsigned int u32;
        struct S {
            u32 mArr[4];
            void f() { mArr[0] = 0; if (mArr[0] == 1) mArr[0] = 2; }
        };
        """
        _, _, raw = _extract_files({"arr2.cpp": src})
        data = _analyze_raw(raw)
        hits = [c for c in data["candidates"] if "mArr" in (c.get("display") or "")]
        elem = [c for c in hits if c.get("scoped")]
        self.assertEqual(len(elem), 1)
        self.assertEqual(elem[0]["kind"], "field")
        self.assertEqual(elem[0]["class"], "nominal")
        self.assertEqual(elem[0]["values"], [0, 1, 2])

    def test_single_value_not_bool_and_combined_mask_flags(self):
        src = """
        typedef unsigned char u8;
        typedef unsigned int u32;
        struct S { u8 mCount; S() { mCount = 0; } };
        struct F {
            u32 mBits;
            void f() {
                if (mBits & 0x3) mBits &= ~0x10u;
                if (mBits & 0xC0) mBits |= 0x100u;
            }
        };
        """
        _, _, raw = _extract_files({"flags2.cpp": src})
        data = _analyze_raw(raw)
        count = [c for c in data["candidates"] if c.get("name") == "mCount"]
        self.assertTrue(count)
        self.assertNotEqual(count[0]["class"], "bool_candidate")
        bits = [c for c in data["candidates"] if c.get("name") == "mBits"]
        self.assertTrue(bits)
        self.assertEqual(bits[0]["class"], "bitflags")

    def test_existing_enum_reuse_and_action_modes(self):
        src = """
        typedef unsigned char u8;
        enum Existing { EX_A = 1, EX_B = 2 };
        struct S {
            u8 mReuse;
            u8 mSmall;
            int mWide;
            void set(u8 v) { mSmall = v; }
            int getWide() { return mWide; }
            void f() {
                if (mReuse == EX_A) mReuse = EX_B;
                if (mReuse == EX_B) mReuse = EX_A;
            }
        };
        void use() {
            S s;
            s.set(1); s.set(2); s.set(3);
            s.mWide = 1; s.mWide = 2; s.mWide = 3;
            if (s.getWide() == 1) s.mWide = 2;
        }
        """
        _, _, raw = _extract_files({"reuse.cpp": src})
        data = _analyze_raw(raw)
        by_name = {c["name"]: c for c in data["candidates"]}
        self.assertEqual(by_name["mReuse"]["action_mode"], "EXISTING_ENUM_REUSE")
        self.assertTrue(by_name["mReuse"]["reuse_enums"])
        self.assertEqual(by_name["mReuse"]["reuse_enums"][0]["name"], "Existing")
        self.assertEqual(by_name["mSmall"]["action_mode"], "MODE_A_CONSTANTS_ONLY")
        self.assertEqual(by_name["mWide"]["action_mode"], "MODE_B1_ENUM_TYPE_32BIT")
        params = [c for c in data["candidates"] if c.get("kind") == "param"
                  and c["qname"].startswith("S::set::")]
        self.assertTrue(params)
        self.assertEqual(params[0]["action_mode"], "MODE_A_CONSTANTS_ONLY")

    def test_mode_b1_guards_and_wchar_exclusion(self):
        src = """
        typedef unsigned int u32;
        struct S {
            u32 mUnsigned;
            volatile u32 mVolatile;
            int mSigned;
            u32 mArr[4];
            wchar_t mWideChar;
            void f() {
                if (mUnsigned == 1) mUnsigned = 2;
                if (mUnsigned == 3) mUnsigned = 0;
                if (mVolatile == 1) mVolatile = 2;
                if (mVolatile == 3) mVolatile = 0;
                if (mSigned == 1) mSigned = 2;
                if (mSigned == 3) mSigned = 0;
                if (mArr[0] == 1) mArr[0] = 2;
                if (mArr[0] == 3) mArr[0] = 0;
                mWideChar = 1;
            }
        };
        void g() {
            int buf[4];
            if (buf[0] == 1) buf[0] = 2;
            if (buf[0] == 3) buf[0] = 0;
        }
        """
        recs, _, raw = _extract_files({"guards.cpp": src})
        by_name = {c["name"]: c for c in _analyze_raw(raw)["candidates"]}
        self.assertNotIn("mWideChar", by_name)
        self.assertEqual(by_name["mUnsigned"]["action_mode"], "MODE_A_CONSTANTS_ONLY")
        self.assertEqual(by_name["mVolatile"]["action_mode"], "MODE_A_CONSTANTS_ONLY")
        self.assertTrue(by_name["mVolatile"].get("volatile"))
        self.assertEqual(by_name["mSigned"]["action_mode"], "MODE_B1_ENUM_TYPE_32BIT")
        cands = _analyze_raw(raw)["candidates"]
        arr = [c for c in cands
               if c.get("scoped") and "mArr" in (c.get("display") or "")]
        self.assertEqual(len(arr), 1)
        self.assertEqual(arr[0]["kind"], "field")
        self.assertEqual(arr[0]["action_mode"], "MODE_A_CONSTANTS_ONLY")
        local = [c for c in cands
                 if c.get("scoped") and "buf" in (c.get("display") or "")]
        self.assertEqual(len(local), 1)
        self.assertEqual(local[0]["kind"], "local")
        self.assertEqual(local[0]["action_mode"], "MODE_A_CONSTANTS_ONLY")

    def test_existing_enum_reuse_filters_boolean_and_non_candidates(self):
        src = """
        typedef unsigned char u8;
        enum { FALSE, TRUE };
        enum Real { R_A = 3, R_B = 4 };
        struct S {
            u8 mBool;
            u8 mSingle;
            u8 mReal;
            void f() {
                if (mBool == FALSE) mBool = TRUE;
                if (mSingle == R_A) {}
                if (mReal == R_A) mReal = R_B;
                if (mReal == R_B) mReal = R_A;
            }
        };
        """
        _, _, raw = _extract_files({"reusefilter.cpp": src})
        by_name = {c["name"]: c for c in _analyze_raw(raw)["candidates"]}
        self.assertEqual(by_name["mBool"]["class"], "bool_candidate")
        self.assertEqual(by_name["mBool"]["action_mode"], "NONE")
        self.assertEqual(by_name["mSingle"]["action_mode"], "NONE")
        self.assertEqual(by_name["mReal"]["action_mode"], "EXISTING_ENUM_REUSE")
        self.assertEqual(by_name["mReal"]["reuse_enums"][0]["name"], "Real")

    def test_constset_keeps_u8_and_skips_plain_char(self):
        src = """
        typedef unsigned char u8;
        static const u8 sTable[3] = {1, 2, 4};
        static const char sText[3] = {'a', 'b', 'c'};
        """
        recs, _, _ = _extract_files({"cs.cpp": src})
        cs = [r for r in recs if r.get("t") == "constset"]
        self.assertEqual([r["name"] for r in cs], ["sTable"])
        self.assertEqual(cs[0]["values"], [1, 2, 4])

    def test_scan_cpp_and_c_scope_flags(self):
        cp = {"file": "x/foo.cp", "arguments": ["clang", "--language=c"]}
        c = {"file": "x/foo.c", "arguments": ["clang", "--language=c"]}
        self.assertTrue(enum_scan.is_cpp(cp))
        self.assertFalse(enum_scan.is_cpp(c))
        self.assertTrue(enum_scan.is_cpp(c, include_c=True))

    def test_incomplete_array_decl_emitted(self):
        recs, _, _ = _extract_files({"arr3.cpp": "typedef unsigned char u8; extern u8 gArr[];\n"})
        arr = [r for r in recs if r.get("t") == "decl" and r.get("name") == "gArr"]
        self.assertTrue(arr)
        self.assertEqual(arr[0]["kind"], "global_array")

    def test_cross_tu_call_args_reach_param_and_field(self):
        files = {
            "api.hpp": """
            typedef unsigned int u32;
            struct Foo {
                u32 mMode;
                void setMode(u32 m);
            };
            """,
            "def.cpp": """
            #include "api.hpp"
            void Foo::setMode(u32 m) { mMode = m; }
            """,
            "calls.cpp": """
            #include "api.hpp"
            void calls(Foo* f) {
                f->setMode(0);
                f->setMode(1);
                f->setMode(2);
            }
            """,
        }
        _, _, raw = _extract_files(files)
        data = _analyze_raw(raw)
        params = [c for c in data["candidates"]
                  if c.get("kind") == "param" and "setMode" in (c.get("qname") or "")]
        self.assertEqual(len(params), 1)
        self.assertEqual(set(params[0]["op_values"].get("call_arg", [])), {0, 1, 2})
        self.assertEqual(params[0]["action_mode"], "MODE_A_CONSTANTS_ONLY")
        fields = [c for c in data["candidates"] if c.get("name") == "mMode"]
        self.assertEqual(len(fields), 1)
        self.assertIn(2, fields[0]["values"])

    def test_comparison_ops_distinct(self):
        src = """
        typedef unsigned char u8;
        struct S { u8 mState; void f() { if (mState < 4 && mState == 2) mState = 1; } };
        """
        recs, _, _ = _extract_files({"cmp.cpp": src})
        ops = {r.get("op") for r in recs if r.get("t") == "use"}
        self.assertIn("lt", ops)
        self.assertIn("eq", ops)
        self.assertNotIn("cmp", ops)

    def test_array_and_scoped_decl_metadata(self):
        src = """
        typedef unsigned int u32;
        struct S { u32 mArr[4]; };
        """
        recs, _, _ = _extract_files({"arr.cpp": src})
        arr = [r for r in recs if r.get("t") == "decl" and r.get("name") == "mArr"]
        self.assertTrue(arr)
        self.assertEqual(arr[0]["kind"], "field_array")
        self.assertEqual(arr[0]["array_len"], 4)


class ReducerOnlyTests(unittest.TestCase):
    def test_return_donor_fanout_cap_and_tu_count_isolation(self):
        with tempfile.TemporaryDirectory() as td:
            root = pathlib.Path(td)
            raw = root / "raw"
            raw.mkdir()
            items = []
            def decl(usr, kind, name, qname):
                return {
                    "t": "decl", "usr": usr, "kind": kind, "name": name,
                    "qname": qname, "file": "/h.hpp", "line": 1, "col": 1,
                    "type": "u8", "canonical": "unsigned char", "width": 1,
                    "sign": "unsigned", "is_enum": False, "is_def": True,
                }
            # Huge fanout return donor (4 targets) must not propagate.
            items.append(decl("ret:huge", "return", "return", "F::return"))
            for i in range(4):
                items.append(decl(f"f:huge{i}", "field", f"mF{i}", f"C::mF{i}"))
                items.append({"t": "edge", "src": "ret:huge", "dst": f"f:huge{i}",
                              "op": "return", "file": "/h.hpp", "line": 2, "col": 1})
            items.append({"t": "use", "key": "ret:huge", "op": "eq", "value": 7,
                          "file": "/a.cpp", "line": 1, "col": 1})
            items.append({"t": "use", "key": "ret:huge", "op": "eq", "value": 8,
                          "file": "/a.cpp", "line": 2, "col": 1})
            # Dedicated 2-target donor may propagate, tagged via.
            items.append(decl("ret:small", "return", "return", "G::return"))
            for i in range(2):
                items.append(decl(f"f:small{i}", "field", f"mS{i}", f"D::mS{i}"))
                items.append({"t": "edge", "src": "ret:small", "dst": f"f:small{i}",
                              "op": "return", "file": "/h.hpp", "line": 3, "col": 1})
            items.append({"t": "use", "key": "ret:small", "op": "eq", "value": 5,
                          "file": "/b.cpp", "line": 1, "col": 1})
            items.append({"t": "use", "key": "ret:small", "op": "eq", "value": 6,
                          "file": "/b.cpp", "line": 2, "col": 1})
            (raw / "a.jsonl").write_text("\n".join(json.dumps(x) for x in items) + "\n")
            manifest = [{"tu": "/a.cpp", "slug": "a", "rc": 0, "lines": len(items)}]
            (root / "manifest.json").write_text(json.dumps(manifest))
            out = root / "analysis"
            enum_analyze.analyze(root, root / "manifest.json", out,
                                 targets_path=root / "no-targets.json")
            data = json.loads((out / "candidates.json").read_text())
            by_name = {c["name"]: c for c in data["candidates"]}
            for i in range(4):
                self.assertEqual(by_name[f"mF{i}"]["values"], [])
            for i in range(2):
                self.assertIn(5, by_name[f"mS{i}"]["values"])
                self.assertTrue(any("via" in ev for ev in by_name[f"mS{i}"]["evidence"]))

    def test_constant_clusters_and_equivalence_components(self):
        with tempfile.TemporaryDirectory() as td:
            root = pathlib.Path(td)
            raw = root / "raw"
            raw.mkdir()
            items = [
                {"t": "decl", "usr": "u:a", "kind": "field", "name": "mA",
                 "qname": "C::mA", "file": "/h.hpp", "line": 1, "col": 1,
                 "type": "u8", "canonical": "unsigned char", "width": 1,
                 "sign": "unsigned", "is_enum": False, "is_def": True},
                {"t": "decl", "usr": "u:b", "kind": "field", "name": "mB",
                 "qname": "C::mB", "file": "/h.hpp", "line": 2, "col": 1,
                 "type": "u8", "canonical": "unsigned char", "width": 1,
                 "sign": "unsigned", "is_enum": False, "is_def": True},
                {"t": "edge", "src": "u:a", "dst": "u:b", "op": "eq",
                 "file": "/x.cpp", "line": 1, "col": 1},
                {"t": "constset", "usr": "c:one", "name": "sOne", "qname": "sOne",
                 "file": "/a.cpp", "line": 1, "values": [16, 1048576, 2097152]},
                {"t": "constset", "usr": "c:two", "name": "sTwo", "qname": "sTwo",
                 "file": "/b.cpp", "line": 1, "values": [16, 1048576, 2097152]},
            ]
            (raw / "a.jsonl").write_text("\n".join(json.dumps(x) for x in items) + "\n")
            manifest = [{"tu": "/a.cpp", "slug": "a", "rc": 0, "lines": len(items)}]
            (root / "manifest.json").write_text(json.dumps(manifest))
            out = root / "analysis"
            enum_analyze.analyze(root, root / "manifest.json", out,
                                 targets_path=root / "no-targets.json")
            domains = json.loads((out / "domains.json").read_text())
            self.assertEqual(len(domains["constant_clusters"]), 1)
            cl = domains["constant_clusters"][0]
            self.assertEqual(cl["values"], [16, 1048576, 2097152])
            self.assertEqual(len(cl["members"]), 2)
            self.assertTrue(any(c["size"] == 2 for c in domains["equivalence_components"]))

    def test_targets_join_mangled_and_unmangled(self):
        from tools.coop.enum_scan import domains as enum_domains
        with tempfile.TemporaryDirectory() as td:
            p = pathlib.Path(td) / "targets.json"
            p.write_text(json.dumps({"targets": [
                {"id": "t1", "function": "Foo::bar(int)", "symbol": "bar__3FooFi",
                 "unit": "kyoshin/Foo", "status": "FULL_MATCH"},
                {"id": "t2", "function": "plain(int)", "symbol": "plain",
                 "unit": "kyoshin/P", "status": "FULL_MATCH"},
                {"id": "t3", "function": "Foo::get0()", "symbol": "get0__3FooFv",
                 "unit": "kyoshin/Foo", "status": "FULL_MATCH"},
                {"id": "t4", "function": "__fill_mem", "symbol": "__fill_mem",
                 "unit": "kyoshin/P", "status": "FULL_MATCH"},
            ]}))
            idx = enum_domains.build_target_index(p)
            entities = [
                {"qname": "Foo::bar::param0", "kind": "param"},
                {"qname": "plain::param0", "kind": "param"},
                {"qname": "Foo::get0::param0", "kind": "param"},
                {"qname": "__fill_mem::param0", "kind": "param"},
            ]
            enum_domains.join_targets(entities, idx)
            self.assertEqual(len(entities[0]["targets"]), 1)
            self.assertTrue(entities[0]["target_mangled"])
            self.assertEqual(len(entities[1]["targets"]), 1)
            self.assertFalse(entities[1]["target_mangled"])
            self.assertEqual(entities[2]["targets"], [])
            self.assertEqual(len(entities[3]["targets"]), 1)
            self.assertFalse(entities[3]["target_mangled"])

    def test_join_targets_prefers_same_source_for_source_files(self):
        from tools.coop.enum_scan import domains as enum_domains
        with tempfile.TemporaryDirectory() as td:
            p = pathlib.Path(td) / "targets.json"
            p.write_text(json.dumps({"targets": [
                {"id": "t1", "function": "TestSource(int)", "symbol": "TestSource",
                 "unit": "kyoshin/CFade", "source": "src/kyoshin/CFade.cpp",
                 "status": "FULL_MATCH"},
            ]}))
            idx = enum_domains.build_target_index(p)
            same = {"qname": "TestSource::param0", "kind": "param",
                    "file": str(ROOT / "src/kyoshin/CFade.cpp")}
            other = {"qname": "TestSource::param0", "kind": "param",
                     "file": str(ROOT / "src/kyoshin/COption.cpp")}
            enum_domains.join_targets([same, other], idx)
            self.assertEqual(len(same["targets"]), 1)
            self.assertEqual(other["targets"], [])

    def test_build_components_hubs_and_order_stability(self):
        from tools.coop.enum_scan import domains as enum_domains
        entities = {"hub": {"display": "hub"}, "a": {"display": "a"},
                    "b": {"display": "b"}}
        edges = []
        for i in range(40):
            k = f"leaf{i}"
            entities[k] = {"display": k}
            edges.append({"op": "assign", "src": "hub", "dst": k})
        edges.append({"op": "eq", "src": "a", "dst": "b"})
        c1, s1 = enum_domains.build_components(entities, edges)
        c2, s2 = enum_domains.build_components(entities, list(reversed(edges)))
        self.assertEqual(s1["excluded_hub_count"], 1)
        self.assertEqual(len(c1), 1)
        one = next(iter(c1.values()))
        self.assertEqual(sorted(one), ["a", "b"])
        self.assertEqual({k: sorted(v) for k, v in c1.items()},
                         {k: sorted(v) for k, v in c2.items()})
        self.assertEqual(s1["skipped_hub_edges"], s2["skipped_hub_edges"])

    def test_verify_blast_unit_fallbacks(self):
        from tools.coop.enum_scan import verify_blast as vb
        cases = {
            "src/kyoshin/CFade.cpp": "kyoshin/CFade",
            "libs/monolib/src/math/CAttrTransform.cpp": "monolib/src/math/CAttrTransform",
            "libs/PowerPC_EABI_Support/src/Runtime/New.cp": "PowerPC_EABI_Support/src/Runtime/New",
            "libs/RVL_SDK/src/revolution/OS/OS.c": "RVL_SDK/src/revolution/OS/OS",
        }
        for rel, expected in cases.items():
            entry = {"file": str(ROOT / rel)}
            self.assertEqual(vb.units_for_entry(entry, {}), [expected])

    def test_merge_decl_prefers_src_definition(self):
        old = {"kind": "param", "file": "/repo/include/kyoshin/x.hpp", "line": 5,
               "is_def": False, "name": "p"}
        new = {"kind": "param", "file": "/repo/src/kyoshin/x.cpp", "line": 9,
               "is_def": True, "name": "p"}
        merged = enum_analyze.merge_decl(old, new)
        self.assertEqual(merged["file"], new["file"])
        rev = enum_analyze.merge_decl(new, old)
        self.assertEqual(rev["file"], new["file"])

    def test_merge_decl_field_prefers_header_over_shadow_cpp(self):
        hdr = {"kind": "field", "file": "/repo/libs/monolib/include/x.hpp",
               "line": 20, "is_def": True, "name": "mPadType",
               "qname": "CPad::mPadType", "type": "u32"}
        shadow = {"kind": "field", "file": "/repo/src/kyoshin/cf/CfCam.cpp",
                  "line": 47, "is_def": True, "name": "mPadType",
                  "qname": "CPad::mPadType", "type": "u32"}
        self.assertEqual(enum_analyze.merge_decl(shadow, hdr)["file"], hdr["file"])
        self.assertEqual(enum_analyze.merge_decl(hdr, shadow)["file"], hdr["file"])

    def test_components_count_distinct_neighbors(self):
        from tools.coop.enum_scan import domains as enum_domains
        entities = {
            k: {"key": k, "display": k, "kind": "field"}
            for k in ("a", "b")
        }
        # Repeated edges between the same pair must not inflate degree to a hub.
        edges = [{"src": "a", "dst": "b", "op": "eq"} for _ in range(10)]
        comps, stats = enum_domains.build_components(entities, edges, max_degree=2)
        self.assertEqual(stats["excluded_hub_count"], 0)
        self.assertEqual(stats["skipped_hub_edges"], 0)
        self.assertEqual(len(comps), 1)

    def test_publish_relative_paths_and_ledger(self):
        from tools.coop.enum_scan import publish as enum_publish
        with tempfile.TemporaryDirectory() as td:
            root = pathlib.Path(td)
            a = root / "analysis"
            out = root / "out"
            a.mkdir()
            cand = {
                "key": "c:@F#v@src/kyoshin/x.cpp:1:2:id",
                "base_key": "c:@F#v@src/kyoshin/x.cpp:1:2:id",
                "class": "nominal", "tier": "T1",
                "action_mode": "MODE_A_CONSTANTS_ONLY", "abi_mode": "MODE_A_CONSTANTS_ONLY",
                "action_reason": "x", "score": 10, "kind": "local",
                "display": "F::id", "type": "int", "width": 4, "sign": "signed",
                "tu_count": 1, "alias_size": 1, "component_size": 1,
                "values": [1, 2], "ops": {"assign": 2},
                "reuse_enums": [], "targets": [],
                "file": str(ROOT / "src/kyoshin/x.cpp"), "line": 3,
            }
            cands = {"summary": {"tus": 1, "entities": 1, "buckets": {"nominal": 1}},
                     "candidates": [cand]}
            domains = {"equivalence_components": [], "constant_clusters": [],
                       "component_stats": {"excluded_hub_count": 0}}
            (a / "candidates.json").write_text(json.dumps(cands))
            (a / "domains.json").write_text(json.dumps(domains))
            ledger = root / "ledger.json"
            ledger.write_text(json.dumps({cand["key"]: {"status": "approved", "note": "ok"}}))
            res = enum_publish.publish(a, out, ledger)
            self.assertEqual(res["actionable"], 1)
            csv_text = (out / "candidates.csv").read_text()
            self.assertNotIn(str(ROOT), csv_text)
            self.assertIn("src/kyoshin/x.cpp", csv_text)
            self.assertIn("approved", csv_text)
            md = (out / "ENUM_CANDIDATES.md").read_text()
            self.assertIn("Report filter: `all candidates`", md)
            rows = [{"tier": "T1", "score": 1, "action_mode": "MODE_A_CONSTANTS_ONLY",
                     "kind": "field", "display": f"F{i}", "type": "int",
                     "values": [1, 2], "ops": {}, "file": "/x.hpp", "line": i,
                     "tu_count": 1} for i in range(3)]
            table = enum_publish.md_table(rows, limit=2)
            self.assertTrue(any("1 more row" in line for line in table))

    def test_manifest_isolation_and_header_dedupe(self):
        with tempfile.TemporaryDirectory() as td:
            root = pathlib.Path(td)
            raw = root / "raw"
            raw.mkdir()
            decl = {
                "t": "decl", "usr": "u:m", "kind": "field", "name": "mState",
                "qname": "C::mState", "file": "/x.hpp", "line": 1, "col": 1,
                "type": "u8", "canonical": "unsigned char", "width": 1,
                "sign": "unsigned", "is_enum": False, "is_def": True,
            }
            use = {
                "t": "use", "key": "u:m", "op": "eq", "value": 2,
                "value_unsigned": False, "file": "/x.cpp", "line": 10, "col": 5,
            }
            stale = dict(decl, usr="u:stale", name="stale")
            stale_use = dict(use, key="u:stale")
            for slug, items in (("a", [decl, use]), ("b", [decl, use]), ("stale", [stale, stale_use])):
                (raw / f"{slug}.jsonl").write_text("\n".join(json.dumps(x) for x in items) + "\n")
            manifest = [
                {"tu": "/a.cpp", "slug": "a", "rc": 0, "lines": 2},
                {"tu": "/b.cpp", "slug": "b", "rc": 0, "lines": 2},
            ]
            (root / "manifest.json").write_text(json.dumps(manifest))
            out = root / "analysis"
            res = enum_analyze.analyze(root, root / "manifest.json", out,
                                       targets_path=root / "no-targets.json")
            self.assertEqual(res["summary"]["tus"], 2)
            data = json.loads((out / "candidates.json").read_text())
            self.assertEqual(len(data["candidates"]), 1)
            self.assertEqual(data["candidates"][0]["name"], "mState")
            self.assertEqual(data["candidates"][0]["ops"].get("eq"), 1)
            self.assertNotIn("u:stale", [c["key"] for c in data["candidates"]])


    def test_virtual_return_stays_mode_a(self):
        src = """
        struct B {
            virtual int state(int x) {
                if (x == 1) return 1;
                if (x == 2) return 2;
                return 3;
            }
        };
        """
        _, _, raw = _extract_files({"virt.cpp": src})
        data = _analyze_raw(raw)
        ret = [c for c in data["candidates"]
               if c.get("kind") == "return" and "state" in (c.get("display") or "")]
        self.assertEqual(len(ret), 1)
        self.assertTrue(ret[0]["virtual"])
        self.assertEqual(ret[0]["action_mode"], "MODE_A_CONSTANTS_ONLY")
        self.assertIn("virtual", ret[0]["action_reason"])

    def test_header_fingerprint_invalidates_on_mtime(self):
        with tempfile.TemporaryDirectory() as td:
            root = pathlib.Path(td)
            main = root / "main.cpp"
            hdr = root / "dep.hpp"
            hdr.write_text("#define X 1\n")
            main.write_text('#include "dep.hpp"\nint f(){return X;}\n')
            entry = {
                "directory": str(root),
                "file": str(main),
                "arguments": ["clang", "-I", str(root), "-c", str(main)],
            }
            h1 = enum_scan.headers_hash(entry)
            old = hdr.stat()
            import os
            os.utime(hdr, ns=(old.st_atime_ns, old.st_mtime_ns + 1_000_000_000))
            h2 = enum_scan.headers_hash(entry)
            self.assertNotEqual(h1, h2)


if __name__ == "__main__":
    unittest.main()
