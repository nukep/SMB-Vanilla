#ifndef SMBCORE_BASE_PUBLIC_H
#define SMBCORE_BASE_PUBLIC_H

#include <stdint.h>
#include <stddef.h>
#include <stdlib.h>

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

// Provide nullptr to compilers before C23
// Source: https://stackoverflow.com/a/76900130

/* C++11 or later? */
#if (defined(__cplusplus) && __cplusplus >= 201103L)
  #include <cstddef>

/* C2x/C23 or later? */
#elif ( defined(__STDC__) &&          \
        defined(__STDC_VERSION__) &&  \
        (__STDC_VERSION__ >= 202000L) )
  #include <stddef.h> /* nullptr_t */

/* pre C23, pre C++11 or non-standard */
#else
  #define nullptr (void*)0
  typedef void* nullptr_t;
#endif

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

// Creates inline helper functions that use the underlying _init() and _deinit() functions with malloc()/free()
// These aren't intended to be exported. Language wrappers can use their own allocator with _init() and _deinit().
#define SMB_API_CREATEDESTROY(struct_name, args, params) \
  static inline struct struct_name * struct_name##_create args { \
    struct struct_name *obj = (struct struct_name*)malloc(struct_name##_sizeof()); \
    if (!struct_name##_init params) { \
      free(obj); \
      return nullptr; \
    } \
    return obj; \
  } \
  \
  static inline void struct_name##_destroy(struct struct_name *obj) { \
    struct_name##_deinit(obj); \
    free(obj); \
  }

#endif
