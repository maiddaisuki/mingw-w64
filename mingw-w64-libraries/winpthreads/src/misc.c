/*
   Copyright (c) 2011-2016, 2026 mingw-w64 project

   Permission is hereby granted, free of charge, to any person obtaining a
   copy of this software and associated documentation files (the "Software"),
   to deal in the Software without restriction, including without limitation
   the rights to use, copy, modify, merge, publish, distribute, sublicense,
   and/or sell copies of the Software, and to permit persons to whom the
   Software is furnished to do so, subject to the following conditions:

   The above copyright notice and this permission notice shall be included in
   all copies or substantial portions of the Software.

   THE SOFTWARE IS PROVIDED "AS IS", WITHOUT WARRANTY OF ANY KIND, EXPRESS OR
   IMPLIED, INCLUDING BUT NOT LIMITED TO THE WARRANTIES OF MERCHANTABILITY,
   FITNESS FOR A PARTICULAR PURPOSE AND NONINFRINGEMENT. IN NO EVENT SHALL THE
   AUTHORS OR COPYRIGHT HOLDERS BE LIABLE FOR ANY CLAIM, DAMAGES OR OTHER
   LIABILITY, WHETHER IN AN ACTION OF CONTRACT, TORT OR OTHERWISE, ARISING
   FROM, OUT OF OR IN CONNECTION WITH THE SOFTWARE OR THE USE OR OTHER
   DEALINGS IN THE SOFTWARE.
*/

#include "misc.h"

#include <stdlib.h> /* free, malloc */

#define WIN32_LEAN_AND_MEAN
#include <windows.h>

#if WINPTHREADS_WINNT <= WINPTHREADS_WINNT_WIN10 || WINPTHREADS_WIN9X
#define RUNTIME_CHECKS
#endif

/**
 * Function type corrsponding to `CreateEventW`.
 */
typedef HANDLE (WINAPI *FuncCreateEventW) (LPSECURITY_ATTRIBUTES, BOOL, BOOL, LPCWSTR);

/**
 * Function type corrsponding to `CreateMutexW`.
 */
typedef HANDLE (WINAPI *FuncCreateMutexW) (LPSECURITY_ATTRIBUTES, BOOL, LPCWSTR);

/**
 * Function type corrsponding to `CreateSemaphoreW`.
 */
typedef HANDLE (WINAPI *FuncCreateSemaphoreW) (LPSECURITY_ATTRIBUTES, LONG, LONG, LPCWSTR);

/**
 * Function type corresponding to `GetHandleInformation`.
 */
typedef BOOL (WINAPI *FuncGetHandleInformation) (HANDLE, LPDWORD);

/**
 * Function type corrsponding to `CreateEventExW`.
 */
typedef HANDLE (WINAPI *FuncCreateEventExW) (LPSECURITY_ATTRIBUTES, LPCWSTR, DWORD, DWORD);

/**
 * Function type corrsponding to `CreateMutexExW`.
 */
typedef HANDLE (WINAPI *FuncCreateMutexExW) (LPSECURITY_ATTRIBUTES, LPCWSTR, DWORD, DWORD);

/**
 * Function type corrsponding to `CreateSemaphoreExW`.
 */
typedef HANDLE (WINAPI *FuncCreateSemaphoreExW) (LPSECURITY_ATTRIBUTES, LONG, LONG, LPCWSTR, DWORD, DWORD);

/**
 * Function type corresponding to `WaitOnAddress`.
 */
typedef BOOL (WINAPI *FuncWaitOnAddress) (VOID volatile *, VOID *, SIZE_T, DWORD);

/**
 * Function type corresponding to `WakeByAddressSingle` and `WakeByAddressAll`.
 */
typedef VOID (WINAPI *FuncWakeByAddress) (VOID *);

/**
 * Function type corresponding to `SetThreadDescription`.
 */
typedef HRESULT (WINAPI *FuncSetThreadDescription) (HANDLE, PCWSTR);

