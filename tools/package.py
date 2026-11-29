# SPDX-FileCopyrightText: 2026 JCL's Contributors
# SPDX-License-Identifier: GPL-2.0-only WITH Classpath-exception-2.0

import argparse
from datetime import datetime, timezone
from hashlib import sha256
import io
import json
import os
from pathlib import Path
import re
import subprocess
import tarfile
import zipfile

from version import ROOT, version

TARGETS = (
    "x86_64-unknown-linux-gnu", "aarch64-unknown-linux-gnu", "riscv64-unknown-linux-gnu",
    "x86_64-unknown-linux-musl", "aarch64-unknown-linux-musl",
    "arm64-apple-darwin", "x86_64-apple-darwin",
    "x86_64-pc-windows-msvc", "aarch64-pc-windows-msvc",
)
LICENSE = "GPL-2.0-only WITH Classpath-exception-2.0"
DEVELOPMENT_FILES = (
    "third_party/catch3/extras/catch_amalgamated.cpp",
    "third_party/catch3/extras/catch_amalgamated.hpp",
    "third_party/catch3/extras/catch_amalgamated_third_party.hpp",
    "third_party/catch3/LICENSE.txt",
    "third_party/catch3/PATENTS.md",
    "third_party/nanobench/src/include/nanobench.h",
    "third_party/nanobench/LICENSE",
)


def command(*args):
    return subprocess.check_output(args, text=True, encoding="utf-8",
                                   env={**os.environ, "LC_ALL": "C"})


def archive_time():
    epoch = int(os.environ.get("SOURCE_DATE_EPOCH") or command("git", "show", "-s", "--format=%ct"))
    if epoch < 315532800:
        raise ValueError("ZIP requires a timestamp no earlier than 1980-01-01")
    return epoch


def tree(path, archive_root):
    if not path.is_dir():
        raise SystemExit(f"Missing directory: {path}")
    return {
        f"{archive_root}/{child.relative_to(path).as_posix()}": child
        for child in path.rglob("*") if child.is_file()
    }


def binary_files(stage, target):
    if target.endswith("-msvc"):
        paths = ["lib/staticJCL.lib", "lib/JCL.lib", "bin/JCL.dll"]
        imports = command("llvm-readobj", "--coff-imports", str(stage / paths[-1]))
        libraries = re.findall(r"^\s+Name: (.+)$", imports, re.MULTILINE)
    elif target.endswith("-darwin"):
        paths = ["lib/libJCL.a", "lib/libJCL.dylib"]
        imports = command("otool", "-L", str(stage / paths[-1])).splitlines()[2:]
        libraries = [line.strip().split(" (", maxsplit=1)[0] for line in imports]
    else:
        paths = ["lib/libJCL.a", "lib/libJCL.so"]
        imports = command("readelf", "-d", str(stage / paths[-1]))
        libraries = re.findall(r"\(NEEDED\)[^\[]+\[([^\]]+)\]", imports)
    for name in paths:
        if not (stage / name).is_file():
            raise SystemExit(f"Missing binary: {stage / name}")
    if not libraries:
        raise SystemExit("No linked runtime dependencies found")
    return paths, sorted(set(libraries))


def write_archives(output, name, files):
    tar_path = output / f"{name}.tar.xz"
    zip_path = output / f"{name}.zip"
    epoch = archive_time()
    zip_time = datetime.fromtimestamp(epoch, timezone.utc).timetuple()[:6]

    with tarfile.open(tar_path, "w:xz") as tar, zipfile.ZipFile(zip_path, "w") as zip_file:
        for relative, source in sorted(files.items()):
            entry = f"{name}/{relative}"
            content = source.read_bytes()
            mode = 0o755 if relative.startswith("bin/") else 0o644
            info = tarfile.TarInfo(entry)
            info.size, info.mode, info.mtime = len(content), mode, epoch
            tar.addfile(info, io.BytesIO(content))

            zip_info = zipfile.ZipInfo(entry, zip_time)
            zip_info.create_system = 3
            zip_info.external_attr = (0o100000 | mode) << 16
            zip_file.writestr(zip_info, content, compress_type=zipfile.ZIP_DEFLATED)
    return tar_path, zip_path


def sha(path):
    with path.open("rb") as handle:
        return sha256(handle.read()).hexdigest()


def write_sidecars(path, target, release, libraries):
    digest = sha(path)
    path.with_name(path.name + ".sha256sums").write_text(
        f"{digest}  {path.name}\n", encoding="ascii", newline="\n"
    )
    dependencies = [
        {"type": "library", "name": lib, "bom-ref": f"runtime:{lib}", "scope": "required"}
        for lib in libraries
    ]
    package_ref = f"JCL:{target}:{release}"
    bom = {
        "$schema": "https://cyclonedx.org/schema/bom-1.6.schema.json",
        "bomFormat": "CycloneDX",
        "specVersion": "1.6",
        "version": 1,
        "metadata": {"component": {
            "type": "library",
            "bom-ref": package_ref,
            "name": "JCL",
            "version": release,
            "licenses": [{"expression": LICENSE}],
            "hashes": [{"alg": "SHA-256", "content": digest}],
            "properties": [{"name": "jcl:target", "value": target}],
        }},
        "components": dependencies + [
            {"type": "library", "name": name, "scope": "excluded"}
            for name in ("Progmasoft Catch3", "ankerl::nanobench")
        ],
        "dependencies": [{"ref": package_ref, "dependsOn": [lib["bom-ref"] for lib in dependencies]}],
    }
    path.with_name(path.name + ".cdx.json").write_text(
        json.dumps(bom, indent=2) + "\n", encoding="utf-8", newline="\n"
    )


def package(target, stage, output):
    release = version()
    output.mkdir(parents=True, exist_ok=True)
    if target == "docs":
        if not (stage / "index.html").is_file():
            raise SystemExit("Missing Doxygen index.html")
        write_archives(output, f"JCL_doxygen-{release}", tree(stage, "html"))
        return

    paths, dependencies = binary_files(stage, target)
    files = {path: stage / path for path in paths}
    files.update(tree(ROOT / "include", "include"))
    files.update(tree(ROOT / "LICENSES", "LICENSES"))
    for path in (".gitmodules", "README.md", "VERSION", "REUSE.toml", "Makefile", "CMakeLists.txt",
                 "SConstruct", "meson.build", "meson_options.txt", "Doxyfile", *DEVELOPMENT_FILES):
        files[f"source/{path}"] = ROOT / path
    files.update(tree(ROOT / "include", "source/include"))
    files.update(tree(ROOT / "src", "source/src"))
    files.update(tree(ROOT / "tests", "source/tests"))
    files.update(tree(ROOT / "benchmarks", "source/benchmarks"))
    files.update(tree(ROOT / "cmake", "source/cmake"))
    files.update(tree(ROOT / "LICENSES", "source/LICENSES"))
    files.update(tree(ROOT / "third_party/catch3/LICENSES", "source/third_party/catch3/LICENSES"))
    for path in (ROOT / "tools").iterdir():
        if path.is_file():
            files[f"source/tools/{path.name}"] = path
    for path in write_archives(output, f"{target}-JCL-{release}", files):
        write_sidecars(path, target, release, dependencies)


if __name__ == "__main__":
    parser = argparse.ArgumentParser()
    parser.add_argument("target", choices=(*TARGETS, "docs"))
    parser.add_argument("stage", type=Path)
    parser.add_argument("output", type=Path)
    args = parser.parse_args()
    package(args.target, args.stage, args.output)
