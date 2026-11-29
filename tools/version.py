# SPDX-FileCopyrightText: 2026 JCL's Contributors
# SPDX-License-Identifier: GPL-2.0-only WITH Classpath-exception-2.0

import argparse
from pathlib import Path
import re

NUMBER = r"(?:0|[1-9][0-9]*)"
PRERELEASE_ID = rf"(?:{NUMBER}|[0-9]*[a-zA-Z-][0-9a-zA-Z-]*)"
BUILD_ID = r"[0-9a-zA-Z-]+"
SEMVER = re.compile(
    rf"{NUMBER}\.{NUMBER}\.{NUMBER}"
    rf"(?P<prerelease>-{PRERELEASE_ID}(?:\.{PRERELEASE_ID})*)?"
    rf"(?:\+{BUILD_ID}(?:\.{BUILD_ID})*)?"
)
ROOT = Path(__file__).resolve().parents[1]


def version():
    value = (ROOT / "VERSION").read_text(encoding="ascii")
    if not value.endswith("\n") or not SEMVER.fullmatch(value[:-1]):
        raise SystemExit("VERSION must contain one SemVer 2.0.0 version and a newline")
    return value[:-1]


if __name__ == "__main__":
    parser = argparse.ArgumentParser()
    parser.add_argument("--tag", help="require a release tag matching VERSION")
    options = parser.parse_args()
    release = version()
    if options.tag is not None:
        if "+" in release:
            raise SystemExit("Published versions omit optional SemVer build metadata")
        if options.tag != f"v{release}":
            raise SystemExit(f"tag must be v{release}")
    print(release)
