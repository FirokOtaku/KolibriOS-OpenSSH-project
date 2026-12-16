/* kos32-gcc cannot emit OpenBSD-style symbol aliases via empty asm("").
 * Provide the libressl_* names that headers rename public APIs to.
 */
#include <stddef.h>

int OPENSSL_strcasecmp(const char *str1, const char *str2);
int OPENSSL_strncasecmp(const char *str1, const char *str2, size_t n);

int libressl_strcasecmp(const char *str1, const char *str2)
{
	return OPENSSL_strcasecmp(str1, str2);
}

int libressl_strncasecmp(const char *str1, const char *str2, size_t n)
{
	return OPENSSL_strncasecmp(str1, str2, n);
}
