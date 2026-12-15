/*
 * User-space entropy mix (inspired by programs/network/ssh/seed.inc).
 */
#include <stdint.h>
#include <string.h>

#include <kos_posix/entropy.h>
#include <sys/errno.h>
#include <sys/ksys.h>

static uint32_t kos_entropy_step(uint32_t acc, uint32_t word)
{
    acc ^= word;
    acc = (acc << 1) | (acc >> 31);
    return acc;
}

static uint32_t kos_entropy_sample_once(void)
{
    uint32_t acc = 0;
    ksys_time_bcd_t t;

    t = _ksys_get_time();
    acc = kos_entropy_step(acc, t.val);

    acc = kos_entropy_step(acc, _ksys_get_idle());
    acc = kos_entropy_step(acc, (uint32_t)_ksys_get_tick_count());
    acc = kos_entropy_step(acc, (uint32_t)_ksys_get_ns_count());
    acc = kos_entropy_step(acc, (uint32_t)(_ksys_get_ns_count() >> 32));
    acc = kos_entropy_step(acc, (uint32_t)_ksys_get_ram_size());
    acc = kos_entropy_step(acc, (uint32_t)_ksys_get_full_ram());

    {
        ksys_pos_t pos = _ksys_get_mouse_pos(0);
        acc = kos_entropy_step(acc, pos.val);
    }

    {
        uint32_t tx = 0;
        uint32_t rx = 0;
        __asm__ __volatile__(
            "int $0x40"
            : "=a"(tx)
            : "a"(74), "b"(0x108)
            : "memory");
        acc = kos_entropy_step(acc, tx);
        __asm__ __volatile__(
            "int $0x40"
            : "=a"(rx)
            : "a"(74), "b"(0x109)
            : "memory");
        acc = kos_entropy_step(acc, rx);
    }

    acc = kos_entropy_step(acc, (uint32_t)(uintptr_t)&acc);
    return acc;
}

int kos_entropy_bytes(void *buf, size_t len)
{
    uint8_t *out = buf;
    size_t off = 0;
    uint32_t round = 1;

    if (!buf || len == 0) {
        errno = EINVAL;
        return -1;
    }

    while (off < len) {
        uint32_t w = kos_entropy_sample_once() ^ round++;
        size_t n = len - off;
        if (n > sizeof(w))
            n = sizeof(w);
        memcpy(out + off, &w, n);
        off += n;
    }
    return 0;
}