/* SPDX-License-Identifier: BSD-3-Clause */

#include <errno.h>
#include <signal.h>

/*
 * IE64 has no signal delivery and no signal() implementation, so there is
 * nothing for raise to deliver. abort calls it before _exit, and ignores
 * the result. An application that wants signals defines its own raise in an
 * object file: a definition in a library member that comes after libc.a on
 * the link line would not be reached.
 */
int
raise(int sig)
{
    errno = sig > 0 && sig < NSIG ? ENOSYS : EINVAL;
    return -1;
}
