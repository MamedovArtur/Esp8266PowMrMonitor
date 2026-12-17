"""Upload an application image with the PlatformIO core's authenticated uploader."""
import argparse
import getpass
import os
from pathlib import Path
import runpy

parser = argparse.ArgumentParser()
parser.add_argument("device", help="LAN or VPN address of this monitor")
parser.add_argument("firmware", type=Path)
parser.add_argument("--host", default="0.0.0.0", help="local address for TCP callback")
args = parser.parse_args()
with args.firmware.open("rb") as image:
    if image.read(1) != b"\xe9":
        parser.error("expected an ESP8266 application image")
core = Path(os.environ.get("PLATFORMIO_CORE_DIR", Path.home() / ".platformio"))
uploader = runpy.run_path(str(core / "packages/framework-arduinoespressif8266/tools/espota.py"))
raise SystemExit(uploader["serve"](args.device, args.host, 8266, 18266,
                                  getpass.getpass("OTA password: "), str(args.firmware)))
