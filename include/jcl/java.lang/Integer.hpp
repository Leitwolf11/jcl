// SPDX-FileCopyrightText: 2026 JCL's Contributors
// SPDX-License-Identifier: GPL-2.0-only WITH Classpath-exception-2.0

#ifndef JCL_JAVA_LANG_INTEGER_HPP
#define JCL_JAVA_LANG_INTEGER_HPP

#include <cstdint>
#include <jcl/java.lang/Comparable.hpp>
#include <jcl/java.lang/Exceptions.hpp>
#include <jcl/java.lang/Number.hpp>
#include <limits>
#include <string>

namespace jcl {
namespace java {
namespace lang {

/// Java SE wrapper for a signed 32-bit value.
class JCL_API Integer final : public Object, public Number, public Comparable<Integer> {
public:
    explicit Integer(std::int32_t value) noexcept;

    static constexpr std::int32_t MIN_VALUE = (std::numeric_limits<std::int32_t>::min)();
    static constexpr std::int32_t MAX_VALUE = (std::numeric_limits<std::int32_t>::max)();
    static constexpr int SIZE = 32;
    static constexpr int BYTES = 4;

    std::int32_t intValue() const noexcept override;
    std::int64_t longValue() const noexcept override;
    float floatValue() const noexcept override;
    double doubleValue() const noexcept override;
    std::u16string toString() const override;
    using Object::equals;
    bool equals(const Object& other) const noexcept override;
    int compareTo(const Integer& other) const noexcept override;
    std::int32_t hashCode() const noexcept override;

    /// Parses signed UTF-16 text. Throws NumberFormatException on invalid input or overflow.
    static std::int32_t parseInt(const char16_t* text, int radix = 10);
    static std::int32_t parseInt(const std::u16string& text, int radix = 10);

    /// Formats value using radix, falling back to decimal for an invalid radix.
    static std::u16string toString(std::int32_t value, int radix = 10);
    static int compare(std::int32_t left, std::int32_t right) noexcept;
    static std::int32_t hashCode(std::int32_t value) noexcept;

private:
    std::int32_t value_;
};

} // namespace lang
} // namespace java
} // namespace jcl

#endif