#if WINPTHREADS_WIN9X
/**
 * Replacement for `CreateEventW` for Win9x;
 * a simple wrapper around `CreateEventA`.
 */
static HANDLE WINAPI WinpthreadsCreateEventW (LPSECURITY_ATTRIBUTES, BOOL, BOOL, LPCWSTR);

/**
 * Replacement for `CreateMutexW` for Win9x;
 * a simple wrapper around `CreateMutexA`.
 */
static HANDLE WINAPI WinpthreadsCreateMutexW (LPSECURITY_ATTRIBUTES, BOOL, LPCWSTR);

/**
 * Replacement for `CreateSemaphoreW` for Win9x;
 * a simple wrapper around `CreateSemaphoreA`.
 */
static HANDLE WINAPI WinpthreadsCreateSemaphoreW (LPSECURITY_ATTRIBUTES, LONG, LONG, LPCWSTR);
#endif

#if WINPTHREADS_WINNT < WINPTHREADS_WINNT_NT_3_5
/**
 * Replacement for `GetHandleInformation`;
 * a simple stub that always fails.
 */
static BOOL WINAPI WinpthreadsGetHandleInformation (HANDLE handle, LPDWORD flags) {
  SetLastError (ERROR_CALL_NOT_IMPLEMENTED);
  return FALSE;
  UNREFERENCED_PARAMETER (handle);
  UNREFERENCED_PARAMETER (flags);
}
#endif

#if WINPTHREADS_WINNT < WINPTHREADS_WINNT_VISTA
/**
 * Replacement for `CreateEventExW`;
 * a simple wrapper around `CreateEventW`.
 */
static HANDLE WINAPI WinpthreadsCreateEventExW (LPSECURITY_ATTRIBUTES, LPCWSTR, DWORD, DWORD);

/**
 * Replacement for `CreateMutexExW`;
 * a simple wrapper around `CreateMutexW`.
 */
static HANDLE WINAPI WinpthreadsCreateMutexExW (LPSECURITY_ATTRIBUTES, LPCWSTR, DWORD, DWORD);

/**
 * Replacement for `CreateSemaphoreExW`;
 * a simple wrapper around `CreateSemaphoreW`.
 */
static HANDLE WINAPI WinpthreadsCreateSemaphoreExW (LPSECURITY_ATTRIBUTES, LONG, LONG, LPCWSTR, DWORD, DWORD);
#endif

#if WINPTHREADS_WINNT <= WINPTHREADS_WINNT_WIN10
/**
 * Replacement for `SetThreadDescription`;
 * a simple stub that always fails.
 */
static HRESULT WINAPI WinpthreadsSetThreadDescription (HANDLE handle, PCWSTR description) {
  return HRESULT_FROM_WIN32 (ERROR_CALL_NOT_IMPLEMENTED);
  UNREFERENCED_PARAMETER (handle);
  UNREFERENCED_PARAMETER (description);
}
#endif

#ifdef RUNTIME_CHECKS
/**
 * Functions which are looked up at runtime.
 */
