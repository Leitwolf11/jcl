// SPDX-FileCopyrightText: 2026 JCL's Contributors
// SPDX-License-Identifier: GPL-2.0-only WITH Classpath-exception-2.0

#ifndef JCL_EXPORT_HPP
#define JCL_EXPORT_HPP

#if defined(_WIN32)
#  define JCL_TEMPLATE_API
#  if defined(JCL_BUILD_SHARED)
#    define JCL_API __declspec(dllexport)
#  elif defined(JCL_USE_SHARED)
#    define JCL_API __declspec(dllimport)
#  else
#    define JCL_API
#  endif
#else
#  define JCL_API __attribute__((visibility("default")))
#  define JCL_TEMPLATE_API JCL_API
#endif

#endif
