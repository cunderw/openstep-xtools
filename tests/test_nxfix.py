#!/usr/bin/env python3
"""Tests for bin/nxfix.py. Run: python3 tests/test_nxfix.py

Each case is clang assembly in, and lines that must (or must not) be in the output.
"""
import os
import subprocess
import sys
import tempfile
import unittest

NXFIX = os.path.join(os.path.dirname(os.path.abspath(__file__)), "..", "bin", "nxfix.py")


def fix(src):
    with tempfile.TemporaryDirectory() as d:
        a, b = os.path.join(d, "in.s"), os.path.join(d, "out.s")
        with open(a, "w") as f:
            f.write(src)
        subprocess.run([sys.executable, NXFIX, a, b], check=True)
        with open(b) as f:
            return [l.strip() for l in f.read().splitlines()]


class NxfixTest(unittest.TestCase):
    def test_comm_alignment_dropped(self):
        # -fcommon (nxcc-driver): the old assembler rejects the alignment operand of .comm.
        out = fix("\t.comm\t_loc,48,2\n\t.comm\t_x,4,2                 ## @x\n")
        self.assertIn(".comm _loc,48", out)
        self.assertIn(".comm _x,4", out)
        self.assertFalse(any(l.count(",") > 1 for l in out if l.startswith(".comm")))

    def test_text_alignment_uses_nop(self):
        out = fix("\t.section\t__TEXT,__text,regular,pure_instructions\n\t.p2align\t4, 0x90\n")
        self.assertIn(".align 4,0x90", out)

    def test_fildll(self):
        out = fix("\tfildll\t(%esp)\n\tfistpll\t8(%esp)\n")
        self.assertIn("fildq\t(%esp)", out)
        self.assertIn("fistpq\t8(%esp)", out)

    def test_libgcc_underscore(self):
        out = fix("\tcalll\t___udivdi3\n")
        self.assertIn("L__udivdi3$stub:", out)

    def test_external_call_stub(self):
        out = fix("_f:\n\tcalll\t_g\n\tcalll\t_f\n")
        self.assertIn("call\tL_g$stub", out)
        self.assertIn("call\t_f", out)


if __name__ == "__main__":
    unittest.main()
