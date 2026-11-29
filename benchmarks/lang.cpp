// SPDX-FileCopyrightText: 2026 JCL's Contributors
// SPDX-License-Identifier: GPL-2.0-only WITH Classpath-exception-2.0

#include <jcl/java.lang/Integer.hpp>
#include <jcl/java.lang/Long.hpp>
#include <string>

#define ANKERL_NANOBENCH_IMPLEMENT
#include <nanobench.h>

int main()
{
    using namespace jcl::java::lang;

    const std::u16string text = u"-2147483648";
    ankerl::nanobench::Bench bench;
    bench.title("java.lang numeric text").performanceCounters(false);
    bench.run("Integer::parseInt (decimal)", [&] {
        const auto parsed = Integer::parseInt(text);
        ankerl::nanobench::doNotOptimizeAway(parsed);
    });
    bench.run("Long::toString (hexadecimal)", [] {
        const auto formatted = Long::toString(Long::MIN_VALUE, 16);
        ankerl::nanobench::doNotOptimizeAway(formatted);
    });
}
