/* KolibriOS SDK zlib link smoke: compress + uncompress round-trip. */
#include <string.h>
#include <zlib.h>

#include <kos_posix/log.h>

int main(void)
{
	static const char msg[] = "kolibri-openssh zlib smoke P1-2";
	uLong src_len = (uLong)(sizeof(msg) - 1);
	uLong dst_len = compressBound(src_len);
	static unsigned char cmp[64];
	static unsigned char out[64];

	if (compress(cmp, &dst_len, (const Bytef *)msg, src_len) != Z_OK) {
		kos_log_line("FAIL: compress");
		return 1;
	}
	uLong out_len = sizeof(out);
	if (uncompress(out, &out_len, cmp, dst_len) != Z_OK) {
		kos_log_line("FAIL: uncompress");
		return 1;
	}
	out[out_len] = '\0';
	if (strcmp((const char *)out, msg) != 0) {
		kos_log_line("FAIL: mismatch");
		return 1;
	}
	kos_log_line("OK: zlib round-trip");
	return 0;
}