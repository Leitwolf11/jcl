// SPDX-FileCopyrightText: 2026 JCL's Contributors
// SPDX-License-Identifier: GPL-2.0-only WITH Classpath-exception-2.0

#ifndef JCL_JAVA_LANG_NUMBER_HPP
#define JCL_JAVA_LANG_NUMBER_HPP

#include <cstdint>
#include <jcl/export.hpp>

namespace jcl {
namespace java {
namespace lang {

/// Abstract base class for Java SE numeric wrapper types.
class JCL_API Number {
public:
    virtual ~Number();

    virtual std::int32_t intValue() const = 0;
    virtual std::int64_t longValue() const = 0;
    virtual float floatValue() const = 0;
    virtual double doubleValue() const = 0;

    /// Returns the low eight bits of intValue() as a signed Java byte.
    virtual std::int8_t byteValue() const;

    /// Returns the low sixteen bits of intValue() as a signed Java short.
    virtual std::int16_t shortValue() const;
};

} // namespace lang
} // namespace java
} // namespace jcl

#endif
