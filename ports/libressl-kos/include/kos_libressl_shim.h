/* Kolibri/libressl-kos: neutralize OpenBSD symbol aliases on kos32-gcc. */
#ifndef KOS_LIBRESSL_SHIM_H
#define KOS_LIBRESSL_SHIM_H

#define LCRYPTO_ALIAS(x)
#define LCRYPTO_ALIAS1(pre, x)
#define LCRYPTO_USED(x)
#define LCRYPTO_UNUSED(x)

#endif