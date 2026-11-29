# SPDX-FileCopyrightText: 2026 JCL's Contributors
# SPDX-License-Identifier: GPL-2.0-only WITH Classpath-exception-2.0

import os
from pathlib import Path

from SCons.Script import ARGUMENTS, Alias, Default, Environment

env = Environment(ENV=dict(os.environ), CPPPATH=["include"])
env["CXX"] = ARGUMENTS.get("CXX", os.environ.get("CXX", "clang++"))
build_dir = Path(ARGUMENTS.get("BUILD_DIR", "build-scons"))
windows = env["PLATFORM"] == "win32"
clang_driver = Path(env["CXX"]).stem == "clang++"

if windows:
    if clang_driver:
        # SCons initializes the MSVC tools and their linker environment.
        env.Replace(INCPREFIX="-I", CPPDEFPREFIX="-D")
        env["CXXCOM"] = '$CXX -o "$TARGET" -c $CXXFLAGS $_CPPDEFFLAGS $_CPPINCFLAGS "$SOURCE"'
        env["SHCXXCOM"] = env["CXXCOM"]
        env.Append(CXXFLAGS=["-std=c++14", "-fms-runtime-lib=dll"])
    else:
        env.Append(CXXFLAGS=["/std:c++14", "/EHsc", "/MD"])
    env.Append(CPPDEFINES=[("_WIN32_WINNT", "0x0A00")])
else:
    env.Append(CXXFLAGS=["-std=c++14", "-Wall", "-Wextra", "-Wpedantic",
                         "-O2", "-fPIC", "-fvisibility=hidden"])
    if env["PLATFORM"] == "darwin":
        env.Append(CXXFLAGS=["-mmacosx-version-min=14.0"],
                   LINKFLAGS=["-mmacosx-version-min=14.0"])
    env.Append(RPATH=[env.Literal("@loader_path" if env["PLATFORM"] == "darwin" else r"\$$ORIGIN")])

shared_env = env.Clone()
shared_env.Append(CPPDEFINES=["JCL_BUILD_SHARED"])
if env["PLATFORM"] == "darwin":
    shared_env.Append(LINKFLAGS=["-Wl,-install_name,@rpath/libJCL.dylib"])

sources = [env.File(str(path)) for path in sorted(Path("src").glob("*.cpp"))]
static_objects = [env.StaticObject(str(build_dir / "static" / Path(str(source)).stem), source)
                  for source in sources]
shared_objects = [shared_env.SharedObject(str(build_dir / "shared" / Path(str(source)).stem), source)
                  for source in sources]
static_library = env.StaticLibrary(str(build_dir / ("staticJCL" if windows else "JCL")),
                                   static_objects)
shared_library = shared_env.SharedLibrary(str(build_dir / "JCL"), shared_objects)

test_env = env.Clone()
test_env.Append(CPPPATH=["third_party/catch3/extras"],
                CXXFLAGS=["/std:c++17" if windows and not clang_driver else "-std=c++17"])
if not windows:
    test_env.Append(CXXFLAGS=["-pthread"], LINKFLAGS=["-pthread"])
catch3_object = test_env.Object(str(build_dir / "catch3"), "third_party/catch3/extras/catch_amalgamated.cpp")

for linkage, library in (("static", static_library), ("shared", shared_library)):
    linkage_env = test_env.Clone()
    link_input = library[0]
    if linkage == "shared" and windows:
        linkage_env.Append(CPPDEFINES=["JCL_USE_SHARED"])
        link_input = next(node for node in library if str(node).endswith(".lib"))
    test_object = linkage_env.Object(str(build_dir / ("lang-" + linkage)), "tests/lang.cpp")
    test = linkage_env.Program(str(build_dir / ("test-" + linkage)), [test_object, catch3_object, link_input])
    run = linkage_env.Alias("check-" + linkage, test, '"$SOURCE.abspath"')
    linkage_env.AlwaysBuild(run)
    Alias("check", run)

bench_env = env.Clone()
bench_env.Append(CPPPATH=["third_party/nanobench/src/include"])
bench_object = bench_env.Object(str(build_dir / "bench-lang"), "benchmarks/lang.cpp")
benchmark = bench_env.Program(str(build_dir / "bench-lang"), [bench_object, static_library])
bench_env.AlwaysBuild(bench_env.Alias("bench", benchmark, '"$SOURCE.abspath"'))

Default(static_library, shared_library)
