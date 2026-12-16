/* getentropy for Kolibri: mix cheap kernel counters; no errno dependency. */
#include <stddef.h>
#include <stdint.h>
#include <string.h>

/* Avoid pulling kos_posix/sys/errno.h which can force a raw errno symbol. */
static uint32_t mix(uint32_t a, uint32_t b)
{
	a ^= b;
	a = (a << 1) | (a >> 31);
	return a;
}

static uint32_t sample(void)
{
	uint32_t acc = 0xA5A5A5A5u;
	uint32_t eax, ebx;

	/* sysfn 26 variants / tick-ish counters via int 0x40 where available */
	__asm__ __volatile__("int $0x40" : "=a"(eax) : "a"(26), "b"(9) : "memory");
	acc = mix(acc, eax);
	__asm__ __volatile__("int $0x40" : "=a"(eax) : "a"(26), "b"(10) : "memory");
	acc = mix(acc, eax);
	__asm__ __volatile__("int $0x40" : "=a"(eax), "=b"(ebx) : "a"(37), "b"(0) : "memory");
	acc = mix(acc, eax);
	acc = mix(acc, ebx);
	acc = mix(acc, (uint32_t)(uintptr_t)&acc);
	return acc;
}

int getentropy(void *buf, size_t len)
{
	uint8_t *out = (uint8_t *)buf;
	size_t off = 0;
	uint32_t round = 1;

	if (buf == 0 || len > 256)
		return -1;

	while (off < len) {
		uint32_t w = sample() ^ (round++);
		size_t n = len - off;
		if (n > sizeof(w))
			n = sizeof(w);
		memcpy(out + off, &w, n);
		off += n;
	}
	return 0;
}
