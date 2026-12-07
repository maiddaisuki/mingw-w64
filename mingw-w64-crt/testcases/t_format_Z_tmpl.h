#include <fcntl.h>
#include <stdio.h>
#include <string.h>
#include <wchar.h>
#include <winternl.h>

/* mingw-w64 headers */
#include "libtest.h"

#define ARRAY_COUNT(a) (sizeof(a)/sizeof(a[0]))
#define DEF_STRING(str) { sizeof(str)-sizeof(str[0]), sizeof(str)-sizeof(str[0]), str }

#define PRINT_NARROW_BUF(buf) \
	for (i = 0; i < ARRAY_COUNT(buf); i++) { \
		if ((buf)[i] == '\n' || ((buf)[i] >= 0x20 && (buf)[i] <= 0x7E && (buf)[i] != '\\')) \
			fputc((buf)[i], stderr); \
		else \
			fprintf(stderr, "\\x%02X", (unsigned int)(unsigned char)(buf)[i]); \
	}

#define PRINT_WIDE_BUF(buf) \
	for (i = 0; i < ARRAY_COUNT(buf); i++) { \
		if ((buf)[i] == L'\n' || ((buf)[i] >= 0x20 && (buf)[i] <= 0x7E && (buf)[i] != L'\\')) \
			fputc((char)(buf)[i], stderr); \
		else \
			fprintf(stderr, "\\x%04X", (unsigned int)(wint_t)(buf)[i]); \
	} \

