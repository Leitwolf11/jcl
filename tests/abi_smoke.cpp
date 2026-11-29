// SPDX-FileCopyrightText: 2026 JCL's Contributors
// SPDX-License-Identifier: GPL-2.0-only WITH Classpath-exception-2.0

#include <jcl/java.lang/Byte.hpp>
#include <jcl/java.lang/Long.hpp>
#include <jcl/java.lang/Short.hpp>

int main()
{
    using namespace jcl::java::lang;

    const Byte minimum{Byte::parseByte(u"-80", 16)};
    const Object& object = minimum;
    const Number& number = minimum;
    const auto* ordered = dynamic_cast<const Comparable<Byte>*>(&object);
    if (!ordered || ordered->compareTo(Byte{127}) != -255 ||
        number.shortValue() != -128 || object.toString() != u"-128" ||
        Long::parseLong(u"-9223372036854775808") != Long::MIN_VALUE) {
        return 1;
    }

    try {
        Short::parseShort(u"32768");
    } catch (const NumberFormatException&) {
        return 0;
    }
    return 1;
}
