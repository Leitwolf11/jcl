// SPDX-FileCopyrightText: 2026 JCL's Contributors
// SPDX-License-Identifier: GPL-2.0-only WITH Classpath-exception-2.0

#ifndef JCL_JAVA_LANG_BYTE_HPP
#define JCL_JAVA_LANG_BYTE_HPP

#include <cstdint>
#include <jcl/java.lang/Comparable.hpp>
#include <jcl/java.lang/Exceptions.hpp>
#include <jcl/java.lang/Number.hpp>
#include <limits>
#include <string>

namespace jcl {
namespace java {
namespace lang {

/// Java SE wrapper for a signed 8-bit value.
class JCL_API Byte final : public Object, public Number, public Comparable<Byte> {
public:
    explicit Byte(std::int8_t value) noexcept;

    static constexpr std::int8_t MIN_VALUE = (std::numeric_limits<std::int8_t>::min)();
    static constexpr std::int8_t MAX_VALUE = (std::numeric_limits<std::int8_t>::max)();
    static constexpr int SIZE = 8;
    static constexpr int BYTES = 1;

    std::int8_t byteValue() const noexcept override;
    std::int16_t shortValue() const noexcept override;
    std::int32_t intValue() const noexcept override;
    std::int64_t longValue() const noexcept override;
    float floatValue() const noexcept override;
    double doubleValue() const noexcept override;
    std::u16string toString() const override;
    using Object::equals;
    bool equals(const Object& other) const noexcept override;
    int compareTo(const Byte& other) const noexcept override;
    std::int32_t hashCode() const noexcept override;

    /// Parses signed UTF-16 text. Throws NumberFormatException on invalid input or overflow.
    static std::int8_t parseByte(const char16_t* text, int radix = 10);
    static std::int8_t parseByte(const std::u16string& text, int radix = 10);

    static std::u16string toString(std::int8_t value);
    static int compare(std::int8_t left, std::int8_t right) noexcept;
    static std::int32_t hashCode(std::int8_t value) noexcept;

private:
    std::int8_t value_;
};

} // namespace lang
} // namespace java
} // namespace jcl

#endif
