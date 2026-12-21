#!/usr/bin/env bash
# Stage the candidate inputs in a NEW FreeTunnel source tree. Run the normal
# Android/iOS builds inside it, including their artifact-integrity checks.
set -euo pipefail
root="$(cd "$(dirname "$0")/.." && pwd)"
dest="${1:?Usage: prepare-mobile-preview.sh NEW_DIRECTORY}"
mkdir "$dest"
git -C "$root" archive HEAD | tar -xf - -C "$dest"
cd "$dest"
patch -p1 --batch --forward --fuzz=0 < vendor/preview/client-series.diff
python3 - <<'PY'
import json
from pathlib import Path
import re
ref = Path("vendor/preview/client-ref.txt").read_text().strip()
if not re.fullmatch(r"[a-f0-9]{40}", ref):
    raise ValueError("Invalid preview commit")
source = Path("android/core-source.json")
pin = json.loads(source.read_text())
pin.update(version=f"0.0.0-preview.{ref[:12]}", commit=ref)
# The candidate already supplies the dependency versions we backport to stable.
included = Path("vendor/preview/already-upstream.txt").read_text().splitlines()
pin["patches"] = [p for p in pin["patches"] if Path(p).name not in included]
pin["patches"].append("vendor/preview/ipv6-hostname-routing.patch")
source.write_text(json.dumps(pin, indent=2) + "\n")
print(f"Building {pin['version']} from {ref}")
PY
