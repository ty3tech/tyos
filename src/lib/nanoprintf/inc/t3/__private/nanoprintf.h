/* nanoprintf @NPF_VERSION@: a tiny embeddable printf replacement written in C.
   https://github.com/charlesnicholson/nanoprintf
   charles.nicholson+nanoprintf@gmail.com
   dual-licensed under 0bsd and unlicense, take your pick. see eof for details. */

#ifndef NPF_H_INCLUDED
#define NPF_H_INCLUDED

#ifdef NANOPRINTF_CONFIG_FILE
#include NANOPRINTF_CONFIG_FILE
#endif

#include <stdarg.h>
#include <stddef.h>

typedef void (*npf_putc)(int c, void *ctx);

// Define this to fully sandbox nanoprintf inside of a translation unit.
#ifdef NANOPRINTF_VISIBILITY_STATIC
  #define NPF_VISIBILITY static
#else
  #define NPF_VISIBILITY extern
#endif

#if defined(__clang__) || defined(__GNUC__) || defined(__GNUG__)
  #define NPF_PRINTF_ATTR(FORMAT_INDEX, VARGS_INDEX) \
    __attribute__((format(printf, FORMAT_INDEX, VARGS_INDEX)))
#else
  #define NPF_PRINTF_ATTR(FORMAT_INDEX, VARGS_INDEX)
#endif

#if defined(NANOPRINTF_USE_FLOAT_SINGLE_PRECISION) && \
    (NANOPRINTF_USE_FLOAT_SINGLE_PRECISION == 1)
#define NPF_PRINTF_SP_ATTR NPF_PRINTF_ATTR(3, 0)
#define NPF_MAP_ARGS(...) NPF__MAP(NPF__WRAP, __VA_ARGS__)
typedef struct { float val; } npf_float_t;
#define npf_snprintf_  npf_snprintf_sp_
#define npf_pprintf_   npf_pprintf_sp_
#define npf_vsnprintf  npf_vsnprintf_sp
#define npf_vpprintf   npf_vpprintf_sp
#define npf_wsnprintf_ npf_wsnprintf_sp_
#define npf_vwsnprintf npf_vwsnprintf_sp
#else
#define NPF_PRINTF_SP_ATTR NPF_PRINTF_ATTR(3, 4)
#define NPF_MAP_ARGS(...) __VA_ARGS__
#endif

#if !defined(__cplusplus) && \
    defined(__STDC_VERSION__) && (__STDC_VERSION__ >= 199901L)
#define NPF_RESTRICT restrict
#elif defined(__GNUC__) || defined(_MSC_VER)
#define NPF_RESTRICT __restrict
#else
#define NPF_RESTRICT
#endif

#ifdef __cplusplus
extern "C" {
#endif

NPF_VISIBILITY int npf_snprintf_(char * NPF_RESTRICT buffer,
                                 size_t bufsz,
                                 const char * NPF_RESTRICT format, ...)
                                 NPF_PRINTF_SP_ATTR;

NPF_VISIBILITY int npf_pprintf_(npf_putc pc,
                                void * NPF_RESTRICT pc_ctx,
                                char const * NPF_RESTRICT format, ...)
                                NPF_PRINTF_SP_ATTR;

// Public API

// The npf_ functions all return the number of bytes required to express the
// fully-formatted string, not including the null terminator character.
// The npf_ functions do not return negative values: they never convert wide
// characters to multibyte, so encoding errors are impossible.

#define npf_snprintf(buf, sz, ...) npf_snprintf_((buf), (sz), NPF_MAP_ARGS(__VA_ARGS__))
#define npf_pprintf(pc, ctx, ...) npf_pprintf_((pc), (ctx), NPF_MAP_ARGS(__VA_ARGS__))

NPF_VISIBILITY int npf_vsnprintf(char * NPF_RESTRICT buffer,
                                 size_t bufsz,
                                 char const * NPF_RESTRICT format,
                                 va_list vlist) NPF_PRINTF_ATTR(3, 0);

NPF_VISIBILITY int npf_vpprintf(npf_putc pc,
                                void * NPF_RESTRICT pc_ctx,
                                char const * NPF_RESTRICT format,
                                va_list vlist) NPF_PRINTF_ATTR(3, 0);

#if defined(NANOPRINTF_USE_WIDE_FORMAT_SPECIFIERS) && \
    (NANOPRINTF_USE_WIDE_FORMAT_SPECIFIERS == 1)
// wchar_t is a keyword in C++, and clang's -Wc++-keyword flags the name in C.
#if defined(__cplusplus) || !defined(__WCHAR_TYPE__)
  typedef wchar_t npf_wchar_t;
#else
  typedef __WCHAR_TYPE__ npf_wchar_t;
#endif

// npf_snprintf into a wchar_t buffer, such as a UEFI CHAR16 one. The format string
// stays narrow; bufsz and the return value count wchar_t elements, not bytes.
NPF_VISIBILITY int npf_wsnprintf_(npf_wchar_t * NPF_RESTRICT buffer,
                                  size_t bufsz,
                                  char const * NPF_RESTRICT format, ...)
                                  NPF_PRINTF_SP_ATTR;

#define npf_wsnprintf(buf, sz, ...) npf_wsnprintf_((buf), (sz), NPF_MAP_ARGS(__VA_ARGS__))

NPF_VISIBILITY int npf_vwsnprintf(npf_wchar_t * NPF_RESTRICT buffer,
                                  size_t bufsz,
                                  char const * NPF_RESTRICT format,
                                  va_list vlist) NPF_PRINTF_ATTR(3, 0);
#endif

#ifdef __cplusplus
}
#endif

#endif // NPF_H_INCLUDED
