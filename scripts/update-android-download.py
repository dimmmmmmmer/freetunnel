"""Bump the build version separately from the published Android download."""
import argparse
from pathlib import Path
import re

from stable_releases import ROOT, apk_name, select, source_version, version_key

GRADLE = ROOT / "android/app/build.gradle"
README = ROOT / "README.md"
DOWNLOAD = "https://github.com/dimmmmmmmer/freetunnel/releases/download/android-"


def bump(version):
    version_key(version)
    old = source_version("android")
    gradle = GRADLE.read_text(encoding="utf-8")
    GRADLE.write_text(gradle.replace(f"def appVersion = '{old}'", f"def appVersion = '{version}'"), encoding="utf-8")


def sync(catalog, tag):
    version = select(catalog, "android")
    if tag and tag != f"android-{version}":
        raise ValueError(f"Expected the latest published Android tag android-{version}, got {tag}")
    link = f"[Download APK]({DOWNLOAD}{version}/{apk_name(version)})"
    readme = README.read_text(encoding="utf-8")
    updated, count = re.subn(r"\[Download APK\]\([^)]+\)", link, readme)
    if count != 1:
        raise ValueError("Expected one Download APK link in README.md")
    if updated != readme:
        if not tag:
            raise ValueError(f"README.md must link to the published {apk_name(version)}")
        README.write_text(updated, encoding="utf-8")


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    mode = parser.add_mutually_exclusive_group(required=True)
    mode.add_argument("version", nargs="?", help="New build version, X.Y.Z")
    mode.add_argument("--check", action="store_true", help="Verify the public download against GitHub Releases")
    mode.add_argument("--published", metavar="TAG", help="Update the link after this tag was published")
    parser.add_argument("--catalog", type=Path, help="Output of gh api --paginate --slurp for releases")
    args = parser.parse_args()
    try:
        if args.version is not None:
            bump(args.version)
        elif args.catalog is not None:
            sync(args.catalog, args.published)
        else:
            parser.error("--catalog is required for download checks and updates")
    except (ValueError, KeyError) as error:
        parser.error(str(error))


if __name__ == "__main__":
    main()
