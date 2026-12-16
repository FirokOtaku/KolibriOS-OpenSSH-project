/* Optional: include after LibreSSL headers if alias asm is unsupported. */
#ifndef KOS_LIBRESSL_ALIAS_H
#define KOS_LIBRESSL_ALIAS_H
#ifdef LCRYPTO_ALIAS
#undef LCRYPTO_ALIAS
#endif
#ifdef LCRYPTO_ALIAS1
#undef LCRYPTO_ALIAS1
#endif
#ifdef LCRYPTO_USED
#undef LCRYPTO_USED
#endif
#ifdef LCRYPTO_UNUSED
#undef LCRYPTO_UNUSED
#endif
#define LCRYPTO_ALIAS(x)
#define LCRYPTO_ALIAS1(pre, x)
#define LCRYPTO_USED(x)
#define LCRYPTO_UNUSED(x)
#endif
