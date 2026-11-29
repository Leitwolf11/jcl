// SPDX-FileCopyrightText: 2026 JCL's Contributors
// SPDX-License-Identifier: GPL-2.0-only WITH Classpath-exception-2.0

#include <cmath>
#include <jcl/java.lang/Character.hpp>
#include <jcl/java.lang/Integer.hpp>
#include <jcl/java.lang/Long.hpp>
#include <type_traits>

namespace jcl {
namespace java {
namespace lang {
namespace {

class NumericSupport {
public:
    template<class Int>
    static Int parse(const char16_t* text, std::size_t length, int radix)
    {
        if (!validRadix(radix) || length == 0) {
            throw NumberFormatException("expected a signed integer and radix 2 through 36");
        }

        const bool negative = text[0] == u'-';
        const std::size_t start = negative || text[0] == u'+' ? 1 : 0;
        if (start == length) {
            throw NumberFormatException("sign without digits");
        }

        // Accumulate below zero so the asymmetric minimum stays representable.
        const Int limit = negative ? (std::numeric_limits<Int>::min)()
                                   : -(std::numeric_limits<Int>::max)();
        Int result = 0;
        for (std::size_t index = start; index < length; ++index) {
            const int digit = Character::digit(text[index], radix);
            if (digit < 0 || result < (limit + digit) / radix) {
                throw NumberFormatException("invalid digit or integer overflow");
            }
            result = result * radix - digit;
        }
        return negative ? result : -result;
    }

    template<class Int>
    static Int parse(const char16_t* text, int radix)
    {
        if (text == nullptr) {
            throw NumberFormatException("null");
        }
        return parse<Int>(text, std::char_traits<char16_t>::length(text), radix);
    }

    template<class Int>
    static std::u16string format(Int value, int radix)
    {
        using Unsigned = typename std::make_unsigned<Int>::type;
        if (!validRadix(radix)) {
            radix = 10;
        }

        Unsigned magnitude = static_cast<Unsigned>(value);
        if (value < 0) {
            magnitude = Unsigned{0} - magnitude;
        }

        char16_t buffer[std::numeric_limits<Unsigned>::digits + 1];
        const auto end = buffer + sizeof(buffer) / sizeof(buffer[0]);
        auto cursor = end;
        const auto base = static_cast<Unsigned>(radix);
        do {
            *--cursor = Character::forDigit(static_cast<int>(magnitude % base), radix);
            magnitude /= base;
        } while (magnitude != 0);
        if (value < 0) {
            *--cursor = u'-';
        }
        return {cursor, end};
    }

    template<class Int>
    static int compare(Int left, Int right) noexcept
    {
        return static_cast<int>(left > right) - static_cast<int>(left < right);
    }

    template<class Signed, class Int>
    static Signed narrow(Int value) noexcept
    {
        using Unsigned = typename std::make_unsigned<Signed>::type;
        const auto bits = static_cast<Unsigned>(value);
        if (bits <= static_cast<Unsigned>((std::numeric_limits<Signed>::max)())) {
            return static_cast<Signed>(bits);
        }
        const auto complement = static_cast<Unsigned>(~bits);
        return static_cast<Signed>(-1 - static_cast<Signed>(complement));
    }

