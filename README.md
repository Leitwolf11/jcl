<!--
SPDX-FileCopyrightText: 2026 JCL's Contributors
SPDX-License-Identifier: GPL-2.0-only WITH Classpath-exception-2.0
-->

# JCL

JCL (JDK-style C++ Library) adapts the behavior of Java SE and Jakarta EE to
C++14. The reference versions are Java SE 17 and Jakarta EE 11.

## Public API

The documented declarations in `include/jcl/java.lang/` are the initial public
API. Public include directories preserve dots in Java package names; the
corresponding C++ namespace is `jcl::java::lang`. Concrete object types derive
from `Object`. Pure virtual interfaces are independent of `Object`. `Byte`,
`Short`, `Integer`, and `Long` implement `Number`; these four wrappers and
`Boolean` and `Character` all implement their own `Comparable<T>` specialization.
The API includes the exceptions required by signed numeric parsing. Classes are `final` only
where their Java counterparts are `final`. Text uses UTF-16 via
`std::u16string`; pointer overloads accept NUL-terminated strings and Java-style
null inputs. C++ exception diagnostics are provided by `what()`.

```cpp
#include <jcl/java.lang/Long.hpp>

int main()
{
    using namespace jcl::java::lang;
    const Long amount{Long::parseLong(u"ff", 16)};
    const Number& number = amount;
    return number.intValue() == 255 ? 0 : 1;
}
```

The `0.1` series starts with the numeric core. The next slices cover remaining
primitive wrappers and foundational `java.lang`, then collections, time, and I/O.
Jakarta EE work begins with Jakarta JSON Processing and Jakarta Validation
once the necessary Java SE foundation is in place.

## Build and test

Initialize the pinned [Progmasoft Catch3](https://github.com/Progmasoft/catch3)
and [ankerl::nanobench](https://github.com/martinus/nanobench) submodules with
`git submodule update --init`. Catch3 requires C++17 for the test executables;
the library and benchmarks use C++14. For a library-only build without
submodules, use `make all`, `scons`, CMake with `-DBUILD_TESTING=OFF`, or
Meson with `-Dtests=false`.

| Build system | Commands |
| --- | --- |
| GNU Make (primary, defaults to Clang) | `make -j all check` |
| CMake | `cmake -S . -B build-cmake -DCMAKE_CXX_COMPILER=clang++` then `cmake --build build-cmake` and `ctest --test-dir build-cmake --output-on-failure` |
| SCons | `scons -j 4 check` |
| Meson | `CXX=clang++ meson setup build-meson` then `meson test -C build-meson --print-errorlogs` |

Use separate build directories when switching compiler or flags. On Windows,
use an MSVC developer environment with the Windows SDK and an LLVM compiler;
GNU Make additionally requires a POSIX shell and core utilities and uses
`TARGET=aarch64-pc-windows-msvc` when targeting ARM64. CMake exports
`JCL::static` and `JCL::shared` on installation. The Windows shared library uses
`JCL_USE_SHARED` and the dynamic MSVC runtime when consumed outside the provided
build targets.

Run the nanobench numeric-text benchmarks with `make bench` or `scons bench`.
With CMake, configure `-DJCL_BUILD_BENCHMARKS=ON` and run `jcl_bench_lang`.
With Meson, configure `-Dbenchmarks=true` and run `meson test -C build-meson --benchmark`.

## Versioning and contributions

[SemVer 2.0.0](https://semver.org/spec/v2.0.0.html) governs the public API. `VERSION`
is the canonical version; release tags add a `v` prefix. Published versions
omit optional SemVer build metadata. Versions below `1.0.0`
allow API changes. Starting with `1.0.0`, incompatible API changes require a
major version bump, compatible additions a minor bump, and compatible fixes a
patch bump. A published release and its tag are immutable.

The planned release stages are **Alpha → Beta → RC → Stable**. The first
cycle starts at `v0.1.0-alpha.1`, with `v0.1.0-beta.1`, `v0.1.0-rc.1`, and
`v0.1.0` as the corresponding Beta, RC, and Stable tags.

All commits need a [Developer Certificate of Origin](https://developercertificate.org/)
sign-off matching the commit author (`git commit -s`). Every source file needs
SPDX metadata. JCL is licensed under `GPL-2.0-only WITH Classpath-exception-2.0`;
the license texts are in `LICENSES/`.

## Maintainer setup

After bootstrapping `main` and running CI once, apply the branch and tag
rulesets with `fish tools/configure-github.fish Leitwolf11/jcl`. The default
branch requires DCO on every PR commit and a green CI gate. Rebase merges
preserve the signed-off commit messages. Dependency updates are also subject
to DCO; a maintainer should submit a signed-off commit for a Dependabot update
that does not carry the required trailer.

Enable the repository in Codacy and Codecov, then rerun the Fish command with
`--enable-codacy --enable-codecov`. The Codacy option uses
`GITHUB_CODACY_API_TOKEN` from Fish to obtain a repository-scoped coverage token
and stores only that scoped token in GitHub. Codecov authenticates via GitHub
Actions OIDC. LCOV is attached to CI runs; publishing to either service is
enabled independently for `main`.

Configure the `release` environment with `JCL_RELEASE_GPG_FINGERPRINT`,
`JCL_RELEASE_GPG_PRIVATE_KEY` and, for an encrypted key, `JCL_RELEASE_GPG_PASSPHRASE`.
Store the fingerprint as a variable and the armored private key and passphrase
as secrets. To release a green `main` commit, use `git tag -a "v$(cat VERSION)"`
and push that tag. The release workflow builds both library variants, runs
tests, and publishes the verified and signed asset set. A manual run of the
workflow builds the same archives without signing or publishing them. The
public key is published as `JDK-release-keys.asc`.

Linux release builds use glibc 2.28 (x86-64, ARM64, RV64GC/LP64D) or musl 1.1.19
(x86-64, ARM64) sysroots. Linux C++ consumers need a compatible libstdc++
and libgcc runtime. macOS uses a 14.0 deployment target (Intel and Apple
Silicon); Windows targets the Windows 10 API level and MSVC ABI (x64 and
ARM64). Each platform archive is published in `.tar.xz` and `.zip` with a
detached `.gpg` signature, `.sha256sums` file and `.cdx.json` SBOM. The two
Doxygen archives are published without sidecars.
