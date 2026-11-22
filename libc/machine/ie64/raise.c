/* SPDX-License-Identifier: BSD-3-Clause */

#include <errno.h>
#include <signal.h>

/*
 * IE64 has no signal delivery and no signal() implementation, so there is
 * nothing for raise to deliver. abort calls it before _exit, and ignores
 * the result. An application that wants signals can define its own raise.
 */
__attribute__((weak)) int
raise(int sig)
{
    errno = sig > 0 && sig < NSIG ? ENOSYS : EINVAL;
    return -1;
}
