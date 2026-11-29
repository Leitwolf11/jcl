// SPDX-FileCopyrightText: 2026 JCL's Contributors
// SPDX-License-Identifier: GPL-2.0-only WITH Classpath-exception-2.0

#include <jcl/java.lang/Boolean.hpp>

namespace jcl {
namespace java {
namespace lang {

Boolean::Boolean(bool value) noexcept : value_(value) {}

bool Boolean::isTrue(const char16_t* text, std::size_t length) noexcept
{
    return length == 4
        && (text[0] == u't' || text[0] == u'T')
        && (text[1] == u'r' || text[1] == u'R')
        && (text[2] == u'u' || text[2] == u'U')
        && (text[3] == u'e' || text[3] == u'E');
}

bool Boolean::parseBoolean(const char16_t* text) noexcept
{
    return text != nullptr && isTrue(text, std::char_traits<char16_t>::length(text));
}

bool Boolean::parseBoolean(const std::u16string& text) noexcept
{
    return isTrue(text.data(), text.size());
}

std::u16string Boolean::toString(bool value)
{
    return value ? u"true" : u"false";
}

int Boolean::compare(bool left, bool right) noexcept
{
    return static_cast<int>(left) - static_cast<int>(right);
}

std::int32_t Boolean::hashCode(bool value) noexcept
{
    return value ? 1231 : 1237;
}

bool Boolean::booleanValue() const noexcept
{
    return value_;
}

std::u16string Boolean::toString() const
{
    return toString(value_);
}

bool Boolean::equals(const Object& other) const noexcept
{
    const auto* boxed = dynamic_cast<const Boolean*>(&other);
    return boxed != nullptr && value_ == boxed->value_;
}

int Boolean::compareTo(const Boolean& other) const noexcept
{
    return compare(value_, other.value_);
}

std::int32_t Boolean::hashCode() const noexcept
{
    return hashCode(value_);
}

} // namespace lang
} // namespace java
} // namespace jcl
