"""Build the ESP8266 applications and the common LittleFS image."""
import argparse
import hashlib
from pathlib import Path
import shutil
import subprocess
import sys

ROOT = Path(__file__).resolve().parents[1]
ARTIFACTS = ROOT / "artifacts"
PROFILES = ("monitor", "diagnostic", "simulation")
MANIFEST = ARTIFACTS / "SHA256SUMS"


def digest(path):
    return hashlib.sha256(path.read_bytes()).hexdigest()


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.parse_args()
    command = [sys.executable, "-m", "platformio", "run"]
    from platformio.project.config import ProjectConfig

    build_dir = Path(ProjectConfig.get_instance(str(ROOT / "platformio.ini")).get(
        "platformio", "build_dir"))
    ARTIFACTS.mkdir(exist_ok=True)
    MANIFEST.unlink(missing_ok=True)
    subprocess.run(command + [arg for p in PROFILES for arg in ("-e", p)],
                   cwd=ROOT, check=True)
    subprocess.run(command + ["-e", "monitor", "-t", "buildfs"], cwd=ROOT, check=True)
    images = {p + ".bin": build_dir / p / "firmware.bin" for p in PROFILES}
    images["littlefs.bin"] = build_dir / "monitor" / "littlefs.bin"
    sums = []
    for name, source in images.items():
        target = ARTIFACTS / name
        shutil.copyfile(source, target)
        sums.append(f"{digest(target)}  {name}\n")
    MANIFEST.write_text("".join(sums), encoding="ascii")
    print(f"Built {len(sums)} images in {ARTIFACTS}")


if __name__ == "__main__":
    try:
        main()
    except (ImportError, OSError, subprocess.CalledProcessError) as error:
        sys.exit(f"Build failed: {error}")
