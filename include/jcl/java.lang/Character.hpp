// SPDX-FileCopyrightText: 2026 JCL's Contributors
// SPDX-License-Identifier: GPL-2.0-only WITH Classpath-exception-2.0

#ifndef JCL_JAVA_LANG_CHARACTER_HPP
#define JCL_JAVA_LANG_CHARACTER_HPP

#include <cstdint>
#include <jcl/java.lang/Comparable.hpp>
#include <jcl/java.lang/Object.hpp>

namespace jcl {
namespace java {
namespace lang {

/// Java SE wrapper for a UTF-16 code unit; digit conversion uses Unicode 13.0.
class JCL_API Character final : public Object, public Comparable<Character> {
public:
    explicit Character(char16_t value) noexcept;

    static constexpr int MIN_RADIX = 2;
    static constexpr int MAX_RADIX = 36;

    /// Returns the digit value in radix, or -1 for invalid input.
    static int digit(std::int32_t codePoint, int radix) noexcept;

    /// Returns a lowercase ASCII digit, or U+0000 for invalid input.
    static char16_t forDigit(int digit, int radix) noexcept;

    char16_t charValue() const noexcept;
    std::u16string toString() const override;
    using Object::equals;
    bool equals(const Object& other) const noexcept override;
    int compareTo(const Character& other) const noexcept override;
    std::int32_t hashCode() const noexcept override;

private:
    static int digitValue(std::int32_t codePoint) noexcept;
    char16_t value_;
};

} // namespace lang
} // namespace java
} // namespace jcl

#endif
