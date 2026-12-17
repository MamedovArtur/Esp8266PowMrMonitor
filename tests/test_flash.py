"""Exercise the USB installer with temporary images and a simulated esptool."""
from contextlib import redirect_stdout
from io import StringIO
from pathlib import Path
import subprocess
import sys
import tempfile
import unittest
from unittest.mock import patch

sys.path.insert(0, str(Path(__file__).resolve().parents[1] / "scripts"))
import flash


class InstallerTest(unittest.TestCase):
    def setUp(self):
        space = tempfile.TemporaryDirectory()
        self.addCleanup(space.cleanup)
        root = Path(space.name)
        self.app = root / "monitor.bin"
        self.fs = root / "littlefs.bin"
        self.app.write_bytes(b"\xe9test")
        self.fs.write_bytes(bytes(1024000))
        manifest = root / "SHA256SUMS"
        manifest.write_text("".join(f"{flash.digest(p)}  {p.name}\n"
                                    for p in (self.app, self.fs)), encoding="ascii")
        self.backups = root / "backups"
        self.calls = []
        self.size = "4MB"
        self.backup_size = 4194304
        # Keep the real PlatformIO configuration available for locating esptool.
        self.config = flash.ROOT / "platformio.ini"
        (root / "platformio.ini").write_bytes(self.config.read_bytes())
        for mock in (patch.multiple(flash, ROOT=root, ARTIFACTS=root, MANIFEST=manifest),
                     patch.object(subprocess, "run", side_effect=self.run_tool)):
            mock.start()
            self.addCleanup(mock.stop)

    def run_tool(self, command, **kwargs):
        start = command.index("--after") + 2
        operation, *args = command[start:]
        self.calls.append((operation, args, command[start - 1]))
        if operation == "read_flash":
            Path(args[-1]).write_bytes(bytes(self.backup_size))
        return subprocess.CompletedProcess(command, 0, f"Detected flash size: {self.size}\n")

    def invoke(self, *options, answer="INSTALL"):
        with patch.object(sys, "argv", ["flash", "--port", "COM4", *options]), \
                patch("builtins.input", return_value=answer), redirect_stdout(StringIO()):
            flash.main()

    def test_update_writes_only_application(self):
        self.invoke()
        pair = ["0x0", str(self.app)]
        self.assertEqual(self.calls, [("flash_id", [], "no_reset"),
                                      ("write_flash", pair, "no_reset"),
                                      ("verify_flash", pair, "hard_reset")])

    def test_install_verifies_full_backup_before_replacing_filesystem(self):
        self.invoke("--install")
        self.assertEqual([c[0] for c in self.calls],
                         ["flash_id", "read_flash", "verify_flash", "write_flash", "verify_flash"])
        partial = self.calls[1][1][-1]
        self.assertEqual(self.calls[1][1], ["0x0", "0x400000", partial])
        self.assertEqual(self.calls[2][1], ["0x0", partial])
        self.assertEqual(Path(partial).with_suffix(".bin").stat().st_size, 4194304)
        images = ["0x0", str(self.app), "0x300000", str(self.fs)]
        self.assertEqual(self.calls[3][1], images)
        self.assertEqual(self.calls[4][1], images)

    def test_truncated_backup_stops_update(self):
        self.backup_size = 1024
        with self.assertRaisesRegex(ValueError, "Incomplete"):
            self.invoke("--backup")
        self.assertEqual([c[0] for c in self.calls], ["flash_id", "read_flash"])
        self.assertFalse(list(self.backups.glob("*.bin")))

    def test_unsupported_flash_stops_install(self):
        self.size = "2MB"
        with self.assertRaisesRegex(ValueError, "4 MiB"):
            self.invoke("--install")
        self.assertEqual([c[0] for c in self.calls], ["flash_id"])

    def test_install_requires_confirmation(self):
        with self.assertRaisesRegex(ValueError, "cancelled"):
            self.invoke("--install", answer="")
        self.assertFalse(self.calls)

    def test_modified_filesystem_stops_install(self):
        self.fs.write_bytes(b"modified")
        with self.assertRaisesRegex(ValueError, "SHA-256"):
            self.invoke("--install")
        self.assertFalse(self.calls)

    def test_dry_run_never_opens_port(self):
        self.invoke("--install", "--dry-run")
        self.assertFalse(self.calls)


if __name__ == "__main__":
    unittest.main()