static struct {
#if WINPTHREADS_WIN9X
  /**
   * The Unicode APIs such as `CreateMutexW` are available on Win9x, but always
   * fail `ERROR_CALL_NOT_IMPLEMENTED`; Win9x only supports ANSI APIs.
   *
   * In order to support Win9x, we use wrappers which provide the same
   * interface as Unicode versions, but call ANSI versions underneath.
   *
   * NOTE: currently, we do not use named objects, and so `NULL` is always
   *  passed for the `name` argument; if we ever start using named objects,
   *  these wrappers will be responsible for string conversion from Unicode
   *  to ANSI.
   */
  FuncCreateEventW PtrCreateEventW;
  FuncCreateMutexW PtrCreateMutexW;
  FuncCreateSemaphoreW PtrCreateSemaphoreW;
#endif
#if WINPTHREADS_WINNT < WINPTHREADS_WINNT_NT_3_5
  /**
   * Function `GetHandleInformation` is available since Windows NT 3.5.
   */
  FuncGetHandleInformation PtrGetHandleInformation;
#endif
#if WINPTHREADS_WINNT < WINPTHREADS_WINNT_VISTA
  /**
   * Function `CreateEventExW` is available since Windows Vista.
   */
  FuncCreateEventExW PtrCreateEventExW;
  /**
   * Function `CreateMutexExW` is available since Windows Vista.
   */
  FuncCreateMutexExW PtrCreateMutexExW;
  /**
   * Function `CreateSemaphoreExW` is available since Windows Vista.
   */
  FuncCreateSemaphoreExW PtrCreateSemaphoreExW;
#endif
  /**
   * Functions `WaitOnAddress`, `WakeByAddressSingle` and `WakeByAddressAll`
   * are available since Windows 8.
   */
#if !WINPTHREADS_DEFAULT_FEATURE_WAIT_ON_ADDRESS
  FuncWaitOnAddress PtrWaitOnAddress;
  FuncWakeByAddress PtrWakeByAddressSingle;
  FuncWakeByAddress PtrWakeByAddressAll;
#endif
#if WINPTHREADS_WINNT <= WINPTHREADS_WINNT_WIN10
  /**
   * Function `SetThreadDescription` is available since Windows 10 1607.
   */
  FuncSetThreadDescription PtrSetThreadDescription;
#endif
} WinpthreadsApi = {
#if WINPTHREADS_WIN9X
  .PtrCreateEventW     = CreateEventW,
  .PtrCreateMutexW     = CreateMutexW,
  .PtrCreateSemaphoreW = CreateSemaphoreW,
#endif
#if WINPTHREADS_WINNT < WINPTHREADS_WINNT_VISTA
  .PtrCreateEventExW     = WinpthreadsCreateEventExW,
  .PtrCreateMutexExW     = WinpthreadsCreateMutexExW,
  .PtrCreateSemaphoreExW = WinpthreadsCreateSemaphoreExW,
#endif
};

#if WINPTHREADS_WIN9X
#define CreateEventW     WinpthreadsApi.PtrCreateEventW
#define CreateMutexW     WinpthreadsApi.PtrCreateMutexW
#define CreateSemaphoreW WinpthreadsApi.PtrCreateSemaphoreW
#endif

#if WINPTHREADS_WINNT < WINPTHREADS_WINNT_NT_3_5
#define GetHandleInformation WinpthreadsApi.PtrGetHandleInformation
#endif

#if WINPTHREADS_WINNT < WINPTHREADS_WINNT_VISTA
#define CreateEventExW     WinpthreadsApi.PtrCreateEventExW
#define CreateMutexExW     WinpthreadsApi.PtrCreateMutexExW
#define CreateSemaphoreExW WinpthreadsApi.PtrCreateSemaphoreExW
#endif

#if !WINPTHREADS_DEFAULT_FEATURE_WAIT_ON_ADDRESS
#define WaitOnAddress       WinpthreadsApi.PtrWaitOnAddress
#define WakeByAddressSingle WinpthreadsApi.PtrWakeByAddressSingle
#define WakeByAddressAll    WinpthreadsApi.PtrWakeByAddressAll
#endif

#if WINPTHREADS_WINNT <= WINPTHREADS_WINNT_WIN10
#define SetThreadDescription WinpthreadsApi.PtrSetThreadDescription
#endif
#endif /* RUNTIME_CHECKS */

#if WINPTHREADS_WIN9X
static HANDLE WINAPI WinpthreadsCreateEventW (LPSECURITY_ATTRIBUTES securityAttributes, BOOL manualReset, BOOL initialSet, LPCWSTR name) {
  return CreateEventA (securityAttributes, manualReset, initialSet, NULL);
  UNREFERENCED_PARAMETER (name);
}

static HANDLE WINAPI WinpthreadsCreateMutexW (LPSECURITY_ATTRIBUTES securityAttributes, BOOL initialOwner, LPCWSTR name) {
  return CreateMutexA (securityAttributes, initialOwner, NULL);
  UNREFERENCED_PARAMETER (name);
}

