#!/usr/bin/env python3
"""Tests for bin/nxcc-driver and bin/nxar on the Mac. Run: python3 tests/test_nxcc_driver.py
They need the sysroot (NXSYSROOT, default <repo>/sysroot) and clang. They do not use the guest.
"""
import os
import subprocess
import tempfile
import unittest

BIN = os.path.join(os.path.dirname(os.path.abspath(__file__)), "..", "bin")
DRIVER = os.path.join(BIN, "nxcc-driver")
SYSROOT = os.environ.get("NXSYSROOT", os.path.join(BIN, "..", "sysroot"))
ASM = "# nxcc-driver asm"
STUB = "# nxcc-driver link stub"


@unittest.skipUnless(os.path.isdir(SYSROOT), "no sysroot")
class DriverTest(unittest.TestCase):
    def setUp(self):
        self.tmp = tempfile.TemporaryDirectory()
        self.d = self.tmp.name
        for name, body in (("a.c", "#include <stdio.h>\nint a(void) { return puts(\"a\"); }\n"),
                           ("b.c", "int a(void);\nint main(void) { return a(); }\n")):
            with open(os.path.join(self.d, name), "w") as f:
                f.write(body)

    def tearDown(self):
        self.tmp.cleanup()

    def run_tool(self, *args, tool=DRIVER):
        return subprocess.run([tool] + list(args), cwd=self.d, capture_output=True, text=True)

    def head(self, name, n=2):
        with open(os.path.join(self.d, name)) as f:
            return [f.readline().rstrip("\n") for _ in range(n)]

    def test_compile_without_o(self):
        r = self.run_tool("-g", "-O2", "-c", "a.c", "b.c")
        self.assertEqual(r.returncode, 0, r.stderr)
        self.assertEqual(self.head("a.o")[0], ASM)
        self.assertEqual(self.head("b.o")[0], ASM)

    def test_compile_with_o(self):
        r = self.run_tool("-c", "a.c", "-o", "x.o")
        self.assertEqual(r.returncode, 0, r.stderr)
        self.assertEqual(self.head("x.o")[0], ASM)

    def test_link_writes_stub(self):
        self.run_tool("-c", "a.c")
        r = self.run_tool("-o", "prog", "b.c", "a.o", "-lm")
        self.assertEqual(r.returncode, 0, r.stderr)
        self.assertEqual(self.head("prog")[1], STUB)
        self.assertEqual(self.head("b.o")[0], ASM)  # compile and link in one command
        self.assertNotEqual(subprocess.run([os.path.join(self.d, "prog")],
                                           capture_output=True).returncode, 0)

    def test_preprocess_passes_through(self):
        r = self.run_tool("-E", "a.c")
        self.assertEqual(r.returncode, 0, r.stderr)
        self.assertIn("int a(void)", r.stdout)

    def test_guest_macros(self):
        r = self.run_tool("-E", "-dM", "a.c")
        self.assertIn("#define __GNUC__ 2", r.stdout)
        self.assertNotIn("#define _POSIX_SOURCE", r.stdout)

    def test_nxar_stub(self):
        r = self.run_tool("cru", "libx.a", "a.o", tool=os.path.join(BIN, "nxar"))
        self.assertEqual(r.returncode, 0, r.stderr)
        self.assertEqual(self.head("libx.a")[0], "!<nxar stub>")


if __name__ == "__main__":
    unittest.main()
