/* Define zero-size __mingw_crt_default_manifest variable.
 * Specifying both section(".rdata") and const keywords
 * are needed emitting for zero-length array. */
__attribute__((section(".rdata")))
const char __mingw_crt_default_manifest[0];