    template<class Float>
    static Float toFloat(std::int64_t value) noexcept
    {
        static_assert(std::numeric_limits<Float>::is_iec559, "Java requires IEEE floating point");
        constexpr std::uint64_t mantissaLimit =
            std::uint64_t{1} << std::numeric_limits<Float>::digits;
        const auto bits = static_cast<std::uint64_t>(value);
        const auto magnitude = value < 0 ? std::uint64_t{0} - bits : bits;

        auto significand = magnitude;
        int shift = 0;
        while (significand >= mantissaLimit) {
            significand >>= 1;
            ++shift;
        }
        if (shift != 0) {
            // Round halfway values to even before the exact floating-point conversion.
            const auto remainder = magnitude - (significand << shift);
            const auto halfway = std::uint64_t{1} << (shift - 1);
            if (remainder > halfway || (remainder == halfway && (significand & 1) != 0)) {
                ++significand;
            }
        }
        const auto rounded = std::ldexp(static_cast<Float>(significand), shift);
        return value < 0 ? -rounded : rounded;
    }

private:
    static bool validRadix(int radix) noexcept
    {
        return radix >= Character::MIN_RADIX && radix <= Character::MAX_RADIX;
    }
};

} // namespace

NumberFormatException::~NumberFormatException() = default;

Number::~Number() = default;

std::int8_t Number::byteValue() const
{
    return NumericSupport::narrow<std::int8_t>(intValue());
}

std::int16_t Number::shortValue() const
{
    return NumericSupport::narrow<std::int16_t>(intValue());
}

constexpr std::int32_t Integer::MIN_VALUE;
constexpr std::int32_t Integer::MAX_VALUE;
constexpr int Integer::SIZE;
constexpr int Integer::BYTES;
constexpr std::int64_t Long::MIN_VALUE;
constexpr std::int64_t Long::MAX_VALUE;
constexpr int Long::SIZE;
constexpr int Long::BYTES;

Integer::Integer(std::int32_t value) noexcept : value_(value) {}

std::int32_t Integer::intValue() const noexcept
{
    return value_;
}

std::int64_t Integer::longValue() const noexcept
{
    return value_;
}

float Integer::floatValue() const noexcept
{
    return NumericSupport::toFloat<float>(value_);
}

double Integer::doubleValue() const noexcept
{
    return value_;
}

std::u16string Integer::toString() const
{
    return toString(value_);
}

bool Integer::equals(const Object& other) const noexcept
{
    const auto* boxed = dynamic_cast<const Integer*>(&other);
    return boxed != nullptr && value_ == boxed->value_;
}

int Integer::compareTo(const Integer& other) const noexcept
{
    return compare(value_, other.value_);
}

std::int32_t Integer::hashCode() const noexcept
{
    return hashCode(value_);
}

std::int32_t Integer::parseInt(const char16_t* text, int radix)
{
    return NumericSupport::parse<std::int32_t>(text, radix);
}

std::int32_t Integer::parseInt(const std::u16string& text, int radix)
{
    return NumericSupport::parse<std::int32_t>(text.data(), text.size(), radix);
}

std::u16string Integer::toString(std::int32_t value, int radix)
{
    return NumericSupport::format(value, radix);
}

int Integer::compare(std::int32_t left, std::int32_t right) noexcept
{
    return NumericSupport::compare(left, right);
}

std::int32_t Integer::hashCode(std::int32_t value) noexcept
{
    return value;
}

Long::Long(std::int64_t value) noexcept : value_(value) {}

std::int32_t Long::intValue() const noexcept
{
    return NumericSupport::narrow<std::int32_t>(value_);
}

std::int64_t Long::longValue() const noexcept
{
    return value_;
}

float Long::floatValue() const noexcept
{
    return NumericSupport::toFloat<float>(value_);
}

double Long::doubleValue() const noexcept
{
    return NumericSupport::toFloat<double>(value_);
}

std::u16string Long::toString() const
{
    return toString(value_);
}

bool Long::equals(const Object& other) const noexcept
{
    const auto* boxed = dynamic_cast<const Long*>(&other);
    return boxed != nullptr && value_ == boxed->value_;
}

int Long::compareTo(const Long& other) const noexcept
{
    return compare(value_, other.value_);
}

std::int32_t Long::hashCode() const noexcept
{
    return hashCode(value_);
}

std::int64_t Long::parseLong(const char16_t* text, int radix)
{
    return NumericSupport::parse<std::int64_t>(text, radix);
}

std::int64_t Long::parseLong(const std::u16string& text, int radix)
{
    return NumericSupport::parse<std::int64_t>(text.data(), text.size(), radix);
}

std::u16string Long::toString(std::int64_t value, int radix)
{
    return NumericSupport::format(value, radix);
}

int Long::compare(std::int64_t left, std::int64_t right) noexcept
{
    return NumericSupport::compare(left, right);
}

std::int32_t Long::hashCode(std::int64_t value) noexcept
{
    const auto bits = static_cast<std::uint64_t>(value);
    return NumericSupport::narrow<std::int32_t>(bits ^ (bits >> 32));
}

} // namespace lang
} // namespace java
} // namespace jcl
