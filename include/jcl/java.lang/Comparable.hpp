// SPDX-FileCopyrightText: 2026 JCL's Contributors
// SPDX-License-Identifier: GPL-2.0-only WITH Classpath-exception-2.0

#ifndef JCL_JAVA_LANG_COMPARABLE_HPP
#define JCL_JAVA_LANG_COMPARABLE_HPP

#include <jcl/export.hpp>

namespace jcl {
namespace java {
namespace lang {

/// Interface for types with a natural ordering.
template<class T>
class JCL_TEMPLATE_API Comparable {
public:
    virtual ~Comparable() = default;

    /// Returns a negative value, zero, or a positive value according to the ordering.
    virtual int compareTo(const T& other) const = 0;
};

} // namespace lang
} // namespace java
} // namespace jcl

#endif
