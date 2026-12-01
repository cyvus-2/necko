#pragma once
#include <cinttypes>
#include <cstddef>
#include <cstdint>
#include <cstring>
#include <functional>
#include <prtypes.h>

#if defined(_WIN32) && !defined(XP_WIN)
#  define XP_WIN 1
#elif !defined(_WIN32) && !defined(XP_UNIX)
#  define XP_UNIX 1
#endif
#if defined(__linux__) && !defined(XP_LINUX)
#  define XP_LINUX 1
#endif
#if defined(_WIN32)
#  ifndef FILE_PATH_SEPARATOR
#    define FILE_PATH_SEPARATOR "\\"
#  endif
#  ifndef MOZ_DLL_PREFIX
#    define MOZ_DLL_PREFIX ""
#  endif
#  ifndef MOZ_DLL_SUFFIX
#    define MOZ_DLL_SUFFIX ".dll"
#  endif
#elif defined(__APPLE__)
#  ifndef FILE_PATH_SEPARATOR
#    define FILE_PATH_SEPARATOR "/"
#  endif
#  ifndef MOZ_DLL_PREFIX
#    define MOZ_DLL_PREFIX "lib"
#  endif
#  ifndef MOZ_DLL_SUFFIX
#    define MOZ_DLL_SUFFIX ".dylib"
#  endif
#else
#  ifndef FILE_PATH_SEPARATOR
#    define FILE_PATH_SEPARATOR "/"
#  endif
#  ifndef MOZ_DLL_PREFIX
#    define MOZ_DLL_PREFIX "lib"
#  endif
#  ifndef MOZ_DLL_SUFFIX
#    define MOZ_DLL_SUFFIX ".so"
#  endif
#endif

#ifndef NS_IMETHOD
#  define NS_IMETHOD virtual nsresult
#  define NS_IMETHOD_(type) virtual type
#  define NS_IMETHODIMP nsresult
#  define NS_IMETHODIMP_(type) type
#endif

#define NS_LIKELY(x) __builtin_expect(!!(x), 1)
#define NS_UNLIKELY(x) __builtin_expect(!!(x), 0)
#define MOZ_LIKELY(x) NS_LIKELY(x)
#define MOZ_UNLIKELY(x) NS_UNLIKELY(x)
#define NS_WARN_IF(cond) (bool(cond))

#define MOZ_ALWAYS_INLINE inline
#define MOZ_NEVER_INLINE __attribute__((noinline))
#define MOZ_FALLTHROUGH [[fallthrough]]
#define MOZ_MUST_USE [[nodiscard]]
#define MOZ_NO_UNIQUE_ADDRESS
#define MOZ_NON_OWNING_REF
#define MOZ_OWNING_REF
#define MOZ_UNSAFE_REF(...)
#define MOZ_IMPLICIT
#define MOZ_CAN_RUN_SCRIPT
#define MOZ_CAN_RUN_SCRIPT_BOUNDARY
#define MOZ_GUARDED_BY(...)
#define MOZ_REQUIRES(...)
#define MOZ_EXCLUDES(...)
#define MOZ_CAPABILITY(...)
#define MOZ_CAPABILITY_ACQUIRE(...)
#define MOZ_CAPABILITY_RELEASE(...)
#define MOZ_NO_THREAD_SAFETY_ANALYSIS
#define MOZ_SCOPED_CAPABILITY
#define MOZ_ANNOTATED
#define MOZ_FORMAT_PRINTF(a, b)
#define MOZ_STACK_CLASS
#define MOZ_RAII
#define MOZ_NON_MEMMOVABLE
#define MOZ_INHERIT_TYPE_ANNOTATIONS_FROM_TEMPLATE_ARGS
#define MOZ_NO_DANGLING_ON_TEMPORARIES
#define MOZ_LIFETIME_BOUND
#define MOZ_COLD
#define MOZ_RUNINIT
#define MOZ_CONSTINIT
#define MOZ_EXPORT
#define MOZ_IMPORT_API
#define NS_EXPORT
#define NS_NO_VTABLE
#define NS_CALLBACK(_name, _func) _name _func

#define NS_ABORT_OOM(sz) std::abort()
#include "mozilla/Assertions.h"
#include "mozilla/Casting.h"
#include "mozilla/CheckedInt.h"
#include "nsError.h"