static HANDLE WINAPI WinpthreadsCreateSemaphoreW (LPSECURITY_ATTRIBUTES securityAttributes, LONG initialCount, LONG maximumCount, LPCWSTR name) {
  return CreateSemaphoreA (securityAttributes, initialCount, maximumCount, NULL);
  UNREFERENCED_PARAMETER (name);
}
#endif

#if WINPTHREADS_WINNT < WINPTHREADS_WINNT_VISTA
static HANDLE WINAPI WinpthreadsCreateEventExW (LPSECURITY_ATTRIBUTES securityAttributes, LPCWSTR name, DWORD flags, DWORD desiredAccess) {
  BOOL manualReset = !!(flags & CREATE_EVENT_MANUAL_RESET);
  BOOL initialSet  = !!(flags & CREATE_EVENT_INITIAL_SET);
  return CreateEventW (securityAttributes, manualReset, initialSet, name);
  UNREFERENCED_PARAMETER (desiredAccess);
}

static HANDLE WINAPI WinpthreadsCreateMutexExW (LPSECURITY_ATTRIBUTES securityAttributes, LPCWSTR name, DWORD flags, DWORD desiredAccess) {
  BOOL initialOwner = !!(flags & CREATE_MUTEX_INITIAL_OWNER);
  return CreateMutexW (securityAttributes, initialOwner, name);
  UNREFERENCED_PARAMETER (desiredAccess);
}

static HANDLE WINAPI WinpthreadsCreateSemaphoreExW (LPSECURITY_ATTRIBUTES securityAttributes, LONG initialCount, LONG maximumCount, LPCWSTR name, DWORD flags, DWORD desiredAccess) {
  return CreateSemaphoreW (securityAttributes, initialCount, maximumCount, name);
  UNREFERENCED_PARAMETER (flags);
  UNREFERENCED_PARAMETER (desiredAccess);
}
#endif

/**
 * Function type corresponding to `winpthreads_tls`.
 */
typedef unsigned (* FuncWinpthreadsTls) (void);

/**
 * Initialization routine for `winpthreads_tls`
 */
static unsigned WinpthreadsTlsInit (void);

/**
 * Implementation for `winpthreads_tls`.
 */
static unsigned WinpthreadsTls (void);

/**
 * Function type corresponding to `winpthreads_set_thread_description_ansi`.
 */
typedef int (* FuncWinpthreadsSetThreadDescriptionAnsi) (void *, const char *);

#if WINPTHREADS_WINNT <= WINPTHREADS_WINNT_WIN10
/**
 * Stubbed implementation for `winpthreads_set_thread_description_ansi`.
 */
static int WinpthreadsStubSetThreadDescriptionAnsi (void *handle, const char *description) {
  return HRESULT_FROM_WIN32 (ERROR_CALL_NOT_IMPLEMENTED);
  UNREFERENCED_PARAMETER (handle);
  UNREFERENCED_PARAMETER (description);
}
#endif

/**
 * Implementation for `winpthreads_set_thread_description_ansi`.
 */
static int WinpthreadsSetThreadDescriptionAnsi (void *handle, const char *description) {
  HRESULT hr;

  int      bufferSize = 0;
  wchar_t *buffer     = NULL;

  bufferSize = MultiByteToWideChar (CP_ACP, 0, description, -1, buffer, bufferSize);

  if (bufferSize == 0) {
    hr = HRESULT_FROM_WIN32 (GetLastError ());
    goto fail;
  }

  buffer = malloc (bufferSize * sizeof (wchar_t));

  if (buffer == NULL) {
    hr = HRESULT_FROM_WIN32 (ERROR_OUTOFMEMORY);
    goto fail;
  }

  int written = MultiByteToWideChar (CP_ACP, 0, description, -1, buffer, bufferSize);

  if (written == 0) {
    hr = HRESULT_FROM_WIN32 (GetLastError ());
    goto fail_free;
  }

  hr = SetThreadDescription (handle, buffer);

fail_free:
  free (buffer);

fail:
  return hr;
}

