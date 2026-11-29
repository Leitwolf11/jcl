// SPDX-FileCopyrightText: 2026 JCL's Contributors
// SPDX-License-Identifier: GPL-2.0-only WITH Classpath-exception-2.0

#ifndef JCL_JAVA_LANG_EXCEPTIONS_HPP
#define JCL_JAVA_LANG_EXCEPTIONS_HPP

#include <jcl/java.lang/Object.hpp>
#include <stdexcept>

namespace jcl {
namespace java {
namespace lang {

/// C++ base for the Java exception hierarchy.
class JCL_API Throwable : public Object, public std::runtime_error {
public:
    using std::runtime_error::runtime_error;

protected:
    const char16_t* className() const noexcept override { return u"java.lang.Throwable"; }
};

class JCL_API Exception : public Throwable {
public:
    using Throwable::Throwable;

protected:
    const char16_t* className() const noexcept override { return u"java.lang.Exception"; }
};

class JCL_API RuntimeException : public Exception {
public:
    using Exception::Exception;

protected:
    const char16_t* className() const noexcept override { return u"java.lang.RuntimeException"; }
};

class JCL_API IllegalArgumentException : public RuntimeException {
public:
    using RuntimeException::RuntimeException;

protected:
    const char16_t* className() const noexcept override { return u"java.lang.IllegalArgumentException"; }
};

class JCL_API NumberFormatException : public IllegalArgumentException {
public:
    using IllegalArgumentException::IllegalArgumentException;
    ~NumberFormatException() override;

protected:
    const char16_t* className() const noexcept override { return u"java.lang.NumberFormatException"; }
};

} // namespace lang
} // namespace java
} // namespace jcl

#endif
