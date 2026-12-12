/**
 * This file has no copyright assigned and is placed in the Public Domain.
 * This file is part of the mingw-w64 runtime package.
 * No warranty is given; refer to the file DISCLAIMER.PD within this package.
 */

#include <errno.h>
#include <stdio.h>
#include <stdlib.h>
#include <stdarg.h>
#include <winternl.h>

#include "mingw_pformat.h"

/* Mute false-positive gcc warnings for __ms printf functions:
   - unknown conversion type character ‘Z’ in format [-Wformat=]
   - too many arguments for format [-Wformat-extra-args]
*/
#if defined(__GNUC__) && !defined(__clang__)
  #pragma GCC diagnostic ignored "-Wformat="
  #pragma GCC diagnostic ignored "-Wformat-extra-args"
#endif

/* This file is compiled with defines options specially for each msvcr*.dll
 * library and included into the specific import libmsvcr*.a library.
 * Therefore it cannot depend on symbols from libmingwex.a library because of
 * order in which are libraries specified in gcc specs file for final linking.
 * So all mingwex function are passed via pointers to avoid referencing them.
 */
int __cdecl __pformat_stream(typeof(__pformat) *pformat_func, FILE *stream, const APICHAR *fmt, va_list argv)
{
  int retval;

#ifndef _NO_LOCK_UNLOCK

  /* If we have working _lock_file / _unlock_file functions then
   * lock the FILE stream and write multiple times directly to it.
   * This is the best thread-safe method.
   */
  _lock_file( stream );
  retval = pformat_func( PFORMAT_TO_FILE | PFORMAT_NOLIMIT, stream, 0, fmt, argv );
  _unlock_file( stream );

#else /* _NO_LOCK_UNLOCK */

  /* If we do not have working _lock_file / _unlock_file functions then
   * write into temporary string buffer and then write this temporary buffer
   * into the FILE stream, ideally by one call.
   */

  APICHAR *buf;
  int failed_retval = 0;

  retval = pformat_func( 0, NULL, 0, fmt, argv );

  /* pformat_func may fail if the fmt contains wide %Z and its argv has nul chars.
   * PFORMAT_Z_FMT_LEN flag changes behavior of pformat_func to return real length.
   */
  if( retval < 0 )
  {
    failed_retval = retval;
    retval = pformat_func( PFORMAT_Z_FMT_LEN, NULL, 0, fmt, argv );
  }

  if( retval < 0 )
    return retval;

  buf = malloc( ( retval + 1 ) * sizeof( APICHAR ) );
  if( buf == NULL )
  {
    errno = ENOMEM;
    return -1;
  }

  retval = pformat_func( PFORMAT_Z_FMT_LEN, buf, ( retval + 1 ), fmt, argv );
  if( retval >= 0 )
  {
 #ifndef _NO_FMT_Z

    /* If we have support for %Z format then use it for printing the whole
     * temporary string buffer via one fprintf call. %Z format is for printing
     * counted strings with all nul chars. fprintf is internally thread safe.
     */
  #ifdef __BUILD_WIDEAPI
    UNICODE_STRING s;
  #else
    ANSI_STRING s;
  #endif
    s.MaximumLength = s.Length = retval * sizeof( APICHAR );
    s.Buffer = buf;
  #ifdef __BUILD_WIDEAPI
    retval = __ms_fwprintf( stream, L"%wZ", &s );
  #else
    retval = __ms_fprintf( stream, "%hZ", &s );
  #endif

 #else /* _NO_FMT_Z */

    /* If we do not have support for %Z format then use repeated fprintf calls
     * for printing non-null sub-strings from the temporary string buffer and
     * repeated fputc calls for printing nul chars which are in between.
     * In most cases the temporary string buffer would not contain nul chars,
     * so it would be printed by one fprintf call which is thread safe.
     * In case the temporary string buffer contains nul chars then at those nul
     * chars, this output could be intermixed with output from other threads.
     *
     * It seems that there is no other MS CRT FILE* stream function which can
     * print string with nul characters and correctly process encoding mode.
     */
    int length = retval;
    int pos = 0;

    buf[retval] = 0; /* pformat_func never puts nul term char */

    while( 1 )
    {
      while( pos < length && !buf[pos] )
      {
  #ifdef __BUILD_WIDEAPI
        retval = fputwc( L'\0', stream );
  #else
        retval = fputc( '\0', stream );
  #endif
        if( retval < 0 )
          break;
        pos++;
      }

      if( pos >= length )
      {
        retval = pos;
        break;
      }

  #ifdef __BUILD_WIDEAPI
      retval = __ms_fwprintf( stream, L"%ls", buf + pos );
  #else
      retval = __ms_fprintf( stream, "%s", buf + pos );
  #endif
      if( retval < 0 )
        break;
      pos += retval;

      if( pos >= length || retval == 0 )
      {
        retval = pos;
        break;
      }
    }

 #endif /* _NO_FMT_Z */
  }

  free( buf );

  if( failed_retval < 0 )
    retval = failed_retval;

#endif /* _NO_LOCK_UNLOCK */

  return retval;
}
