#!/usr/bin/env python3
"""Packages the plugins into a zip, and writes the release notes from CHANGELOG.md.

The zip has one folder, GameCoreFramework-<version>/, with the Plugins folder and the license files.
Only the files tracked by git are packaged, so build outputs are left out.

Usage:
    python .github/scripts/package_release.py --output out
    python .github/scripts/package_release.py --output out --tag v0.11.0

The plugins of GCF and the badges in the README files must all have the same version.
With --tag, the tag has to be "v" followed by that version, and CHANGELOG.md needs a section for it.
Without it, the zip is named after the version and the commit, for trying a build that is not released.

Requires Python 3.8+ and git. Unreal Engine is not needed, because the plugins are distributed as source code.
"""

import argparse
import json
import re
import subprocess
import sys
import zipfile
from pathlib import Path

REPOSITORY_DIR = Path(__file__).resolve().parent.parent.parent
NAME = "GameCoreFramework"
PACKAGED_PATHS = ["Plugins", "LICENSE", "LICENSE-UE-EULA.txt", "NOTICE.md", "CHANGELOG.md"]
README_FILES = ["README.md", "README_ja.md"]


class PackageError(Exception):
    """A failure to report to the user, without a stack trace."""


def run_git(*args):
    result = subprocess.run(["git", *args], cwd=REPOSITORY_DIR, capture_output=True, text=True, encoding="utf-8")
    if result.returncode != 0:
        raise PackageError(f"git {' '.join(args)} failed: {result.stderr.strip()}")
    return result.stdout


def read_text(path):
    return (REPOSITORY_DIR / path).read_text(encoding="utf-8-sig")


def list_tracked_files():
    files = []
    for path in PACKAGED_PATHS:
        tracked = [file for file in run_git("ls-files", "-z", "--", path).split("\0") if file]
        if not tracked:
            raise PackageError(f"{path} has no tracked files")
        files.extend(tracked)
    return sorted(files)


def read_version(files):
    """The version of GCF. Fails if a plugin of GCF or a README file has another one."""
    plugins = {file: json.loads(read_text(file)) for file in files if file.endswith(".uplugin")}
    main_plugin = plugins[f"Plugins/{NAME}/{NAME}.uplugin"]
    # The plugins from Lyra have their own versions, and another author
    versions = {file: plugin["VersionName"] for file, plugin in plugins.items() if plugin["CreatedBy"] == main_plugin["CreatedBy"]}
    for file in README_FILES:
        badge = re.search(r"badge/Version-([0-9.]+)", read_text(file))
        versions[file] = badge.group(1) if badge else "no version badge"
    if len(set(versions.values())) != 1:
        raise PackageError("the versions differ:\n" + "\n".join(f"  {file}: {version}" for file, version in versions.items()))
    return main_plugin["VersionName"]


def read_release_notes(section):
    """The text of a section of CHANGELOG.md, or an empty string if the section is missing or empty."""
    # A section ends at the next one, or at the link definitions after the last one
    match = re.search(rf"^## \[{re.escape(section)}\][^\n]*\n(.*?)(?=^## |^\[[^\]]+\]: |\Z)", read_text("CHANGELOG.md"), re.MULTILINE | re.DOTALL)
    return match.group(1).strip() if match else ""


def main():
    parser = argparse.ArgumentParser(description=__doc__.splitlines()[0])
    parser.add_argument("--output", required=True, type=Path, help="the folder to write the zip and release-notes.md into")
    parser.add_argument("--tag", default="", help='the release tag, which must be "v" followed by the version')
    args = parser.parse_args()

    files = list_tracked_files()
    version = read_version(files)
    if args.tag:
        if args.tag != f"v{version}":
            raise PackageError(f'the tag {args.tag} does not match the version of the plugins, which needs "v{version}"')
        label = version
        notes = read_release_notes(version)
        if not notes:
            raise PackageError(f"CHANGELOG.md has no text for [{version}]")
    else:
        label = f"{version}-dev.{run_git('rev-parse', '--short=12', 'HEAD').strip()}"
        notes = read_release_notes("Unreleased") or read_release_notes(version)

    args.output.mkdir(parents=True, exist_ok=True)
    zip_path = args.output / f"{NAME}-{label}.zip"
    with zipfile.ZipFile(zip_path, "w", compression=zipfile.ZIP_DEFLATED) as archive:
        for file in files:
            archive.write(REPOSITORY_DIR / file, f"{NAME}-{label}/{file}")
    (args.output / "release-notes.md").write_text(notes + "\n", encoding="utf-8")
    print(f"Packaged {len(files)} files into {zip_path}")
    return 0


if __name__ == "__main__":
    try:
        sys.exit(main())
    except PackageError as error:
        print(f"error: {error}", file=sys.stderr)
        sys.exit(1)
