#!/usr/bin/env bash
# SPDX-FileCopyrightText: 2026 JCL's Contributors
# SPDX-License-Identifier: GPL-2.0-only WITH Classpath-exception-2.0

set -euo pipefail
export LC_ALL=C

target=${1:?Pass the Linux target triple}
toolchains=${JCL_TOOLCHAINS:-"$RUNNER_TEMP/toolchains"}
qemu_suffix=${QEMU_SUFFIX:-}
stage="$PWD/build-stage/$target"
mkdir -p "$toolchains"

case "$target" in
    x86_64-unknown-linux-gnu) arch=x86_64; tool=x86-64-core-i7; libc=glibc; channel=bleeding-edge ;;
    x86_64-unknown-linux-musl) arch=x86_64; tool=x86-64-core-i7; libc=musl; channel=stable ;;
    aarch64-unknown-linux-gnu) arch=aarch64; tool=aarch64; libc=glibc; channel=bleeding-edge ;;
    aarch64-unknown-linux-musl) arch=aarch64; tool=aarch64; libc=musl; channel=stable ;;
    riscv64-unknown-linux-gnu) arch=riscv64; libc=glibc ;;
    *) printf 'Unknown target: %s\n' "$target" >&2; exit 2 ;;
esac

if [[ "$arch" == riscv64 ]]; then
    sysroot="$toolchains/debian-riscv64"
    mkdir -p "$sysroot"
    while read -r digest snapshot_id; do
        package="$toolchains/$snapshot_id"
        if [[ ! -f "$package" ]]; then
            curl --fail --silent --show-error --location --retry 3 \
                --output "$package" "https://snapshot.debian.org/file/$snapshot_id"
        fi
        printf '%s  %s\n' "$digest" "$package" | sha256sum -c -
        ar p "$package" data.tar.xz | tar -xJ -C "$sysroot"
    done < tools/debian-riscv64.sha256

    # Debian's native packages assume / points at the RISC-V filesystem.
    while IFS= read -r -d '' link; do
        destination=$(readlink "$link")
        relative=$(realpath -ms --relative-to="$(dirname "$link")" "$sysroot$destination")
        ln -sfn "$relative" "$link"
    done < <(find "$sysroot" -type l -lname '/*' -print0)

    triple=riscv64-linux-gnu
    gcc_dir="$sysroot/usr/lib/gcc/$triple/8"
    target_flags=(
        "-march=rv64gc" "-mabi=lp64d"
        "-isystem" "$sysroot/usr/include/c++/8"
        "-isystem" "$sysroot/usr/include/$triple/c++/8"
        "-isystem" "$sysroot/usr/include/c++/8/backward"
    )
else
    basename="$tool--$libc--$channel-2018.11-1"
    archive="$basename.tar.bz2"
    if [[ ! -f "$toolchains/$archive" ]]; then
        curl --fail --silent --show-error --location --retry 3 \
            --output "$toolchains/$archive" \
            "https://toolchains.bootlin.com/downloads/releases/toolchains/$tool/tarballs/$archive"
    fi
    (
        cd "$toolchains"
        grep -F "  $archive" "$OLDPWD/tools/bootlin.sha256" | sha256sum -c -
        tar -xjf "$archive"
    )
    gcc="$toolchains/$basename/bin/$arch-linux-gcc"
    triple=$("$gcc" -dumpmachine)
    sysroot=$("$gcc" -print-sysroot)
    libgcc=$("$gcc" -print-libgcc-file-name)
    gcc_dir=${libgcc%/*}
    target_flags=()
fi

printf -v cxx '%q ' clang++ "--target=$triple" "--gcc-install-dir=$gcc_dir" \
    "--sysroot=$sysroot" "${target_flags[@]}"

build="build-release-$target"
library_path="$sysroot/lib:$sysroot/lib/$triple:$sysroot/usr/lib:$sysroot/usr/lib/$triple"
if [[ "$libc" == musl ]]; then
    # Bootlin's musl interpreter symlink points to the host's /lib/libc.so outside a chroot.
    printf -v emulator '%q ' "qemu-$arch$qemu_suffix" -L "$sysroot" \
        "$sysroot/lib/libc.so" --library-path "$library_path:$PWD/$build"
else
    printf -v emulator '%q ' "qemu-$arch$qemu_suffix" -L "$sysroot" -E "LD_LIBRARY_PATH=$library_path"
fi

make -j "$(nproc)" BUILD_DIR="$build" CXX="$cxx" LDFLAGS=-fuse-ld=lld \
    TEST_RUNNER="$emulator" PREFIX="$stage" all check-abi install

if [[ "$libc" == glibc ]]; then
    highest=$(readelf --version-info "$stage/lib/libJCL.so" \
        | grep -oE 'GLIBC_[0-9]+\.[0-9]+' | cut -d_ -f2 | sort -V | tail -1)
    [[ $(printf '%s\n' "$highest" 2.28 | sort -V | tail -1) == 2.28 ]] || {
        printf 'ELF requires glibc %s (maximum baseline 2.28)\n' "$highest" >&2
        exit 1
    }
fi
python3 -B tools/package.py "$target" "$stage" dist
