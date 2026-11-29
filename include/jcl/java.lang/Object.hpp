// SPDX-FileCopyrightText: 2026 JCL's Contributors
// SPDX-License-Identifier: GPL-2.0-only WITH Classpath-exception-2.0

#ifndef JCL_JAVA_LANG_OBJECT_HPP
#define JCL_JAVA_LANG_OBJECT_HPP

#include <cstddef>
#include <cstdint>
#include <jcl/export.hpp>
#include <string>

namespace jcl {
namespace java {
namespace lang {

/// Common root of JCL object types.
class JCL_API Object {
public:
    virtual ~Object();

    /// Compares object identity unless a subclass supplies value equality.
    virtual bool equals(const Object& other) const noexcept;
    bool equals(std::nullptr_t) const noexcept { return false; }

    virtual std::int32_t hashCode() const noexcept;
    virtual std::u16string toString() const;

protected:
    /// Default toString() uses this Java class name; custom subclasses can override it.
    virtual const char16_t* className() const noexcept;
};

} // namespace lang
} // namespace java
} // namespace jcl

#endif
