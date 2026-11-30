"""Exercise the generators' output policy with isolated fixture paths."""
from pathlib import Path
import subprocess
import sys
import tempfile
import unittest
from unittest.mock import patch

sys.path.insert(0, str(Path(__file__).resolve().parents[1]))
import header_output


class HeaderOutputTests(unittest.TestCase):
    def setUp(self):
        self.directory = tempfile.TemporaryDirectory()
        self.addCleanup(self.directory.cleanup)
        self.native = Path(self.directory.name) / "native"
        self.staging = Path(self.directory.name) / "staging"
        self.native.mkdir()
        self.patch = patch.object(header_output, "NATIVE", self.native)
        self.patch.start()
        self.addCleanup(self.patch.stop)
        self.target = self.native / "guard.hpp"
        self.target.write_text("maintained guard\n", encoding="utf8")

    def writer(self, destination=None, *flags):
        args = ["--output-dir", str(destination)] if destination is not None else []
        return header_output.HeaderOutput(self.staging, [*args, *flags])

    def test_changed_header_refused_without_modifying_bytes(self):
        before = self.target.read_bytes()
        writer = self.writer(self.native)
        writer.add(self.target.name, "lost guard\n")
        with self.assertRaisesRegex(SystemExit, "guard.hpp.*--overwrite-maintained"):
            writer.commit()
        self.assertEqual(self.target.read_bytes(), before)

    def test_changed_include_refused_too(self):
        target = self.native / "utility_warps_0.inc"
        target.write_text("maintained rooms\n", encoding="utf8")
        writer = self.writer(self.native)
        writer.add(target.name, "lost rooms\n")
        with self.assertRaises(SystemExit):
            writer.commit()
        self.assertEqual(target.read_text(), "maintained rooms\n")

    def test_identical_content_keeps_existing_bytes_and_timestamp(self):
        self.target.write_bytes(b"same\r\n")
        before = self.target.stat().st_mtime_ns
        writer = self.writer(self.native)
        writer.add(self.target.name, "same\n")
        writer.commit()
        self.assertEqual(self.target.read_bytes(), b"same\r\n")
        self.assertEqual(self.target.stat().st_mtime_ns, before)

    def test_explicit_override_allows_changed_header(self):
        writer = self.writer(None, "--overwrite-maintained")
        writer.add(self.target.name, "replacement\n")
        writer.commit()
        self.assertEqual(self.target.read_text(), "replacement\n")

    def test_default_output_is_staged(self):
        writer = self.writer()
        writer.add(self.target.name, "candidate\n")
        writer.add("new.hpp", "new\n")
        writer.commit()
        self.assertEqual(self.target.read_text(), "maintained guard\n")
        self.assertFalse((self.native / "new.hpp").exists())
        self.assertEqual((self.staging / self.target.name).read_text(), "candidate\n")
        self.assertEqual((self.staging / "new.hpp").read_text(), "new\n")

    def test_other_output_directory_can_overwrite_its_own_copy(self):
        output = Path(self.directory.name) / "other"
        for content in ["first\n", "second\n"]:
            writer = self.writer(output)
            writer.add(self.target.name, content)
            writer.commit()
        self.assertEqual((output / self.target.name).read_text(), "second\n")
        self.assertEqual(self.target.read_text(), "maintained guard\n")

    def test_explicit_native_directory_still_protected(self):
        writer = self.writer(self.native / ".." / "native")
        writer.add("new.hpp", "candidate\n")
        with self.assertRaises(SystemExit):
            writer.commit()
        self.assertFalse((self.native / "new.hpp").exists())

    def test_later_preflight_failure_leaves_earlier_output_unchanged(self):
        second = self.staging / "existing.inc"
        second.mkdir(parents=True)
        writer = self.writer()
        writer.add("first.hpp", "candidate\n")
        writer.add(second.name, "candidate\n")
        with self.assertRaises(OSError):
            writer.commit()
        self.assertFalse((self.staging / "first.hpp").exists())

    def test_process_exit_codes(self):
        source = str(Path(header_output.__file__).parent)
        code = ("import sys; from pathlib import Path; "
                f"sys.path.insert(0, {source!r}); import header_output as h; "
                f"h.NATIVE=Path({str(self.native)!r}); "
                f"w=h.HeaderOutput(Path({str(self.staging)!r}), sys.argv[1:]); "
                "w.add('guard.hpp', 'replacement\\n'); w.commit()")
        args = [sys.executable, "-B", "-c", code, "--output-dir", str(self.native)]
        refused = subprocess.run(args, capture_output=True, text=True)
        self.assertEqual(refused.returncode, 1)
        self.assertIn(str(self.target), refused.stderr)
        allowed = subprocess.run([*args, "--overwrite-maintained"],
                                 capture_output=True, text=True)
        self.assertEqual(allowed.returncode, 0, allowed.stderr)


if __name__ == "__main__":
    unittest.main()