/**
 * Implementation based on functions available at runtime.
 */
static struct {
  /**
   * Platform the code is running on.
   *
   * Set to one of the following values:
   *
   * - `VER_PLATFORM_WIN32_NT`; the code is running on Windows NT
   * - `VER_PLATFORM_WIN32_WINDOWS`; the code is running on Windows 9x
   * - `VER_PLATFORM_WIN32s`; the code is running on Win32s (not supported)
   *
   * If the library is built with `WINPTHREADS_WIN9X` defined to zero,
   * it is always set to `VER_PLATFORM_WIN32_NT`.
   */
  int Platform;
  /**
   * Combination of `WINPTHREADS_FEATURE_*` bits describing features
   * available at runtime.
   */
  unsigned Features;
  /**
   * TLS index used by the library.
   */
  unsigned TlsIndex;
  /**
   * Implementation for `winpthreads_tls`.
   *
   * By default, it points to `WinpthreadsTlsInit`, which is used to allocate
   * `TlsIndex`. After `TlsIndex` is allocated, it points to `WinpthreadsTls`,
   * which simply returns `TlsIndex`.
   */
  FuncWinpthreadsTls PtrWinpthreadsTls;
#if WINPTHREADS_WINNT <= WINPTHREADS_WINNT_WIN10
  /**
   * Implementation for `winpthreads_set_thread_description_ansi`.
   */
  FuncWinpthreadsSetThreadDescriptionAnsi PtrWinpthreadsSetThreadDescriptionAnsi;
#endif
} WinpthreadsImpl = {
  .Platform = VER_PLATFORM_WIN32_NT,
  .Features = WINPTHREADS_DEFAULT_FEATURES,
  .TlsIndex = TLS_OUT_OF_INDEXES,
  .PtrWinpthreadsTls = WinpthreadsTlsInit,
};

/**
 * The finalization routine.
 *
 * This function is registered with `atexit` in `winpthreads_init`.
 *
 * When winpthreads is a DLL or is linked statically into another DLL,
 * the callback registered with `atexit` is called when the DLL in question
 * is unloading, after `DllMain` is called with `DLL_PROCESS_DETACH`.
 *
 * This provides us a mechanism to free any resources which may be allocated
 * in `winpthreads_init` and other `*_init` functions.
 *
 * Note that `winpthreads_init` is called before `DllMain` is called with
 * `DLL_PROCESS_ATTACH`; any resources allocated from `winpthreads_init`
 * must be deallocated after `DllMain` is called with `DLL_PROCESS_DETACH`.
 */
static void __cdecl winpthreads_fini (void) {
  if (WinpthreadsImpl.TlsIndex != TLS_OUT_OF_INDEXES) {
    TlsFree (WinpthreadsImpl.TlsIndex);
    WinpthreadsImpl.TlsIndex = TLS_OUT_OF_INDEXES;
  }
}

