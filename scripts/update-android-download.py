"""Set the Android version and direct download URL together, or verify both in CI."""
import argparse
from pathlib import Path
import re

ROOT = Path(__file__).resolve().parents[1]
GRADLE = ROOT / "android/app/build.gradle"
README = ROOT / "README.md"
DOWNLOAD = "https://github.com/dimmmmmmmer/freetunnel/releases/download/android-"


def checked_version(value):
    if not re.fullmatch(r"[1-9][0-9]{0,5}(?:\.(?:0|[1-9][0-9]?)){2}", value) or int(value.split('.')[0]) > 209999:
        raise argparse.ArgumentTypeError("Expected X.Y.Z with 1 <= X <= 209999 and 0 <= Y,Z <= 99")
    return value


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("version", nargs="?", type=checked_version)
    parser.add_argument("--check", action="store_true")
    args = parser.parse_args()
    if args.check == bool(args.version):
        parser.error("Pass either --check or a new version")
    gradle = GRADLE.read_text(encoding="utf-8")
    readme = README.read_text(encoding="utf-8")
    matches = re.findall(r"^def appVersion = '([^']+)'$", gradle, re.MULTILINE)
    if len(matches) != 1:
        parser.error("Expected one appVersion in android/app/build.gradle")
    version = args.version or matches[0]
    link = f"[Download APK]({DOWNLOAD}{version}/freetunnel-android-{version}.apk)"
    updated, count = re.subn(r"\[Download APK\]\([^)]+\)", link, readme)
    if count != 1:
        parser.error("Expected one Download APK link in README.md")
    if args.check:
        if updated != readme:
            parser.error(f"Stale APK link. Run python3 scripts/update-android-download.py {version}")
        return
    GRADLE.write_text(gradle.replace(f"def appVersion = '{matches[0]}'", f"def appVersion = '{version}'"), encoding="utf-8")
    README.write_text(updated, encoding="utf-8")


if __name__ == "__main__":
    main()
