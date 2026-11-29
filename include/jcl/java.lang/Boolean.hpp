// SPDX-FileCopyrightText: 2026 JCL's Contributors
// SPDX-License-Identifier: GPL-2.0-only WITH Classpath-exception-2.0

#ifndef JCL_JAVA_LANG_BOOLEAN_HPP
#define JCL_JAVA_LANG_BOOLEAN_HPP

#include <jcl/java.lang/Comparable.hpp>
#include <jcl/java.lang/Object.hpp>
#include <string>

namespace jcl {
namespace java {
namespace lang {

/// Java SE wrapper for a boolean value.
class JCL_API Boolean final : public Object, public Comparable<Boolean> {
public:
    explicit Boolean(bool value) noexcept;

    /// Returns true only for "true" (case-insensitive); nullptr is false.
    static bool parseBoolean(const char16_t* text) noexcept;
    static bool parseBoolean(const std::u16string& text) noexcept;
    static std::u16string toString(bool value);
    static int compare(bool left, bool right) noexcept;
    static std::int32_t hashCode(bool value) noexcept;

    bool booleanValue() const noexcept;
    std::u16string toString() const override;
    using Object::equals;
    bool equals(const Object& other) const noexcept override;
    int compareTo(const Boolean& other) const noexcept override;
    std::int32_t hashCode() const noexcept override;

private:
    static bool isTrue(const char16_t* text, std::size_t length) noexcept;
    bool value_;
};

} // namespace lang
} // namespace java
} // namespace jcl

#endif