static void winpthreads_init (void)
{
#if WINPTHREADS_WIN9X
  /**
   * Check the platform we are running on.
   *
   * The high bit of the high word is set for DOS-based Windows systems,
   * that is, Win9x and Win32s.
   *
   * In order to distinguish Win9x from Win32s we check the major version,
   * which is stored in the low byte of the low word.
   */
  DWORD version = GetVersion ();

  if (version & 0x80000000U) {
    if (LOBYTE (LOWORD (version)) >= 4) {
      WinpthreadsImpl.Platform = VER_PLATFORM_WIN32_WINDOWS;
    } else {
      WinpthreadsImpl.Platform = VER_PLATFORM_WIN32s;
    }
  }
#endif

  /**
   * Allocate TLS index if not allocated yet.
   */
  if (WinpthreadsImpl.TlsIndex == TLS_OUT_OF_INDEXES) {
    WinpthreadsImpl.PtrWinpthreadsTls ();
  }

#ifdef RUNTIME_CHECKS
  HMODULE kernel32   = WINPTHREADS_AW (GetModuleHandle) (WINPTHREADS_TEXT ("kernel32.dll"));
  HMODULE kernelbase = WINPTHREADS_AW (GetModuleHandle) (WINPTHREADS_TEXT ("kernelbase.dll"));

#if WINPTHREADS_WINNT < WINPTHREADS_WINNT_NT_3_5
  FuncGetHandleInformation ptrGetHandleInformation = NULL;
#endif
#if WINPTHREADS_WINNT < WINPTHREADS_WINNT_VISTA
  FuncCreateEventExW     ptrCreateEventExW     = NULL;
  FuncCreateMutexExW     ptrCreateMutexExW     = NULL;
  FuncCreateSemaphoreExW ptrCreateSemaphoreExW = NULL;
#endif
#if !WINPTHREADS_DEFAULT_FEATURE_WAIT_ON_ADDRESS
  FuncWaitOnAddress ptrWaitOnAddress       = NULL;
  FuncWakeByAddress ptrWakeByAddressSingle = NULL;
  FuncWakeByAddress ptrWakeByAddressAll    = NULL;
#endif
#if WINPTHREADS_WINNT <= WINPTHREADS_WINNT_WIN10
  FuncSetThreadDescription ptrSetThreadDescription = NULL;
#endif

  if (kernel32 != NULL) {
#if WINPTHREADS_WINNT < WINPTHREADS_WINNT_NT_3_5
    ptrGetHandleInformation = (FuncGetHandleInformation) (UINT_PTR) GetProcAddress (kernel32, "GetHandleInformation");
#endif
#if WINPTHREADS_WINNT < WINPTHREADS_WINNT_VISTA
    ptrCreateEventExW     = (FuncCreateEventExW) (UINT_PTR) GetProcAddress (kernel32, "CreateEventExW");
    ptrCreateMutexExW     = (FuncCreateMutexExW) (UINT_PTR) GetProcAddress (kernel32, "CreateMutexExW");
    ptrCreateSemaphoreExW = (FuncCreateSemaphoreExW) (UINT_PTR) GetProcAddress (kernel32, "CreateSemaphoreExW");
#endif
#if WINPTHREADS_WINNT <= WINPTHREADS_WINNT_WIN10
    ptrSetThreadDescription = (FuncSetThreadDescription) (UINT_PTR) GetProcAddress (kernel32, "SetThreadDescription");
#endif
  }

  if (kernelbase != NULL) {
#if !WINPTHREADS_DEFAULT_FEATURE_WAIT_ON_ADDRESS
    ptrWaitOnAddress       = (FuncWaitOnAddress) (UINT_PTR) GetProcAddress (kernelbase, "WaitOnAddress");
    ptrWakeByAddressSingle = (FuncWakeByAddress) (UINT_PTR) GetProcAddress (kernelbase, "WakeByAddressSingle");
    ptrWakeByAddressAll    = (FuncWakeByAddress) (UINT_PTR) GetProcAddress (kernelbase, "WakeByAddressAll");
#endif
#if WINPTHREADS_WINNT <= WINPTHREADS_WINNT_WIN10
    /**
     * Although `SetThreadDescription` lives in kernel32.dll,
     * on Windows Server 2016, Windows 10 LTSB 2016 and Windows 10 version 1607,
     * it was only available in kernelbase.dll.
     */
    if (ptrSetThreadDescription == NULL) {
      ptrSetThreadDescription = (FuncSetThreadDescription) (UINT_PTR) GetProcAddress (kernelbase, "SetThreadDescription");
    }
#endif
  }

#if WINPTHREADS_WIN9X
  if (WinpthreadsImpl.Platform == VER_PLATFORM_WIN32_WINDOWS) {
    WinpthreadsApi.PtrCreateEventW     = WinpthreadsCreateEventW;
    WinpthreadsApi.PtrCreateMutexW     = WinpthreadsCreateMutexW;
    WinpthreadsApi.PtrCreateSemaphoreW = WinpthreadsCreateSemaphoreW;
  }
#endif

#if WINPTHREADS_WINNT < WINPTHREADS_WINNT_NT_3_5
  if (ptrGetHandleInformation != NULL) {
    WinpthreadsApi.PtrGetHandleInformation = ptrGetHandleInformation;
  } else {
    WinpthreadsApi.PtrGetHandleInformation = WinpthreadsGetHandleInformation;
  }
#endif

#if WINPTHREADS_WINNT < WINPTHREADS_WINNT_VISTA
  if (ptrCreateEventExW != NULL) {
    WinpthreadsApi.PtrCreateEventExW = ptrCreateEventExW;
  }

  if (ptrCreateMutexExW != NULL) {
    WinpthreadsApi.PtrCreateMutexExW = ptrCreateMutexExW;
  }

  if (ptrCreateSemaphoreExW != NULL) {
    WinpthreadsApi.PtrCreateSemaphoreExW = ptrCreateSemaphoreExW;
  }
#endif

#if !WINPTHREADS_DEFAULT_FEATURE_WAIT_ON_ADDRESS
  unsigned haveWaitOnAddress = WINPTHREADS_FEATURE_WAIT_ON_ADDRESS;

  if (ptrWaitOnAddress != NULL) {
    WinpthreadsApi.PtrWaitOnAddress = ptrWaitOnAddress;
  } else {
    haveWaitOnAddress &= ~WINPTHREADS_FEATURE_WAIT_ON_ADDRESS;
  }

  if (ptrWakeByAddressSingle != NULL) {
    WinpthreadsApi.PtrWakeByAddressSingle = ptrWakeByAddressSingle;
  } else {
    haveWaitOnAddress &= ~WINPTHREADS_FEATURE_WAIT_ON_ADDRESS;
  }

  if (ptrWakeByAddressAll != NULL) {
    WinpthreadsApi.PtrWakeByAddressAll = ptrWakeByAddressAll;
  } else {
    haveWaitOnAddress &= ~WINPTHREADS_FEATURE_WAIT_ON_ADDRESS;
  }

  WinpthreadsImpl.Features |= haveWaitOnAddress;
#endif

#if WINPTHREADS_WINNT <= WINPTHREADS_WINNT_WIN10
  if (ptrSetThreadDescription != NULL) {
    WinpthreadsApi.PtrSetThreadDescription                 = ptrSetThreadDescription;
    WinpthreadsImpl.PtrWinpthreadsSetThreadDescriptionAnsi = WinpthreadsSetThreadDescriptionAnsi;
  } else {
    WinpthreadsApi.PtrSetThreadDescription                 = WinpthreadsSetThreadDescription;
    WinpthreadsImpl.PtrWinpthreadsSetThreadDescriptionAnsi = WinpthreadsStubSetThreadDescriptionAnsi;
  }
#endif
#endif /* RUNTIME_CHECKS */

  winpthreads_affinity_init ();
  winpthreads_time_init ();

  if (atexit (winpthreads_fini) != 0) {
    abort ();
  }
}

