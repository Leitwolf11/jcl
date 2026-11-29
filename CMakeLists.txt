# SPDX-FileCopyrightText: 2026 JCL's Contributors
# SPDX-License-Identifier: GPL-2.0-only WITH Classpath-exception-2.0

cmake_minimum_required(VERSION 3.21)

if(CMAKE_HOST_APPLE AND NOT DEFINED CMAKE_OSX_DEPLOYMENT_TARGET AND
   "$ENV{MACOSX_DEPLOYMENT_TARGET}" STREQUAL "")
    set(CMAKE_OSX_DEPLOYMENT_TARGET "14.0" CACHE STRING "Minimum macOS version")
endif()

set_property(DIRECTORY APPEND PROPERTY CMAKE_CONFIGURE_DEPENDS VERSION)
file(STRINGS "${CMAKE_CURRENT_SOURCE_DIR}/VERSION" JCL_SEMVER LIMIT_COUNT 1)
string(REGEX MATCH "^[0-9]+\\.[0-9]+\\.[0-9]+" JCL_VERSION_CORE "${JCL_SEMVER}")
project(JCL VERSION "${JCL_VERSION_CORE}" LANGUAGES CXX)

include(CTest)
include(GNUInstallDirs)
include(CMakePackageConfigHelpers)

option(JCL_BUILD_BENCHMARKS "Build the JCL microbenchmarks" OFF)

set(JCL_SOURCES src/Boolean.cpp src/Character.cpp src/Numbers.cpp src/Object.cpp)
add_library(jcl_static STATIC ${JCL_SOURCES})
add_library(jcl_shared SHARED ${JCL_SOURCES})
add_library(JCL::static ALIAS jcl_static)
add_library(JCL::shared ALIAS jcl_shared)

foreach(target IN ITEMS jcl_static jcl_shared)
    target_compile_features(${target} PUBLIC cxx_std_14)
    target_include_directories(${target} PUBLIC
        "$<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/include>"
        "$<INSTALL_INTERFACE:${CMAKE_INSTALL_INCLUDEDIR}>")
    set_target_properties(${target} PROPERTIES
        CXX_STANDARD 14 CXX_STANDARD_REQUIRED YES CXX_EXTENSIONS NO
        CXX_VISIBILITY_PRESET hidden POSITION_INDEPENDENT_CODE YES
        OUTPUT_NAME JCL)
    if(MSVC)
        target_compile_options(${target} PRIVATE /W4 /EHsc)
    else()
        target_compile_options(${target} PRIVATE -Wall -Wextra -Wpedantic)
    endif()
endforeach()

set_target_properties(jcl_static PROPERTIES EXPORT_NAME static)
set_target_properties(jcl_shared PROPERTIES EXPORT_NAME shared)
target_compile_definitions(jcl_shared PRIVATE JCL_BUILD_SHARED INTERFACE JCL_USE_SHARED)
if(WIN32)
    set_target_properties(jcl_static PROPERTIES OUTPUT_NAME staticJCL)
    target_compile_definitions(jcl_static PRIVATE _WIN32_WINNT=0x0A00)
    target_compile_definitions(jcl_shared PRIVATE _WIN32_WINNT=0x0A00)
endif()

if(BUILD_TESTING)
    find_package(Threads REQUIRED)
    set(catch3_extras "${CMAKE_CURRENT_SOURCE_DIR}/third_party/catch3/extras")
    if(NOT EXISTS "${catch3_extras}/catch_amalgamated.cpp")
        message(FATAL_ERROR "Catch3 is missing. Run git submodule update --init, or set BUILD_TESTING=OFF.")
    endif()
    add_library(jcl_catch3 STATIC "${catch3_extras}/catch_amalgamated.cpp")
    target_include_directories(jcl_catch3 SYSTEM PUBLIC "${catch3_extras}")
    target_compile_features(jcl_catch3 PUBLIC cxx_std_17)
    target_link_libraries(jcl_catch3 PUBLIC Threads::Threads)
    set_target_properties(jcl_catch3 PROPERTIES CXX_EXTENSIONS NO)
    if(MSVC)
        target_compile_options(jcl_catch3 PRIVATE /EHsc)
    endif()

    foreach(linkage IN ITEMS static shared)
        add_executable(jcl_test_${linkage} tests/lang.cpp)
        target_link_libraries(jcl_test_${linkage} PRIVATE jcl_catch3 JCL::${linkage})
        set_target_properties(jcl_test_${linkage} PROPERTIES
            CXX_STANDARD 17 CXX_STANDARD_REQUIRED YES CXX_EXTENSIONS NO)
        if(MSVC)
            target_compile_options(jcl_test_${linkage} PRIVATE /EHsc)
        endif()
        add_test(NAME lang-${linkage} COMMAND jcl_test_${linkage})
    endforeach()
endif()

if(JCL_BUILD_BENCHMARKS)
    set(nanobench_include "${CMAKE_CURRENT_SOURCE_DIR}/third_party/nanobench/src/include")
    if(NOT EXISTS "${nanobench_include}/nanobench.h")
        message(FATAL_ERROR "nanobench is missing. Run git submodule update --init.")
    endif()
    add_executable(jcl_bench_lang benchmarks/lang.cpp)
    target_link_libraries(jcl_bench_lang PRIVATE JCL::static)
    target_include_directories(jcl_bench_lang SYSTEM PRIVATE "${nanobench_include}")
    set_target_properties(jcl_bench_lang PROPERTIES
        CXX_STANDARD 14 CXX_STANDARD_REQUIRED YES CXX_EXTENSIONS NO)
    if(MSVC)
        target_compile_options(jcl_bench_lang PRIVATE /EHsc)
    endif()
endif()

set(JCL_CMAKE_INSTALL_DIR "${CMAKE_INSTALL_LIBDIR}/cmake/JCL")
configure_package_config_file(cmake/JCLConfig.cmake.in JCLConfig.cmake
    INSTALL_DESTINATION "${JCL_CMAKE_INSTALL_DIR}")
write_basic_package_version_file(JCLConfigVersion.cmake
    VERSION "${JCL_VERSION_CORE}" COMPATIBILITY ExactVersion)
if(JCL_SEMVER MATCHES "^[0-9]+\\.[0-9]+\\.[0-9]+-")
    # CMake version requests are numeric; an alpha must not satisfy a stable request.
    file(APPEND "${CMAKE_CURRENT_BINARY_DIR}/JCLConfigVersion.cmake"
        "\nset(PACKAGE_VERSION \"${JCL_SEMVER}\")\nset(PACKAGE_VERSION_EXACT FALSE)\nset(PACKAGE_VERSION_COMPATIBLE FALSE)\n")
endif()
install(TARGETS jcl_static jcl_shared EXPORT JCLTargets)
install(EXPORT JCLTargets NAMESPACE JCL:: DESTINATION "${JCL_CMAKE_INSTALL_DIR}")
install(FILES "${CMAKE_CURRENT_BINARY_DIR}/JCLConfig.cmake"
              "${CMAKE_CURRENT_BINARY_DIR}/JCLConfigVersion.cmake"
        DESTINATION "${JCL_CMAKE_INSTALL_DIR}")
install(DIRECTORY include/jcl DESTINATION "${CMAKE_INSTALL_INCLUDEDIR}")
install(FILES README.md VERSION DESTINATION "${CMAKE_INSTALL_DATADIR}/JCL")
install(DIRECTORY LICENSES DESTINATION "${CMAKE_INSTALL_DATADIR}/JCL")
