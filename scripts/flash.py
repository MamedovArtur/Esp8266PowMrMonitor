"""Install or update a 4 MiB ESP8266 via USB using PlatformIO's esptool."""
import argparse
from datetime import datetime, timezone
from pathlib import Path
import subprocess
import sys
import tempfile

from build import ARTIFACTS, MANIFEST, PROFILES, ROOT, digest

FLASH_BYTES = 0x400000
FS_BYTES = 0xFA000
FS_OFFSET = "0x300000"


def images(profile, install):
    if not MANIFEST.is_file():
        raise ValueError("Missing artifacts/SHA256SUMS. Run build first.")
    sums = {}
    for line in MANIFEST.read_text(encoding="ascii").splitlines():
        checksum, name = line.split()
        sums[name] = checksum
    files = [("0x0", ARTIFACTS / (profile + ".bin"))]
    if install:
        files.append((FS_OFFSET, ARTIFACTS / "littlefs.bin"))
    for offset, path in files:
        if digest(path) != sums.get(path.name):
            raise ValueError(f"SHA-256 mismatch for {path.name}. Rebuild before flashing.")
        if offset == FS_OFFSET:
            if path.stat().st_size != FS_BYTES:
                raise ValueError("Unexpected LittleFS size.")
        elif not (0 < path.stat().st_size <= 1044464 and path.read_bytes()[0] == 0xE9):
            raise ValueError("Invalid ESP8266 application image.")
        print(f"{offset}  {path.name}  {path.stat().st_size} bytes")
    return [str(item) for pair in files for item in pair]


def esptool(port, baud, action, *args, reset=False):
    from platformio.project.config import ProjectConfig

    config = ProjectConfig.get_instance(str(ROOT / "platformio.ini"))
    tool = Path(config.get("platformio", "packages_dir")) / "tool-esptoolpy" / "esptool.py"
    if not tool.is_file():
        raise ValueError("PlatformIO's esptool is missing. Run build first.")
    cmd = [sys.executable, str(tool), "--chip", "esp8266", "--port", port,
           "--baud", str(baud), "--after", "hard_reset" if reset else "no_reset",
           action, *args]
    if action == "flash_id":
        result = subprocess.run(cmd, stdout=subprocess.PIPE, text=True)
        print(result.stdout, end="")
        result.check_returncode()
        if "Detected flash size: 4MB" not in result.stdout.splitlines():
            raise ValueError("Expected 4 MiB flash. No data written.")
    else:
        subprocess.run(cmd, check=True)


def backup(port, baud):
    folder = ROOT / "backups"
    folder.mkdir(mode=0o700, exist_ok=True)
    stamp = datetime.now(timezone.utc).strftime("%Y%m%dT%H%M%SZ")
    with tempfile.NamedTemporaryFile(dir=folder, prefix=stamp + "-", suffix=".partial",
                                     delete=False) as handle:
        path = Path(handle.name)
    esptool(port, baud, "read_flash", "0x0", hex(FLASH_BYTES), str(path))
    if path.stat().st_size != FLASH_BYTES:
        raise ValueError("Incomplete flash backup. No data written.")
    esptool(port, baud, "verify_flash", "0x0", str(path))
    saved = path.with_suffix(".bin")
    path.rename(saved)
    print(f"Verified backup: {saved}")


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    target = parser.add_mutually_exclusive_group(required=True)
    target.add_argument("--list", action="store_true", help="list serial ports and exit")
    target.add_argument("--port", help="serial port, e.g. /dev/ttyUSB0 or COM4")
    parser.add_argument("--profile", choices=PROFILES, default="monitor")
    parser.add_argument("--baud", type=int, choices=(115200, 230400, 460800),
                        default=460800, help="USB speed (default: 460800)")
    parser.add_argument("--install", action="store_true",
                        help="also replace LittleFS after a full backup (erases history)")
    parser.add_argument("--backup", action="store_true",
                        help="back up the entire flash before updating the application")
    parser.add_argument("--dry-run", action="store_true",
                        help="validate and list images without opening the serial port")
    args = parser.parse_args()
    if args.list:
        if args.install or args.backup or args.dry_run:
            parser.error("--list cannot be combined with flashing options")
        subprocess.run([sys.executable, "-m", "serial.tools.list_ports", "-v"], check=True)
        return
    if not args.port.strip():
        parser.error("--port must not be empty")
    print(f"Port: {args.port} at {args.baud} baud")
    files = images(args.profile, args.install)
    if args.dry_run:
        print("Dry run. Serial port not opened.")
        return
    if args.install:
        print("WARNING: replacing LittleFS deletes history and energy counters.")
        if input("Type INSTALL to back up and replace the filesystem: ") != "INSTALL":
            raise ValueError("Installation cancelled. No data written.")
    esptool(args.port, args.baud, "flash_id")
    if args.install or args.backup:
        backup(args.port, args.baud)
    esptool(args.port, args.baud, "write_flash", *files)
    esptool(args.port, args.baud, "verify_flash", *files, reset=True)
    print("Flash verified. Board restarted.")


if __name__ == "__main__":
    try:
        main()
    except (ImportError, OSError, ValueError, EOFError, subprocess.CalledProcessError) as error:
        sys.exit(f"Flash failed: {error}")