int main() {
	ANSI_STRING anull = {};
	UNICODE_STRING wnull = {};
	ANSI_STRING as0 = DEF_STRING("TEST\x00XYZA");
	ANSI_STRING as1 = DEF_STRING("TEST");
	UNICODE_STRING ws0 = DEF_STRING(L"TEST\x0000XYZA");
	UNICODE_STRING ws1 = DEF_STRING(L"TEST");
	char abuf[78];
	char abuf2[51];
	wchar_t wbuf[63];
	char wbuf_read[ARRAY_COUNT(wbuf)];
	wchar_t wbuf2[57];
	char wbuf2_read[ARRAY_COUNT(wbuf2)];
	wchar_t wbuf3[23];
	char wbuf3_read[ARRAY_COUNT(wbuf3)];
	wchar_t wbuf4[4];
	int ret;
	int ret2;
	size_t i;
	FILE *file;

	(void)ws1; /* avoid "warning: unused variable" on some builds */
	(void)wbuf3; /* avoid "warning: unused variable" on some builds */
	(void)wbuf3_read; /* avoid "warning: unused variable" on some builds */
	(void)wbuf4; /* avoid "warning: unused variable" on some builds */

	mingw_test_init ();

	/*
	 * These tests do not work with msvcrt20.dll, msvcrt40.dll and msvcr40d.dll
	 * which do not support %Z format. All older and new CRT libraries support it.
	 * This applies for the case when using %Z format directly from CRT library
	 * which is activated by __USE_MINGW_ANSI_STDIO == 0.
	 *
	 * UCRT does not accept nul characters in ANSI_STRING for wide printf functions
	 * and treats them as errors (signaled by negative return value and stopping
	 * formatting). They are accepted in narrow printf functions. Nul characters
	 * in UNICODE_STRING are accepted by both narrow and wide printf functions.
	 */

#if __USE_MINGW_ANSI_STDIO == 0 && __MSVCRT_VERSION__ >= 0x200 && __MSVCRT_VERSION__ <= 0x400
	return 77;
#endif


	printf("snprintf/swprintf tests\n");

	memset(abuf, 0xff, sizeof(abuf));
#if __USE_MINGW_ANSI_STDIO == 1 || defined(_UCRT)
	ret = snprintf(abuf, ARRAY_COUNT(abuf), "%Z\n%hZ\n%lZ\n%wZ\n%hZ\n%hZ\n%wZ\n%wZ\n", &ws0, &as0, &ws0, &ws0, &anull, NULL, &wnull, NULL);
#else
	ret = snprintf(abuf, ARRAY_COUNT(abuf), "%Z\n%hZ\n%lZ\n%wZ\n%hZ\n%hZ\n%wZ\n%wZ\n", &as0, &as0, &as0, &ws0, &anull, NULL, &wnull, NULL);
#endif
	if (ret != ARRAY_COUNT(abuf)-10 || memcmp(abuf, "TEST\x00XYZA\nTEST\x00XYZA\nTEST\x00XYZA\nTEST\x00XYZA\n(null)\n(null)\n(null)\n(null)\n\x00\xFF\xFF\xFF\xFF\xFF\xFF\xFF\xFF\xFF", ARRAY_COUNT(abuf)) != 0) {
		fprintf(stderr, "ret: expected=%d got=%d\n", ARRAY_COUNT(abuf)-10, ret);
		fprintf(stderr, "abuf:\n");
		PRINT_NARROW_BUF(abuf);
		fprintf(stderr, "\n");
		return 1;
	}
	printf("OK abuf\n");

	memset(abuf2, 0xff, sizeof(abuf2));
	ret = snprintf(abuf2, ARRAY_COUNT(abuf2), "%hZ\n%wZ\n%hZ\n%hZ\n%wZ\n%wZ\n", &as1, &ws0, &anull, NULL, &wnull, NULL);
	if (ret != ARRAY_COUNT(abuf2)-8 || memcmp(abuf2, "TEST\nTEST\x00XYZA\n(null)\n(null)\n(null)\n(null)\n\x00\xFF\xFF\xFF\xFF\xFF\xFF\xFF", ARRAY_COUNT(abuf2)) != 0) {
		fprintf(stderr, "ret: expected=%d got=%d\n", ARRAY_COUNT(abuf2)-8, ret);
		fprintf(stderr, "abuf2:\n");
		PRINT_NARROW_BUF(abuf2);
		fprintf(stderr, "\n");
		return 1;
	}
	printf("OK abuf2\n");

	memset(wbuf, 0xff, sizeof(wbuf));
#if __USE_MINGW_ANSI_STDIO == 1 || defined(_UCRT)
	ret = swprintf(wbuf, ARRAY_COUNT(wbuf), L"%Z\n%hZ\n%lZ\n%wZ\n%hZ\n%hZ\n%wZ\n%wZ\n", &as1, &as1, &ws1, &ws0, &anull, NULL, &wnull, NULL);
#else
	ret = swprintf(wbuf, ARRAY_COUNT(wbuf), L"%Z\n%hZ\n%lZ\n%wZ\n%hZ\n%hZ\n%wZ\n%wZ\n", &as1, &as1, &as1, &ws0, &anull, NULL, &wnull, NULL);
#endif
	if (ret != ARRAY_COUNT(wbuf)-10 || wmemcmp(wbuf, L"TEST\nTEST\nTEST\nTEST\x00XYZA\n(null)\n(null)\n(null)\n(null)\n\x0000\xFFFF\xFFFF\xFFFF\xFFFF\xFFFF\xFFFF\xFFFF\xFFFF\xFFFF", ARRAY_COUNT(wbuf)) != 0) {
		fprintf(stderr, "ret: expected=%d got=%d\n", ARRAY_COUNT(wbuf)-10, ret);
		fprintf(stderr, "wbuf:\n");
		PRINT_WIDE_BUF(wbuf);
		fprintf(stderr, "\n");
		return 1;
	}
	printf("OK wbuf\n");

	memset(wbuf2, 0xff, sizeof(wbuf2));
	ret = swprintf(wbuf2, ARRAY_COUNT(wbuf2), L"%Z\n%hZ\n%wZ\n%hZ\n%hZ\n%wZ\n%wZ\n", &as1, &as1, &ws0, &anull, NULL, &wnull, NULL);
	if (ret != ARRAY_COUNT(wbuf2)-9 || wmemcmp(wbuf2, L"TEST\nTEST\nTEST\x00XYZA\n(null)\n(null)\n(null)\n(null)\n\x0000\xFFFF\xFFFF\xFFFF\xFFFF\xFFFF\xFFFF\xFFFF\xFFFF", ARRAY_COUNT(wbuf2)) != 0) {
		fprintf(stderr, "ret: expected=%d got=%d\n", ARRAY_COUNT(wbuf2)-9, ret);
		fprintf(stderr, "wbuf2:\n");
		PRINT_WIDE_BUF(wbuf2);
		fprintf(stderr, "\n");
		return 1;
	}
	printf("OK wbuf2\n");

	/* msvcr80+ and UCRT stop processing the format string at the first nul byte in ANSI_STRING buffer and returns -1 */
#if __USE_MINGW_ANSI_STDIO == 1 || __MSVCRT_VERSION__ >= 0x800 || defined(_UCRT)
	memset(wbuf3, 0xff, sizeof(wbuf3));
	ret = swprintf(wbuf3, ARRAY_COUNT(wbuf3), L"prefix%hZsuffix", &as0);
	if (ret != -1 || wmemcmp(wbuf3, L"prefixTEST\x0000\xFFFF\xFFFF\xFFFF\xFFFF\xFFFF\xFFFF\xFFFF\xFFFF\xFFFF\xFFFF\xFFFF", ARRAY_COUNT(wbuf3)-1) != 0 ||
#if __USE_MINGW_ANSI_STDIO == 1 || defined(_UCRT)
	    wbuf3[ARRAY_COUNT(wbuf3)-1] != L'\xFFFF' /* UCRT does not touch the last char in buffer */
#else /* __MSVCRT_VERSION__ >= 0x800 && __MSVCRT_VERSION__ <= 0xC00 */
	    wbuf3[ARRAY_COUNT(wbuf3)-1] != L'\x0000' /* msvcr80-msvcr120 clears the last char in buffer */
#endif
	   ) {
		fprintf(stderr, "ret: expected=%d got=%d\n", -1, ret);
		fprintf(stderr, "wbuf3:\n");
		PRINT_WIDE_BUF(wbuf3);
		fprintf(stderr, "\n");
		return 1;
	}
	printf("OK wbuf3\n");

	memset(wbuf4, 0xff, sizeof(wbuf4));
	ret = swprintf(wbuf4, ARRAY_COUNT(wbuf4), L"%hZ", &as0);
	if (ret != -1 || wmemcmp(wbuf4, L"TES\x0000", ARRAY_COUNT(wbuf4)) != 0) {
		fprintf(stderr, "ret: expected=%d got=%d\n", -1, ret);
		fprintf(stderr, "wbuf4:\n");
		PRINT_WIDE_BUF(wbuf4);
		fprintf(stderr, "\n");
		return 1;
	}
	printf("OK wbuf4\n");
#endif


	printf("fprintf/fwprintf tests\n");

	file = tmpfile();
	if (!file) {
		printf("no tmpfile\n");
		return 1;
	}

	memset(abuf, 0xff, sizeof(abuf));
	rewind(file);
	_setmode(fileno(file), _O_TEXT);
	_chsize(fileno(file), 0);
	fwrite(abuf, sizeof(abuf[0]), ARRAY_COUNT(abuf), file);
	rewind(file);
#if __USE_MINGW_ANSI_STDIO == 1 || defined(_UCRT)
	ret = fprintf(file, "%Z\n%hZ\n%lZ\n%wZ\n%hZ\n%hZ\n%wZ\n%wZ\n", &ws0, &as0, &ws0, &ws0, &anull, NULL, &wnull, NULL);
#else
	ret = fprintf(file, "%Z\n%hZ\n%lZ\n%wZ\n%hZ\n%hZ\n%wZ\n%wZ\n", &as0, &as0, &as0, &ws0, &anull, NULL, &wnull, NULL);
#endif
	rewind(file);
	_setmode(fileno(file), _O_BINARY);
	memset(abuf, 0x00, sizeof(abuf));
	ret2 = fread(abuf, sizeof(abuf[0]), ARRAY_COUNT(abuf), file);
	if (ret != ARRAY_COUNT(abuf)-10 || ret2 != ARRAY_COUNT(abuf) || memcmp(abuf, "TEST\x00XYZA\r\nTEST\x00XYZA\r\nTEST\x00XYZA\r\nTEST\x00XYZA\r\n(null)\r\n(null)\r\n(null)\r\n(null)\r\n\xFF\xFF", ARRAY_COUNT(abuf)) != 0) {
		fprintf(stderr, "fprintf ret: expected=%d got=%d\n", ARRAY_COUNT(abuf)-10, ret);
		fprintf(stderr, "fread ret: expected=%d got=%d\n", ARRAY_COUNT(abuf), ret2);
		fprintf(stderr, "abuf:\n");
		PRINT_NARROW_BUF(abuf);
		fprintf(stderr, "\n");
		return 1;
	}
	printf("OK abuf\n");

	memset(abuf2, 0xff, sizeof(abuf2));
	rewind(file);
	_setmode(fileno(file), _O_TEXT);
	_chsize(fileno(file), 0);
	fwrite(abuf2, sizeof(abuf2[0]), ARRAY_COUNT(abuf2), file);
	rewind(file);
	ret = fprintf(file, "%hZ\n%wZ\n%hZ\n%hZ\n%wZ\n%wZ\n", &as1, &ws0, &anull, NULL, &wnull, NULL);
	rewind(file);
	_setmode(fileno(file), _O_BINARY);
	memset(abuf2, 0x00, sizeof(abuf2));
	ret2 = fread(abuf2, sizeof(abuf2[0]), ARRAY_COUNT(abuf2), file);
	if (ret != ARRAY_COUNT(abuf2)-8 || ret2 != ARRAY_COUNT(abuf2) || memcmp(abuf2, "TEST\r\nTEST\x00XYZA\r\n(null)\r\n(null)\r\n(null)\r\n(null)\r\n\xFF\xFF", ARRAY_COUNT(abuf2)) != 0) {
		fprintf(stderr, "fprintf ret: expected=%d got=%d\n", ARRAY_COUNT(abuf2)-8, ret);
		fprintf(stderr, "fread ret: expected=%d got=%d\n", ARRAY_COUNT(abuf2), ret2);
		fprintf(stderr, "abuf2:\n");
		PRINT_NARROW_BUF(abuf2);
		fprintf(stderr, "\n");
		return 1;
	}
	printf("OK abuf2\n");

	memset(wbuf, 0xff, sizeof(wbuf));
	rewind(file);
	_setmode(fileno(file), _O_TEXT);
	_chsize(fileno(file), 0);
	fwrite(wbuf, sizeof(wbuf[0]), ARRAY_COUNT(wbuf), file);
	rewind(file);
#if __USE_MINGW_ANSI_STDIO == 1 || defined(_UCRT)
	ret = fwprintf(file, L"%Z\n%hZ\n%lZ\n%wZ\n%hZ\n%hZ\n%wZ\n%wZ\n", &as1, &as1, &ws1, &ws0, &anull, NULL, &wnull, NULL);
#else
	ret = fwprintf(file, L"%Z\n%hZ\n%lZ\n%wZ\n%hZ\n%hZ\n%wZ\n%wZ\n", &as1, &as1, &as1, &ws0, &anull, NULL, &wnull, NULL);
#endif
	rewind(file);
	_setmode(fileno(file), _O_BINARY);
	memset(wbuf_read, 0x00, sizeof(wbuf_read));
	ret2 = fread(wbuf_read, 1, sizeof(wbuf_read), file);
	if (ret2 > 0) for (i = 0; i < (size_t)ret2; i++)
		wbuf[i] = btowc(wbuf_read[i]);
	if (ret != ARRAY_COUNT(wbuf)-10 || ret2 != ARRAY_COUNT(wbuf) || wmemcmp(wbuf, L"TEST\r\nTEST\r\nTEST\r\nTEST\x00XYZA\r\n(null)\r\n(null)\r\n(null)\r\n(null)\r\n\xFFFF\xFFFF", ARRAY_COUNT(wbuf)) != 0) {
		fprintf(stderr, "fwprintf ret: expected=%d got=%d\n", ARRAY_COUNT(wbuf)-10, ret);
		fprintf(stderr, "fread ret: expected=%d got=%d\n", ARRAY_COUNT(wbuf), ret2);
		fprintf(stderr, "wbuf:\n");
		PRINT_WIDE_BUF(wbuf);
		fprintf(stderr, "\n");
		return 1;
	}
	printf("OK wbuf\n");

	memset(wbuf2, 0xff, sizeof(wbuf2));
	rewind(file);
	_setmode(fileno(file), _O_TEXT);
	_chsize(fileno(file), 0);
	fwrite(wbuf2, sizeof(wbuf2[0]), ARRAY_COUNT(wbuf2), file);
	rewind(file);
	ret = fwprintf(file, L"%Z\n%hZ\n%wZ\n%hZ\n%hZ\n%wZ\n%wZ\n", &as1, &as1, &ws0, &anull, NULL, &wnull, NULL);
	rewind(file);
	_setmode(fileno(file), _O_BINARY);
	memset(wbuf2_read, 0x00, sizeof(wbuf2_read));
	ret2 = fread(wbuf2_read, 1, sizeof(wbuf2_read), file);
	if (ret2 > 0) for (i = 0; i < (size_t)ret2; i++)
		wbuf2[i] = btowc(wbuf2_read[i]);
	if (ret != ARRAY_COUNT(wbuf2)-9 || ret2 != ARRAY_COUNT(wbuf2) || wmemcmp(wbuf2, L"TEST\r\nTEST\r\nTEST\x00XYZA\r\n(null)\r\n(null)\r\n(null)\r\n(null)\r\n\xFFFF\xFFFF", ARRAY_COUNT(wbuf2)) != 0) {
		fprintf(stderr, "fwprintf ret: expected=%d got=%d\n", ARRAY_COUNT(wbuf2)-9, ret);
		fprintf(stderr, "fread ret: expected=%d got=%d\n", ARRAY_COUNT(wbuf2), ret2);
		fprintf(stderr, "wbuf2:\n");
		PRINT_WIDE_BUF(wbuf2);
		fprintf(stderr, "\n");
		return 1;
	}
	printf("OK wbuf2\n");

	/* msvcr80+ and UCRT stop processing the format string at the first nul byte in ANSI_STRING buffer and returns -1 */
#if __USE_MINGW_ANSI_STDIO == 1 || __MSVCRT_VERSION__ >= 0x800 || defined(_UCRT)
	memset(wbuf3, 0xff, sizeof(wbuf3));
	rewind(file);
	_setmode(fileno(file), _O_TEXT);
	_chsize(fileno(file), 0);
	fwrite(wbuf3, sizeof(wbuf3[0]), ARRAY_COUNT(wbuf3), file);
	rewind(file);
	ret = fwprintf(file, L"prefix%hZsuffix", &as0);
	rewind(file);
	_setmode(fileno(file), _O_BINARY);
	memset(wbuf3_read, 0x00, sizeof(wbuf3_read));
	ret2 = fread(wbuf3_read, 1, sizeof(wbuf3_read), file);
	if (ret2 > 0) for (i = 0; i < (size_t)ret2; i++)
		wbuf3[i] = btowc(wbuf3_read[i]);
	if (ret != -1 || ret2 != ARRAY_COUNT(wbuf3) || wmemcmp(wbuf3, L"prefixTEST\xFFFF\xFFFF\xFFFF\xFFFF\xFFFF\xFFFF\xFFFF\xFFFF\xFFFF\xFFFF\xFFFF\xFFFF\xFFFF", ARRAY_COUNT(wbuf3)) != 0) {
		fprintf(stderr, "fwprintf ret: expected=%d got=%d\n", -1, ret);
		fprintf(stderr, "fread ret: expected=%d got=%d\n", ARRAY_COUNT(wbuf3), ret2);
		fprintf(stderr, "wbuf3:\n");
		PRINT_WIDE_BUF(wbuf3);
		fprintf(stderr, "\n");
		return 1;
	}
	printf("OK wbuf3\n");
#endif

	return 0;
}
