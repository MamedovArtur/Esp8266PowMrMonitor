"""Local browser preview backed by the firmware's C++ scenario generator."""
from collections import deque
from http.server import BaseHTTPRequestHandler, HTTPServer
from pathlib import Path
from tempfile import TemporaryDirectory
from urllib.parse import parse_qs, urlsplit
from datetime import datetime, timezone
from zoneinfo import ZoneInfo
import argparse
import base64
import json
import re
import subprocess
import time

ROOT = Path(__file__).resolve().parents[1]
# Keep empty slots so saved profile IDs stay aligned with the firmware.
PROFILES = re.findall(r'"([^"]*)"', (ROOT / "src/InverterProfile.h").read_text().split("names[] = {")[1].split("};")[0])
FALLBACK = [3, 4, 6, 8, 9, 11, 12, *range(14, len(PROFILES))]
FIELDS = "load_w battery_v battery_a_calc soc charge_w_calc grid_present_calc inverter_c grid_v pv_w".split()


class Preview(BaseHTTPRequestHandler):
    def reply(self, body, mime, status=200):
        self.send_response(status)
        self.send_header("Content-Type", mime)
        self.send_header("Content-Length", str(len(body)))
        self.end_headers()
        self.wfile.write(body)

    def do_GET(self):
        app = self.server
        now = int(time.monotonic() - app.started)
        if self.path == "/api/state":
            data = subprocess.check_output([app.generator, str(app.scene), str(now)])
            if not app.samples or now - app.samples[-1][0] >= 60:
                metrics = json.loads(data)["metrics"]
                app.samples.append([now] + [metrics[k] for k in FIELDS])
            state = json.loads(data)
            state.update(profile=app.profile, identified=False,
                         model="Simulation" if app.scene else PROFILES[app.profile or 1])
            state.update(unix=int(time.time()), last_sync=app.epoch, time_source="browser")
            self.reply(json.dumps(state).encode(), "application/json")
        elif urlsplit(self.path).path in ("/api/history", "/history.csv"):
            query = parse_qs(urlsplit(self.path).query)
            start = int(query.get("from", [0])[0])
            end = int(query.get("to", [2**32-1])[0])
            records = [r for r in app.samples if start <= app.epoch+r[0] <= end]
            if urlsplit(self.path).path == "/api/history":
                fields = query.get("fields", [",".join(FIELDS)])[0].split(",")
                daily = query.get("daily") == ["1"]
                rows = [["unix_timestamp", "minutes"] + [k+s for k in fields for s in ("_sum" if daily else "","_low","_high","_count")]]
                groups = {}
                for record in records:
                    stamp = app.epoch + record[0] - int(daily)
                    key = datetime.fromtimestamp(stamp, ZoneInfo("Europe/Kyiv")).date() if daily else stamp
                    groups.setdefault(key, []).append(record)
                for group in groups.values():
                    row = [app.epoch + group[0][0] - int(daily), len(group)]
                    for k in fields:
                        values = [r[1+FIELDS.index(k)] for r in group] if k in FIELDS else []
                        valid = [v for v in values if v is not None]
                        row.extend([sum(valid), min(valid), max(valid), len(valid)] if valid else [None,None,None,0])
                    rows.append(row)
            else:
                rows = [["unix_timestamp","utc","local","uptime_s",*FIELDS]]
                for record in records:
                    stamp = app.epoch+record[0]
                    dt = datetime.fromtimestamp(stamp,timezone.utc)
                    rows.append([stamp,dt.isoformat(),dt.astimezone(ZoneInfo("Europe/Kyiv")).isoformat(),*record])
            csv = "".join(",".join("" if v is None else str(v) for v in row) + "\n" for row in rows)
            self.reply(csv.encode(), "text/csv")
        elif self.path == "/api/inverter":
            self.reply(b'{"fresh":false,"writable":false,"status":"idle","settings":[]}', "application/json")
        elif self.path == "/api/diagnostics":
            self.reply(json.dumps(dict(build="simulation" if app.scene else "monitor", uart="off", uptime_s=now)).encode(), "application/json")
        elif self.path == "/api/config":
            config = dict(pairing=app.pairing, passwordSet=bool(app.password))
            if app.pairing:
                config["secondsLeft"] = max(0, 300 - now)
            else:
                config.update(profiles=PROFILES, writeProfiles=[2, 5, 7, 13], allowUnverified=app.allow_unverified,
                              experimentalFrom=14, espHomeProfiles=FALLBACK, profile=app.profile, swapPower=app.swap_power, hostname="localhost", poll=0, simulationMode=app.scene)
            self.reply(json.dumps(config).encode(), "application/json")
        elif self.path == "/api/networks":
            self.reply(b'{"ssids":[],"pending":false}', "application/json")
        elif self.path in ("/", "/index.html", "/app.js", "/history.js", "/style.css", "/icons.woff2"):
            name = self.path.lstrip("/") or "index.html"
            mime = {"html":"text/html; charset=utf-8","js":"application/javascript","css":"text/css","woff2":"font/woff2"}[name.split(".")[-1]]
            self.reply((ROOT / "data" / name).read_bytes(), mime)
        else:
            self.send_error(404)

    def do_POST(self):
        app = self.server
        size = int(self.headers.get("Content-Length", 0))
        if not 0 < size <= 1024 or self.headers.get("X-PowMR") != "1":
            self.send_error(403)
            return
        fields = parse_qs(self.rfile.read(size))
        if app.pairing:
            if self.path != "/api/pair" or time.monotonic() - app.started >= 300:
                self.send_error(403)
                return
            password = fields.get(b"admin", [b""])[0]
            if not fields.get(b"ssid") or not 8 <= len(password) <= 32 or password == b"00000000":
                self.send_error(400)
                return
            app.password = password
            app.pairing = False
            self.reply(b"{}", "application/json")
            return
        if self.path != "/api/time" or b"sync" in fields:
            expected = "Basic " + base64.b64encode(b":" + app.password).decode()
            if self.headers.get("Authorization") != expected:
                self.send_error(401)
                return
        if self.path == "/api/time":
            n=int(time.time())
            self.reply(json.dumps(dict(unix=n,last_sync=n,time_source="browser")).encode(), "application/json")
            return
        if self.path != "/api/config":
            self.send_error(405)
            return
        if set(fields) == {b"admin"}:
            password = fields[b"admin"][0]
            if not 8 <= len(password) <= 32 or password == b"00000000":
                self.send_error(400)
                return
            app.password = password
            self.reply(b"{}", "application/json")
            return
        if b"profile" in fields and set(fields) <= {b"profile", b"swapPower", b"allowUnverified"}:
            if fields[b"profile"] not in [[str(i).encode()] for i, name in enumerate(PROFILES) if name]:
                self.send_error(400)
                return
            selected = int(fields[b"profile"][0])
            allow = app.allow_unverified if selected == app.profile else False
            if b"allowUnverified" in fields:
                value = fields[b"allowUnverified"]
                if value not in ([b"0"], [b"1"]) or (value == [b"1"] and selected not in FALLBACK):
                    self.send_error(400)
                    return
                allow = value == [b"1"]
            if b"swapPower" in fields:
                if fields[b"swapPower"] not in ([b"0"], [b"1"]):
                    self.send_error(400)
                    return
                app.swap_power = int(fields[b"swapPower"][0])
            app.profile = selected
            app.allow_unverified = allow
            self.reply(b"{}", "application/json")
            return
        if set(fields) != {b"simulationMode"}:
            self.send_error(405)
            return
        ids = fields[b"simulationMode"]
        if len(ids) != 1 or ids[0] not in [str(i).encode() for i in range(4)]:
            self.send_error(400)
            return
        self.server.scene = int(ids[0])
        self.server.samples.clear()
        self.reply(b"{}", "application/json")


if __name__ == "__main__":
    parser = argparse.ArgumentParser()
    parser.add_argument("--pair", action="store_true", help="start with the pairing form")
    args = parser.parse_args()
    with TemporaryDirectory() as temp, HTTPServer(("127.0.0.1", 8787), Preview) as server:
        server.generator = str(Path(temp) / "snapshot")
        subprocess.run(["g++","-std=c++17",str(ROOT/"tools/sim_snapshot.cpp"),"-o",server.generator],check=True)
        server.pairing = args.pair
        server.password = b"" if args.pair else b"demo-only"
        server.profile = 0
        server.allow_unverified = False
        server.swap_power = 0
        server.scene = 0
        server.samples = deque(maxlen=120)
        server.epoch=int(time.time())
        server.started = time.monotonic()
        print("PowMR simulation: http://127.0.0.1:8787", flush=True)
        server.serve_forever()
