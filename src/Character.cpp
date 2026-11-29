// SPDX-FileCopyrightText: 2026 JCL's Contributors
// SPDX-License-Identifier: GPL-2.0-only WITH Classpath-exception-2.0

#include <algorithm>
#include <iterator>
#include <jcl/java.lang/Character.hpp>

namespace jcl {
namespace java {
namespace lang {

constexpr int Character::MIN_RADIX;
constexpr int Character::MAX_RADIX;

Character::Character(char16_t value) noexcept : value_(value) {}

int Character::digitValue(std::int32_t codePoint) noexcept
{
    // Unicode 13.0 General_Category=Nd blocks, each starting at its zero digit.
    static constexpr std::int32_t decimalZeros[] = {
        0x0030, 0x0660, 0x06F0, 0x07C0, 0x0966, 0x09E6, 0x0A66, 0x0AE6,
        0x0B66, 0x0BE6, 0x0C66, 0x0CE6, 0x0D66, 0x0DE6, 0x0E50, 0x0ED0,
        0x0F20, 0x1040, 0x1090, 0x17E0, 0x1810, 0x1946, 0x19D0, 0x1A80,
        0x1A90, 0x1B50, 0x1BB0, 0x1C40, 0x1C50, 0xA620, 0xA8D0, 0xA900,
        0xA9D0, 0xA9F0, 0xAA50, 0xABF0, 0xFF10, 0x104A0, 0x10D30, 0x11066,
        0x110F0, 0x11136, 0x111D0, 0x112F0, 0x11450, 0x114D0, 0x11650,
        0x116C0, 0x11730, 0x118E0, 0x11950, 0x11C50, 0x11D50, 0x11DA0,
        0x16A60, 0x16B50, 0x1D7CE, 0x1D7D8, 0x1D7E2, 0x1D7EC, 0x1D7F6,
        0x1E140, 0x1E2F0, 0x1E950, 0x1FBF0
    };
    for (const std::int32_t first : {0x0041, 0x0061, 0xFF21, 0xFF41}) {
        if (codePoint >= first && codePoint < first + 26) {
            return static_cast<int>(codePoint - first) + 10;
        }
    }
    const auto next = std::upper_bound(std::begin(decimalZeros), std::end(decimalZeros), codePoint);
    if (next != std::begin(decimalZeros)) {
        const auto value = codePoint - *(next - 1);
        if (value < 10) {
            return static_cast<int>(value);
        }
    }
    return -1;
}

int Character::digit(std::int32_t codePoint, int radix) noexcept
{
    if (radix < MIN_RADIX || radix > MAX_RADIX) {
        return -1;
    }
    const int value = digitValue(codePoint);
    return value < radix ? value : -1;
}

char16_t Character::forDigit(int digit, int radix) noexcept
{
    if (radix < MIN_RADIX || radix > MAX_RADIX || digit < 0 || digit >= radix) {
        return u'\0';
    }
    return static_cast<char16_t>(digit < 10 ? u'0' + digit : u'a' + digit - 10);
}

char16_t Character::charValue() const noexcept
{
    return value_;
}

std::u16string Character::toString() const
{
    return std::u16string(1, value_);
}

bool Character::equals(const Object& other) const noexcept
{
    const auto* boxed = dynamic_cast<const Character*>(&other);
    return boxed != nullptr && value_ == boxed->value_;
}

int Character::compareTo(const Character& other) const noexcept
{
    return static_cast<int>(value_) - static_cast<int>(other.value_);
}

std::int32_t Character::hashCode() const noexcept
{
    return value_;
}

} // namespace lang
} // namespace java
} // namespace jcl
