/* SPDX-License-Identifier: BSD-3-Clause */

#include <stdint.h>
#include <string.h>

size_t __no_builtin
strlen(const char *str)
{
    const char *p = str;

#if !defined(_PICOLIBC_NO_OUT_OF_BOUNDS_READS)
    while ((uintptr_t)p & 7) {
        if (!*p)
            return (uintptr_t)p - (uintptr_t)str;
        ++p;
    }

    /* An aligned word lies entirely in the page containing its first byte. */
    uint64_t word;
    uintptr_t address = (uintptr_t)p - 8;

    do {
        address += 8;
        word = *(const uint64_t *)address;
    } while (!((word - UINT64_C(0x0101010101010101)) & ~word
               & UINT64_C(0x8080808080808080)));
    p = (const char *)address;
    while (word & 255) {
        ++p;
        word >>= 8;
    }
#else
    while (*p)
        ++p;
#endif
    return (uintptr_t)p - (uintptr_t)str;
}
