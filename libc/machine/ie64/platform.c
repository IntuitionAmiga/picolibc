#include <errno.h>
#include <intuitionengine.h>
#include <sys/types.h>

/* The exit register is in intuitionengine.h since the engine added it; keep
 * building against an older copy of the header. */
#ifndef IE_SYSINFO_FEATURES
#define IE_SYSINFO_FEATURES 0x0f2410u
#endif
#ifndef IE_SYSINFO_EXIT
#define IE_SYSINFO_EXIT 0x0f241cu
#endif
#ifndef IE_SYSINFO_FEATURE_EXIT
#define IE_SYSINFO_FEATURE_EXIT 0x20u
#endif

#define TERM_OUT (*(volatile unsigned char *)(uintptr_t)0xF0700)
#define TERM_STATUS (*(volatile const unsigned int *)(uintptr_t)0xF0704)
#define TERM_IN (*(volatile const unsigned char *)(uintptr_t)0xF0708)

_Noreturn void __builtin_ie64_halt(void);

__attribute__((weak)) int
__ie64_console_read(void *buffer, size_t size, size_t *done)
{
    unsigned char *bytes = buffer;
    size_t count = 0;
    while (count < size && (TERM_STATUS & 1u))
        bytes[count++] = TERM_IN;
    *done = count;
    return 0;
}

__attribute__((weak)) int
__ie64_console_write(const void *buffer, size_t size, size_t *done)
{
    const unsigned char *bytes = buffer;
    size_t count;
    for (count = 0; count < size; count++) {
        while (!(TERM_STATUS & 2u))
            ;
        TERM_OUT = bytes[count];
    }
    *done = count;
    return 0;
}

#define IE64_ENOSYS_HOOK(name, params) __attribute__((weak)) int name params { return ENOSYS; }
IE64_ENOSYS_HOOK(__ie64_file_open, (const char *p, unsigned int f, uint64_t *h))
IE64_ENOSYS_HOOK(__ie64_file_read, (uint64_t h, void *b, size_t s, size_t *d))
IE64_ENOSYS_HOOK(__ie64_file_write, (uint64_t h, const void *b, size_t s, size_t *d))
IE64_ENOSYS_HOOK(__ie64_file_seek, (uint64_t h, int64_t o, int w, int64_t *p))
IE64_ENOSYS_HOOK(__ie64_file_close, (uint64_t h))
IE64_ENOSYS_HOOK(__ie64_file_remove, (const char *p))
IE64_ENOSYS_HOOK(__ie64_file_rename, (const char *o, const char *n))
IE64_ENOSYS_HOOK(__ie64_file_tmp, (uint64_t *h))
IE64_ENOSYS_HOOK(__ie64_monotonic_ticks, (uint64_t *t))

ssize_t
read(int fd, void *buffer, size_t size)
{
    size_t done;
    int error;
    if (fd != 0) {
        errno = EBADF;
        return -1;
    }
    error = __ie64_console_read(buffer, size, &done);
    if (error) {
        errno = error;
        return -1;
    }
    return (ssize_t)done;
}

ssize_t
write(int fd, const void *buffer, size_t size)
{
    size_t done;
    int error;
    if (fd != 1 && fd != 2) {
        errno = EBADF;
        return -1;
    }
    error = __ie64_console_write(buffer, size, &done);
    if (error || (size && !done)) {
        errno = error ? error : EIO;
        return -1;
    }
    return (ssize_t)done;
}

int close(int fd) { return fd >= 0 && fd <= 2 ? 0 : (errno = EBADF, -1); }

off_t
lseek(int fd, off_t offset, int whence)
{
    (void)fd;
    (void)offset;
    (void)whence;
    errno = ESPIPE;
    return (off_t)-1;
}

/*
 * The default hook passes a non-zero status to the machine through
 * IE_SYSINFO_EXIT, so that a headless run ends with it as the process
 * status. It writes only when the engine reports the register and only for a
 * non-zero status: a store from any core ends the whole run, and a zero
 * status is what halting already gives, so a worker core that exits cleanly
 * does not end the machine. The write does not stop this core, so halt
 * follows it. A status wider than 32 bits is truncated by the register.
 */
__attribute__((weak)) _Noreturn void
__ie64_terminate(int status)
{
    if (status != 0
        && (*(volatile const uint32_t *)(uintptr_t)IE_SYSINFO_FEATURES & IE_SYSINFO_FEATURE_EXIT))
        *(volatile uint32_t *)(uintptr_t)IE_SYSINFO_EXIT = (uint32_t)status;
    __builtin_ie64_halt();
    __builtin_unreachable();
}

_Noreturn void _exit(int status) { __ie64_terminate(status); }
