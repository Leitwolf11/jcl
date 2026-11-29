// SPDX-FileCopyrightText: 2026 JCL's Contributors
// SPDX-License-Identifier: GPL-2.0-only WITH Classpath-exception-2.0

#include <functional>
#include <jcl/java.lang/Object.hpp>

namespace jcl {
namespace java {
namespace lang {

Object::~Object() = default;

bool Object::equals(const Object& other) const noexcept
{
    return this == &other;
}

std::int32_t Object::hashCode() const noexcept
{
    return static_cast<std::int32_t>(std::hash<const Object*>{}(this) & 0x7fffffffU);
}

std::u16string Object::toString() const
{
    auto hash = static_cast<std::uint32_t>(hashCode());
    char16_t digits[8];
    auto cursor = digits + 8;
    do {
        *--cursor = u"0123456789abcdef"[hash & 0xfU];
        hash >>= 4;
    } while (hash != 0);

    std::u16string result = className();
    result += u'@';
    result.append(cursor, digits + 8);
    return result;
}

const char16_t* Object::className() const noexcept
{
    return u"java.lang.Object";
}

} // namespace lang
} // namespace java
} // namespace jcl
