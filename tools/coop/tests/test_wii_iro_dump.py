from __future__ import annotations

import unittest

from tools.coop import wii_iro_dump as wid


def _stock_image() -> bytearray:
    size = max(va - wid.VA_TO_FILE + len(old) for va, old, _ in wid.PATCHES) + 16
    buf = bytearray(size)
    for va, old, _ in wid.PATCHES:
        off = va - wid.VA_TO_FILE
        buf[off : off + len(old)] = old
    return buf


class PatchTests(unittest.TestCase):
    def test_patches_flip_listing_and_dump_gates(self):
        out = wid.patch_compiler_bytes(bytes(_stock_image()))
        for va, _, new in wid.PATCHES:
            off = va - wid.VA_TO_FILE
            self.assertEqual(out[off : off + len(new)], new)

    def test_patch_is_idempotent(self):
        once = wid.patch_compiler_bytes(bytes(_stock_image()))
        self.assertEqual(wid.patch_compiler_bytes(once), once)

    def test_unexpected_bytes_refuse(self):
        buf = _stock_image()
        va = wid.PATCHES[1][0]
        buf[va - wid.VA_TO_FILE] = 0x90
        with self.assertRaises(SystemExit):
            wid.patch_compiler_bytes(bytes(buf))


class NinjaTests(unittest.TestCase):
    NINJA = (
        "build build/us/src/kyoshin/A.o: mwcc_sjis $\n"
        "    src/kyoshin/A.cpp | build/compilers $\n"
        "    build/tools/wibo\n"
        "  mw_version = Wii/1.1\n"
        "  cflags = -O4,p -pragma \"cats off\" $\n"
        "      -i src/\n"
        "build build/us/src/kyoshin/B.o: mwcc src/kyoshin/B.cpp\n"
        "  mw_version = GC/3.0a5.2\n"
    )

    def test_block_by_source(self):
        obj, block = wid.ninja_build_block(self.NINJA, "src/kyoshin/A.cpp")
        self.assertEqual(obj, "build/us/src/kyoshin/A.o")
        self.assertEqual(block["mw_version"], "Wii/1.1")
        self.assertEqual(block["cflags"], '-O4,p -pragma "cats off" -i src/')

    def test_missing_source_exits(self):
        with self.assertRaises(SystemExit):
            wid.ninja_build_block(self.NINJA, "src/kyoshin/C.cpp")


if __name__ == "__main__":
    unittest.main()
