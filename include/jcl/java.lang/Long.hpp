// SPDX-FileCopyrightText: 2026 JCL's Contributors
// SPDX-License-Identifier: GPL-2.0-only WITH Classpath-exception-2.0

#ifndef JCL_JAVA_LANG_LONG_HPP
#define JCL_JAVA_LANG_LONG_HPP

#include <cstdint>
#include <jcl/java.lang/Comparable.hpp>
#include <jcl/java.lang/Exceptions.hpp>
#include <jcl/java.lang/Number.hpp>
#include <limits>
#include <string>

namespace jcl {
namespace java {
namespace lang {

/// Java SE wrapper for a signed 64-bit value.
class JCL_API Long final : public Object, public Number, public Comparable<Long> {
public:
    explicit Long(std::int64_t value) noexcept;

    static constexpr std::int64_t MIN_VALUE = (std::numeric_limits<std::int64_t>::min)();
    static constexpr std::int64_t MAX_VALUE = (std::numeric_limits<std::int64_t>::max)();
    static constexpr int SIZE = 64;
    static constexpr int BYTES = 8;

    std::int32_t intValue() const noexcept override;
    std::int64_t longValue() const noexcept override;
    float floatValue() const noexcept override;
    double doubleValue() const noexcept override;
    std::u16string toString() const override;
    using Object::equals;
    bool equals(const Object& other) const noexcept override;
    int compareTo(const Long& other) const noexcept override;
    std::int32_t hashCode() const noexcept override;

    /// Parses signed UTF-16 text. Throws NumberFormatException on invalid input or overflow.
    static std::int64_t parseLong(const char16_t* text, int radix = 10);
    static std::int64_t parseLong(const std::u16string& text, int radix = 10);

    /// Formats value using radix, falling back to decimal for an invalid radix.
    static std::u16string toString(std::int64_t value, int radix = 10);
    static int compare(std::int64_t left, std::int64_t right) noexcept;
    static std::int32_t hashCode(std::int64_t value) noexcept;

private:
    std::int64_t value_;
};

} // namespace lang
} // namespace java
} // namespace jcl

#endif
