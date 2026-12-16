/* LibreSSL ChaCha minimal smoke (links one compiled crypto object). */
#include <string.h>
#include <openssl/chacha.h>

#include <kos_posix/log.h>

int main(void)
{
	static const unsigned char key[32] = {
		0, 1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11, 12, 13, 14, 15,
		16, 17, 18, 19, 20, 21, 22, 23, 24, 25, 26, 27, 28, 29, 30, 31
	};
	static const unsigned char nonce[8] = { 9, 8, 7, 6, 5, 4, 3, 2 };
	unsigned char in[64];
	unsigned char out[64];
	unsigned char zero[64];
	ChaCha_ctx ctx;

	memset(in, 0x55, sizeof(in));
	memset(out, 0, sizeof(out));
	memset(zero, 0, sizeof(zero));
	ChaCha_set_key(&ctx, key, 256);
	ChaCha_set_iv(&ctx, nonce, NULL);
	ChaCha(&ctx, out, in, 64);
	if (memcmp(out, zero, sizeof(out)) == 0) {
		kos_log_line("FAIL: ChaCha all zero");
		return 1;
	}
	kos_log_line("OK: ChaCha keystream smoke");
	return 0;
}