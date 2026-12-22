"""Select published builds from gh api --paginate --slurp, independently per platform."""
import argparse
import json
from pathlib import Path
import re

ROOT = Path(__file__).resolve().parents[1]
VERSION = r"[1-9][0-9]{0,5}(?:\.(?:0|[1-9][0-9]?)){2}"
PREFIX = {"android": "android-", "desktop": "v"}


def version_key(value):
    if not re.fullmatch(VERSION, value) or int(value.split('.')[0]) > 209999:
        raise ValueError(f"Invalid release version: {value!r}")
    return tuple(map(int, value.split(".")))


def source_version(platform, root=ROOT):
    if platform == "android":
        source, pattern = "android/app/build.gradle", r"^def appVersion = '([^']+)'$"
    else:
        source, pattern = "CMakeLists.txt", r"^project\(FreeTunnel VERSION (\S+) LANGUAGES CXX\)$"
    matches = re.findall(pattern, (root / source).read_text(encoding="utf-8"), re.MULTILINE)
    if len(matches) != 1:
        raise ValueError(f"Expected one version in {source}")
    version_key(matches[0])
    return matches[0]


def apk_name(version):
    return f"freetunnel-android-{version}.apk"


def stable_versions(catalog, platform):
    prefix = PREFIX[platform]
    for page in json.loads(catalog.read_text(encoding="utf-8")):
        for release in page:
            if release["draft"] or release["prerelease"] or not release["published_at"]:
                continue
            tag = release["tag_name"]
            if not re.fullmatch(prefix + VERSION, tag):
                continue
            version = tag[len(prefix):]
            artifact = apk_name(version) if platform == "android" else "freetunnel-macos-universal.dmg"
            if any(item["name"] == artifact and item["state"] == "uploaded" and item["size"] > 0
                   for item in release["assets"]):
                yield version


def select(catalog, platform, before=None):
    versions = stable_versions(catalog, platform)
    if before is not None:
        limit = version_key(before)
        versions = (v for v in versions if version_key(v) < limit)
    result = max(versions, key=version_key, default=None)
    if result is None:
        raise ValueError(f"No published {platform} build found" + (f" before {before}" if before else ""))
    return result


def main():
    parser = argparse.ArgumentParser(description="Choose the last stable version below this build for upgrade tests.")
    parser.add_argument("platform", choices=PREFIX)
    parser.add_argument("catalog", type=Path)
    args = parser.parse_args()
    try:
        version = source_version(args.platform)
        print(select(args.catalog, args.platform, before=version))
    except (ValueError, KeyError) as error:
        parser.error(str(error))


if __name__ == "__main__":
    main()
