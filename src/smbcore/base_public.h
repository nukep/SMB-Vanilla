#ifndef SMBCORE_BASE_PUBLIC_H
#define SMBCORE_BASE_PUBLIC_H

#include <stdint.h>
#include <stddef.h>

#ifndef __cplusplus
#include <stdbool.h>
#endif

// Use Rust/Zig style typedefs for integers

typedef uint8_t u8;
typedef uint16_t u16;
typedef uint32_t u32;
typedef uint64_t u64;
typedef int8_t i8;
typedef int16_t i16;
typedef int32_t i32;
typedef int64_t i64;

typedef size_t usize;

#ifdef __has_c_attribute
#  define has_c_attribute(x) __has_c_attribute(x)
#else
#  define has_c_attribute(x) 0
#endif

// Prefer C23-style attributes

#if has_c_attribute(noreturn)
#  define NORETURN [[noreturn]]
#endif

#if has_c_attribute(maybe_unused)
#  define MAYBE_UNUSED [[maybe_unused]]
#endif

#if has_c_attribute(nodiscard)
#  define NODISCARD(message) [[nodiscard(message)]]
#endif

// Ignore if there's no C attribute for it
#ifndef NODISCARD
#  define NODISCARD(message)
#endif

#ifdef _MSC_VER
#  define NOINLINE __declspec(noinline)
#  ifndef NORETURN
#    define NORETURN __declspec(noreturn)
#  endif
#  ifndef MAYBE_UNUSED
#    define MAYBE_UNUSED __pragma(warning(suppress : 4100))
#  endif
#elif __GNUC__
#  define NOINLINE __attribute__((noinline))
#  ifndef NORETURN
#    define NORETURN __attribute__((noreturn))
#  endif
#  ifndef MAYBE_UNUSED
#    define MAYBE_UNUSED __attribute_maybe_unused__
#  endif
#endif

#define SMB_BOOLFUNC NODISCARD("Boolean indicates error state (true if success, false if failure)")

#endif
