/* SPDX-License-Identifier: BSD-3-Clause */

#include <stdint.h>
#include <string.h>

#undef memcpy

/* IE64 allows unaligned loads and stores within a page. A transfer that
 * crosses a page boundary uses the first page's translation throughout. */
struct __attribute__((packed)) copy_word {
    uint64_t value;
};

void * __no_builtin
memcpy(void *restrict dst, const void *restrict src, size_t n)
{
    unsigned char *out = dst;
    const unsigned char *in = src;

    while (n >= 8) {
        size_t out_page = (uintptr_t)out & 4095;
        size_t in_page = (uintptr_t)in & 4095;
        size_t chunk = 4096 - (out_page > in_page ? out_page : in_page);

        if (chunk > n)
            chunk = n;
        n -= chunk;
        while (chunk >= 32) {
            struct copy_word *d = (struct copy_word *)out;
            const struct copy_word *s = (const struct copy_word *)in;
            d[0].value = s[0].value;
            d[1].value = s[1].value;
            d[2].value = s[2].value;
            d[3].value = s[3].value;
            out += 32;
            in += 32;
            chunk -= 32;
        }
        while (chunk >= 8) {
            ((struct copy_word *)out)->value = ((const struct copy_word *)in)->value;
            out += 8;
            in += 8;
            chunk -= 8;
        }
        while (chunk--)
            *out++ = *in++;
    }
    while (n--)
        *out++ = *in++;
    return dst;
}