/* Prevent whole program optimization from discarding the __xc_t variable. */
#if defined(_MSC_VER) && !defined(__clang__)
/* msvc: Tell linker to always include the public symbol for __xc_t variable. */
/* On x86, symbols are prefixed with an underscore. */
#if defined(_M_IX86)
#pragma comment(linker, "/include:___xc_t")
#else
#pragma comment(linker, "/include:__xc_t")
#endif
/* .CRT$XCB to .CRT$XCY is an array of _PVFV pointers.
 * Pick an arbitrary location for our callback. */
#pragma section(".CRT$XCT", long, read)
__declspec(allocate(".CRT$XCT")) const _PVFV __xc_t = winpthreads_init;
#else
/* gcc: Mark __xc_t variable with used attribute. */
__attribute__ ((used, section(".CRT$XCT"))) static const _PVFV __xc_t = winpthreads_init;
#endif

static unsigned WinpthreadsTlsInit (void) {
  DWORD tlsIndex = TlsAlloc ();

  if (tlsIndex != TLS_OUT_OF_INDEXES) {
    /**
     * It is possible that some other thread allocated TLS index before us.
     */
    DWORD oldTlsIndex = (DWORD) InterlockedCompareExchange (
      (LONG *) &WinpthreadsImpl.TlsIndex, (LONG) tlsIndex, (LONG) TLS_OUT_OF_INDEXES
    );

    if (likely (oldTlsIndex == TLS_OUT_OF_INDEXES)) {
      InterlockedExchangePointer ((void **) &WinpthreadsImpl.PtrWinpthreadsTls, WinpthreadsTls);
    } else {
      TlsFree (tlsIndex);
    }
  }

  /**
   * We cannot continue without TLS index.
   */
  if (WinpthreadsImpl.TlsIndex == TLS_OUT_OF_INDEXES) {
    abort ();
  }

  return WinpthreadsImpl.TlsIndex;
}

