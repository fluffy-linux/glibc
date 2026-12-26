/* Test where a system call was interrupted.  Linux/WebAssembly version.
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

#ifndef _NPTL_CANCELLATION_PC_CHECK
#define _NPTL_CANCELLATION_PC_CHECK

#include <stdint.h>
#include <sys/ucontext.h>
#include <tls.h>

/* The thread's stack pointer while it is in __syscall_cancel_arch's system
   call, else NULL.  (The word is free: other machines have it for the stack
   protector.)  */
#define THREAD_CANCELLABLE_CALL \
  (((tcbhead_t *) READ_THREAD_POINTER ())[-1].private)

/* Has the handler of SIGCANCEL interrupted that call, before it had an effect?
   There is no program counter by which to know it.  But the kernel tells
   whether it will make the interrupted system call once more: then the context
   has -4 for one, "the instruction before", as on other machines.  A call that
   isn't made again fails with EINTR, and __syscall_cancel_arch sees that.  */
static __always_inline bool
cancellation_pc_check (void *ctx)
{
  const mcontext_t *m = &((const ucontext_t *) ctx)->uc_mcontext;
  return m->pc == (uintptr_t) -4
	 && m->sp == (uintptr_t) THREAD_CANCELLABLE_CALL;
}

#endif
