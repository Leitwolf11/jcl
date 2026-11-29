# SPDX-FileCopyrightText: 2026 JCL's Contributors
# SPDX-License-Identifier: GPL-2.0-only WITH Classpath-exception-2.0

import json
import os
from pathlib import Path
import re
import subprocess
import sys
import tempfile

from package import TARGETS, sha
from version import version


def binary_archives(release):
    return {f"{target}-JCL-{release}.{extension}" for target in TARGETS for extension in ("tar.xz", "zip")}


def verify_archives(directory, release):
    binary = binary_archives(release)
    expected = {f"JCL_doxygen-{release}.{extension}" for extension in ("tar.xz", "zip")}
    expected.update(f"{archive}{suffix}" for archive in binary for suffix in ("", ".sha256sums", ".cdx.json"))
    found = {path.name for path in directory.iterdir() if path.is_file() and not path.is_symlink()}
    if found != expected or len(list(directory.iterdir())) != len(expected):
        raise SystemExit(f"Release assets mismatch: missing={sorted(expected - found)}, extra={sorted(found - expected)}")

    for archive in sorted(binary):
        digest = sha(directory / archive)
        if (directory / f"{archive}.sha256sums").read_text(encoding="ascii") != f"{digest}  {archive}\n":
            raise SystemExit(f"Unexpected checksum for {archive}")
        bom = json.loads((directory / f"{archive}.cdx.json").read_text(encoding="utf-8"))
        component = bom["metadata"]["component"]
        if (bom["bomFormat"] != "CycloneDX" or component["version"] != release
                or {"alg": "SHA-256", "content": digest} not in component["hashes"]):
            raise SystemExit(f"Unexpected CycloneDX data for {archive}")
    return sorted(binary)


def sign(directory, archives):
    fingerprint = os.environ["JCL_RELEASE_GPG_FINGERPRINT"].strip().upper()
    private_key = os.environ.pop("JCL_RELEASE_GPG_PRIVATE_KEY").encode("ascii")
    passphrase = os.environ.pop("JCL_RELEASE_GPG_PASSPHRASE", "")
    if not re.fullmatch(r"[0-9A-F]{40,64}", fingerprint) or not private_key:
        raise SystemExit("The release key and full OpenPGP fingerprint are required")
    with tempfile.TemporaryDirectory(prefix="jcl-gnupg-") as keyring:
        gpg = ["gpg", "--homedir", keyring, "--batch", "--no-tty"]
        subprocess.run([*gpg, "--import"], input=private_key, check=True)
        output = subprocess.check_output([*gpg, "--with-colons", "--list-secret-keys", fingerprint], text=True)
        primary = [line.split(":")[9] for line in output.splitlines() if line.startswith("fpr:")][0]
        if primary != fingerprint:
            raise SystemExit("The OpenPGP primary fingerprint does not match the release configuration")
        with (directory / "JDK-release-keys.asc").open("wb") as key_file:
            subprocess.run([*gpg, "--armor", "--export", fingerprint], stdout=key_file, check=True)
        for archive in archives:
            path = directory / archive
            signature = directory / f"{archive}.gpg"
            subprocess.run([*gpg, "--pinentry-mode", "loopback", "--passphrase-fd", "0", "--local-user",
                            fingerprint, "--output", str(signature), "--detach-sign", str(path)],
                           input=passphrase + "\n", text=True, check=True)
            subprocess.run([*gpg, "--verify", str(signature), str(path)], check=True)
        subprocess.run(["gpgconf", "--homedir", keyring, "--kill", "gpg-agent"], check=True)


if __name__ == "__main__":
    directory = Path(sys.argv[1])
    sign(directory, verify_archives(directory, version()))