static unsigned WinpthreadsTls (void) {
  return WinpthreadsImpl.TlsIndex;
}

#if WINPTHREADS_WINNT > WINPTHREADS_WINNT_WIN10
#define SetThreadDescriptionAnsi WinpthreadsSetThreadDescriptionAnsi
#else
#define SetThreadDescriptionAnsi WinpthreadsImpl.PtrWinpthreadsSetThreadDescriptionAnsi
#endif

int winpthreads_platform (void) {
  return WinpthreadsImpl.Platform;
}

unsigned winpthreads_features (void) {
  return WinpthreadsImpl.Features;
}

void *winpthreads_create_event (int flags) {
  DWORD accessRights = STANDARD_RIGHTS_ALL | EVENT_MODIFY_STATE;
  return CreateEventExW (NULL, NULL, flags, accessRights);
}

void *winpthreads_create_mutex (int flags) {
  DWORD accessRights = STANDARD_RIGHTS_ALL | MUTEX_MODIFY_STATE;
  return CreateMutexExW (NULL, NULL, flags, accessRights);
}

void *winpthreads_create_semaphore (int flags, int initialCount, int maximumCount) {
  DWORD accessRights = STANDARD_RIGHTS_ALL | SEMAPHORE_MODIFY_STATE;
  return CreateSemaphoreExW (NULL, initialCount, maximumCount, NULL, flags, accessRights);
}

int winpthreads_wait_on_address (void *address, void *compareAddress, size_t addressSize, unsigned timeout) {
  return WaitOnAddress (address, compareAddress, addressSize, timeout);
}

void winpthreads_wake_by_address (void *address, int wakeAll) {
  if (wakeAll) {
    WakeByAddressAll (address);
  } else {
    WakeByAddressSingle (address);
  }
}

int winpthreads_get_handle_information (void *handle, unsigned *flags) {
  return GetHandleInformation (handle, (LPDWORD) flags);
}

int winpthreads_set_thread_description_ansi (void *handle, const char *description) {
  return SetThreadDescriptionAnsi (handle, description);
}

int winpthreads_set_thread_description_unicode (void *handle, const wchar_t *description) {
  return SetThreadDescription (handle, description);
}

unsigned winpthreads_tls (void) {
  return WinpthreadsImpl.PtrWinpthreadsTls ();
}

int winpthreads_validate_handle (void *handle) {
  if (handle == NULL || handle == INVALID_HANDLE_VALUE) {
    return FALSE;
  }

  DWORD flags;

  /**
   * Function `GetHandleInformation` is available on Win9x systems,
   * but it always fails with `ERROR_CALL_NOT_IMPLEMENTED`.
   */
  if (!GetHandleInformation (handle, &flags)) {
    return GetLastError () == ERROR_CALL_NOT_IMPLEMENTED;
  }

  return TRUE;
}
