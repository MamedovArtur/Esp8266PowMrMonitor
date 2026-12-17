"""Stage compressed static assets outside the source tree for PlatformIO."""
import gzip
from pathlib import Path

Import("env")

if any(target in COMMAND_LINE_TARGETS for target in ("buildfs", "uploadfs", "uploadfsota")):
    source = Path(env.subst("$PROJECT_DATA_DIR"))
    stage = Path(env.subst("$BUILD_DIR")) / "web"
    stage.mkdir(parents=True, exist_ok=True)
    for name in ("index.html", "style.css", "app.js", "history.js", "icons.woff2"):
        data = (source / name).read_bytes()
        if not name.endswith(".woff2"):
            name += ".gz"
            data = gzip.compress(data, mtime=0)
        (stage / name).write_bytes(data)
    env.Replace(PROJECT_DATA_DIR=str(stage))
