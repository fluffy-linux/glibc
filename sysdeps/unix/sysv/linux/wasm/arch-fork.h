/* Start a copy of the process.  Linux/WebAssembly version.
   Copyright (C) 2026 Free Software Foundation, Inc.
   This file is part of the GNU C Library.

   The GNU C Library is free software; you can redistribute it and/or
   modify it under the terms of the GNU Lesser General Public
   License as published by the Free Software Foundation; either
   version 2.1 of the License, or (at your option) any later version.

   The GNU C Library is distributed in the hope that it will be useful,
   but WITHOUT ANY WARRANTY; without even the implied warranty of
   MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the GNU
   Lesser General Public License for more details.

   You should have received a copy of the GNU Lesser General Public
   License along with the GNU C Library; if not, see
   <https://www.gnu.org/licenses/>.  */

#ifndef __ARCH_FORK_H
#define __ARCH_FORK_H

#include <sched.h>
#include <signal.h>
#include <unistd.h>
#include <sysdep.h>
#include <memory-pages.h>

/* The child gets a copy of the memory, and with it the lock of the memory's
   pages as it is at this moment.  If another thread had it, nobody in the
   child would ever give it back.  */
static inline pid_t
arch_fork (void *ctid)
{
  const int flags = CLONE_CHILD_SETTID | CLONE_CHILD_CLEARTID | SIGCHLD;

  __libc_lock_lock (__memory_lock);
  pid_t pid = INLINE_SYSCALL_CALL (clone, flags, 0, NULL, 0, ctid);
  __libc_lock_unlock (__memory_lock);
  return pid;
}

#endif /* __ARCH_FORK_H  */
