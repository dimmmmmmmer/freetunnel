"""Apply the preview series to a new checkout of the pinned TrustTunnelClient."""
import argparse
import json
from pathlib import Path
import shutil
import subprocess
import tempfile


ROOT = Path(__file__).resolve().parents[1]
PREVIEW = ROOT / "vendor/preview"


def apply_patch(checkout, patch):
    with patch.open("rb") as source:
        subprocess.run(["patch", "-p1", "--no-backup-if-mismatch", "--batch", "--forward", "--fuzz=0"],
                       cwd=checkout, stdin=source, check=True)


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("platform", choices=["desktop", "android", "ios"])
    parser.add_argument("source", type=Path, help="Local Git repository containing the preview commit")
    parser.add_argument("destination", type=Path, help="New directory for the patched checkout")
    args = parser.parse_args()
    commit = (PREVIEW / "client-ref.txt").read_text().strip()
    destination = args.destination.resolve()
    if destination.exists():
        parser.error("destination must be a new directory")
    with tempfile.TemporaryDirectory(dir=destination.parent) as temp:
        staging = Path(temp)
        tree = staging / "checkout"
        subprocess.run(["git", "clone", "--quiet", "--no-checkout", "--no-hardlinks",
                        str(args.source.resolve()), str(tree)], check=True)
        subprocess.run(["git", "-c", "advice.detachedHead=false", "checkout", "--quiet",
                        "--detach", commit], cwd=tree, check=True)
        patches = staging / "vendor/trusttunnel"
        patches.mkdir(parents=True)
        for patch in (ROOT / "vendor/trusttunnel").glob("*.patch"):
            shutil.copyfile(patch, patches / patch.name)
        counters = staging / "ios/patches/packet-counters.patch"
        counters.parent.mkdir(parents=True)
        shutil.copyfile(ROOT / "ios/patches/packet-counters.patch", counters)
        recipe = staging / "scripts/export-patched-boringssl.sh"
        recipe.parent.mkdir()
        shutil.copyfile(ROOT / "scripts/export-patched-boringssl.sh", recipe)
        apply_patch(staging, PREVIEW / "client-series.diff")
        if args.platform == "desktop":
            series = sorted(patches.glob("*.patch"))
        else:
            manifest = json.loads((ROOT / "android/core-source.json").read_text())
            series = [staging / path for path in manifest["patches"]]
            if args.platform == "ios":
                series.append(counters)
        series.append(PREVIEW / "ipv6-hostname-routing.patch")
        for patch in series:
            print(f"Applying {patch.name}", flush=True)
            apply_patch(tree, patch)
        recipe.rename(tree / "scripts/export-freetunnel-boringssl.sh")
        tree.rename(destination)


if __name__ == "__main__":
    main()
