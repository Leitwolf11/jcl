# SPDX-FileCopyrightText: 2026 JCL's Contributors
# SPDX-License-Identifier: GPL-2.0-only WITH Classpath-exception-2.0

import json
import os
from pathlib import Path
import re
import subprocess


def git(*arguments):
    return subprocess.check_output(["git", *arguments]).decode("utf-8", errors="replace")


def check(base, head):
    if any(not re.fullmatch(r"[a-f0-9]{40}", sha) for sha in (base, head)):
        raise ValueError("invalid commit SHA")
    missing = []
    for commit in git("rev-list", f"{base}..{head}").splitlines():
        author = git("show", "-s", "--format=%an <%ae>", commit).strip()
        trailers = git("show", "-s", "--format=%(trailers:key=Signed-off-by,valueonly)", commit)
        if author not in {trailer.strip() for trailer in trailers.splitlines()}:
            missing.append(commit)
    if missing:
        raise SystemExit("Missing author DCO sign-off on: " + ", ".join(missing))


if __name__ == "__main__":
    event = json.loads(Path(os.environ["GITHUB_EVENT_PATH"]).read_text(encoding="utf-8"))
    pull_request = event["pull_request"]
    check(pull_request["base"]["sha"], pull_request["head"]["sha"])
