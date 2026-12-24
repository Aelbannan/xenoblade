"""Retail split tail padding in ``run.py data diff``.

A retail split's data section ends at the *next* unit's start.  The padding
bytes therefore align the next section (4- or 8-aligned), not necessarily the
current section's ``sh_addralign``.  These fixtures reproduce the
`CWorkThreadSystem` case: an 0x11-byte string in an 0x14-byte, 8-aligned split
(the next TU's string starts at a 4-aligned address).
"""

from __future__ import annotations

import struct
import tempfile
import unittest
from pathlib import Path

from tools.coop.lib.data_match import check_data_sections


def _make_data_object(path: Path, data: bytes, *, align: int,
                      section: str = ".rodata") -> Path:
    """Minimal ET_REL with one data section and no symbols/relocations."""
    names = [section, ".shstrtab"]
    shstr = b"\0"
    shname = {}
    for name in names:
        shname[name] = len(shstr)
        shstr += name.encode() + b"\0"

    body = bytearray()
    while (0x34 + len(body)) % 4:
        body.append(0)
    off_data = 0x34 + len(body)
    body.extend(data)
    while (0x34 + len(body)) % 4:
        body.append(0)
    off_shstr = 0x34 + len(body)
    body.extend(shstr)
    while (0x34 + len(body)) % 4:
        body.append(0)
    shoff = 0x34 + len(body)

    shdrs = [b"\0" * 40]
    shdrs.append(struct.pack(">IIIIIIIIII", shname[section], 1, 0, 0,
                             off_data, len(data), 0, 0, align, 0))
    shdrs.append(struct.pack(">IIIIIIIIII", shname[".shstrtab"], 3, 0, 0,
                             off_shstr, len(shstr), 0, 0, 1, 0))
    ehdr = (b"\x7fELF\x01\x02\x01" + b"\0" * 9
            + struct.pack(">HHIIIIIHHHHHH", 1, 20, 1, 0, 0, shoff, 0,
                          0x34, 0, 0, 40, len(shdrs), 2))
    path.write_bytes(ehdr + bytes(body) + b"".join(shdrs))
    return path


class LinkerTailPaddingTest(unittest.TestCase):
    def setUp(self):
        self.tmp = tempfile.TemporaryDirectory()
        self.d = Path(self.tmp.name)

    def tearDown(self):
        self.tmp.cleanup()

    def _compare(self, *, retail: bytes, decomp: bytes, align: int = 8,
                 section: str = ".rodata"):
        r = _make_data_object(self.d / "retail.o", retail, align=align,
                              section=section)
        d = _make_data_object(self.d / "decomp.o", decomp, align=align,
                              section=section)
        return check_data_sections(r, d)

    def test_four_aligned_tail_in_eight_aligned_split_is_accepted(self):
        literal = b"WorkThreadSystem\0"
        self.assertEqual(len(literal), 0x11)
        result = self._compare(retail=literal + bytes(3), decomp=literal)
        self.assertTrue(result.ok, [s.detail for s in result.sections])
        rodata = next(s for s in result.sections if s.name == ".rodata")
        self.assertIn("+ 0x3 retail link tail padding", rodata.detail)

    def test_eight_aligned_tail_is_still_accepted(self):
        literal = b"WorkThreadSystem\0"
        result = self._compare(retail=literal + bytes(7), decomp=literal)
        self.assertTrue(result.ok, [s.detail for s in result.sections])

    def test_one_byte_sdata2_tail_is_accepted(self):
        # ocThread: retail .sdata2:0x80665BC8 is "thread\0\0" (8 bytes);
        # the plain literal emits 7 bytes and the last byte is link padding.
        literal = b"thread\0"
        result = self._compare(retail=literal + b"\0", decomp=literal,
                               section=".sdata2")
        self.assertTrue(result.ok, [s.detail for s in result.sections])
        sdata2 = next(s for s in result.sections if s.name == ".sdata2")
        self.assertIn("+ 0x1 retail link tail padding", sdata2.detail)

    def test_nonzero_tail_is_data_not_padding(self):
        literal = b"WorkThreadSystem\0"
        result = self._compare(retail=literal + b"\0\x01\0", decomp=literal)
        self.assertFalse(result.ok)

    def test_tail_at_or_above_section_alignment_is_not_padding(self):
        literal = b"WorkThreadSystem\0"
        result = self._compare(retail=literal + bytes(8), decomp=literal)
        self.assertFalse(result.ok)

    def test_unaligned_retail_end_is_not_padding(self):
        literal = b"abc\0"
        result = self._compare(retail=literal + bytes(3), decomp=literal)
        self.assertFalse(result.ok)

    def test_nobits_align_4_vs_8_accepted(self):
        # MWCC emits minimum sh_addralign=8 on .bss/.sbss; dtk records 4 when
        # mwld packed the slice at 4 mod 8 (e.g. CDesktop, code_80468434).
        r = _make_data_object(self.d / "retail_sbss.o", bytes(12), align=4, section=".sbss")
        d = _make_data_object(self.d / "decomp_sbss.o", bytes(12), align=8, section=".sbss")
        result = check_data_sections(r, d)
        self.assertTrue(result.ok, [s.detail for s in result.sections])

    def test_nobits_align_32_vs_8_still_fails(self):
        # Explicit ATTRIBUTE_ALIGN(32) mismatch must still fail closed.
        r = _make_data_object(self.d / "retail_bss32.o", bytes(256), align=32, section=".bss")
        d = _make_data_object(self.d / "decomp_bss8.o", bytes(256), align=8, section=".bss")
        result = check_data_sections(r, d)
        self.assertFalse(result.ok)

    def _next_object(self, *, size: int, end: int, align: int, adjacent: bool = True,
                     follower: bool = True):
        """Compare unit ``lib/a`` (split 0x80500020..*end*) with ``lib/b`` linked behind it."""
        for folder in ("config/us", "build/us/obj/lib", "build/us/src/lib"):
            (self.d / folder).mkdir(parents=True, exist_ok=True)
        (self.d / "config/us/splits.txt").write_text(
            f"lib/a.c:\n\t.bss       start:0x80500020 end:{end:#x}\n\n"
            f"lib/b.c:\n\t.bss       start:{end if adjacent else end + 0x20:#x} end:{end + 0x100:#x}\n")
        r = _make_data_object(self.d / "build/us/obj/lib/a.o", bytes(end - 0x80500020),
                              align=8, section=".bss")
        d = _make_data_object(self.d / "build/us/src/lib/a.o", bytes(size), align=8, section=".bss")
        following = self.d / "build/us/src/lib/b.o"
        following.unlink(missing_ok=True)
        if follower:
            _make_data_object(following, bytes(0x40), align=align, section=".bss")
        return check_data_sections(r, d).ok

    def test_alignment_of_the_next_object_explains_a_longer_tail(self):
        self.assertTrue(self._next_object(size=0x24, end=0x80500060, align=32))  # hcisu_h2

    def test_next_object_must_need_exactly_that_padding(self):
        self.assertFalse(self._next_object(size=0x24, end=0x80500060, align=8))
        self.assertFalse(self._next_object(size=0x24, end=0x80500060, align=64))
        self.assertFalse(self._next_object(size=0x04, end=0x80500060, align=32))  # one step too far
        self.assertFalse(self._next_object(size=0x24, end=0x80500058, align=32))  # not 32-aligned

    def test_next_object_must_be_known(self):
        self.assertFalse(self._next_object(size=0x24, end=0x80500060, align=32, adjacent=False))
        self.assertFalse(self._next_object(size=0x24, end=0x80500060, align=32, follower=False))


if __name__ == "__main__":
    unittest.main()
