/**
 * This file has no copyright assigned and is placed in the Public Domain.
 * This file is part of the mingw-w64 runtime package.
 * No warranty is given; refer to the file DISCLAIMER.PD within this package.
 */

#include <string.h>
#include <errno.h>

static errno_t __cdecl emu_wcscat_s(wchar_t *dst, rsize_t dst_size, const wchar_t *src)
{
  rsize_t off, i;

  if (!dst || !dst_size) {
    errno = EINVAL;
    return EINVAL;
  }

  if (!src) {
    dst[0] = L'\0';
    errno = EINVAL;
    return EINVAL;
  }

  for (off = 0; off < dst_size && dst[off]; off++);

  if (off >= dst_size) {
    dst[0] = L'\0';
    errno = EINVAL;
    return EINVAL;
  }

  for (i = 0; off+i < dst_size && src[i]; i++)
    dst[off+i] = src[i];

  if (off+i >= dst_size) {
    dst[0] = L'\0';
    errno = ERANGE;
    return ERANGE;
  }

  dst[off+i] = L'\0';
  return 0;
}

#define RETT errno_t
#define FUNC wcscat_s
#define ARGS wchar_t *dst, rsize_t dst_size, const wchar_t *src
#define CALL dst, dst_size, src
#include "msvcrt_or_emu_glue.h"
