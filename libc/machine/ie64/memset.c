/* SPDX-License-Identifier: BSD-3-Clause */

#include <stdint.h>
#include <string.h>

#undef memset

#define STORE_64(out, word) do { \
    (out)[0] = (word);            \
    (out)[1] = (word);            \
    (out)[2] = (word);            \
    (out)[3] = (word);            \
    (out)[4] = (word);            \
    (out)[5] = (word);            \
    (out)[6] = (word);            \
    (out)[7] = (word);            \
} while (0)

void * __no_builtin
memset(void *dst, int c, size_t n)
{
    unsigned char *p = dst;
    unsigned int byte = (unsigned int)c & 255;

    if ((uintptr_t)p & 7) {
        do {
            if (!n)
                return dst;
            *p++ = byte;
            --n;
        } while ((uintptr_t)p & 7);
    }

    uint64_t word = byte * UINT64_C(0x0101010101010101);
    if (n >= 64) {
        unsigned char *end = p + (n & ~(size_t)63);

        if (n & 64) {
            STORE_64((uint64_t *)p, word);
            p += 64;
        }
        if (p != end) {
            do {
                uint64_t *out = (uint64_t *)p;

                STORE_64(out, word);
                STORE_64(out + 8, word);
                p += 128;
            } while (p != end);
        }
        n &= 63;
        if (!n)
            return dst;
    }
    while (n >= 8) {
        *(uint64_t *)p = word;
        p += 8;
        n -= 8;
    }
    while (n--)
        *p++ = byte;
    return dst;
}
