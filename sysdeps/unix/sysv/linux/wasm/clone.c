/* Start a child on a stack of its own.  Linux/WebAssembly version.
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

#include <errno.h>
#include <sched.h>
#include <stdarg.h>
#include <stdint.h>
#include <sysdep.h>
#include <tls.h>

/* The child can't return from the system call on another stack, as it does on
   other machines: the engine keeps the return addresses.  So the kernel makes
   other instances of the program's files on the same memory, sets their stack
   pointer, and calls the function whose address is the first word on that
   stack, with the stack as its argument.  There lies what the child shall
   do.  */
struct start
{
  void (*begin) (struct start *);
  int (*fn) (void *);
  void *arg;
  void *tls;
};

static void
begin (struct start *start)
{
  if (start->tls != NULL)
    TLS_INIT_TP (start->tls);
  INTERNAL_SYSCALL_CALL (exit, start->fn (start->arg));
}

int
__clone (int (*fn) (void *), void *stack, int flags, void *arg, ...)
{
  va_list ap;
  va_start (ap, arg);
  pid_t *parent_tid = va_arg (ap, pid_t *);
  void *tls = va_arg (ap, void *);
  pid_t *child_tid = va_arg (ap, pid_t *);
  va_end (ap);

  if (fn == NULL || stack == NULL)
    return INLINE_SYSCALL_ERROR_RETURN_VALUE (EINVAL);

  struct start *start = (struct start *) ((uintptr_t) stack & -16) - 1;
  start = (struct start *) ((uintptr_t) start & -16);
  start->begin = begin;
  start->fn = fn;
  start->arg = arg;
  start->tls = flags & CLONE_SETTLS ? tls : NULL;
  return INLINE_SYSCALL_CALL (clone, flags, start, parent_tid, tls, child_tid);
}
libc_hidden_def (__clone)
weak_alias (__clone, clone)
