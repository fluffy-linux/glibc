/* Cancellable system calls.  Linux/WebAssembly version.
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
#include <sysdep.h>
#include <pthreadP.h>
#include <cancellation-pc-check.h>

__asm__ (".globaltype __stack_pointer, i64");

/* A signal's handler runs only when the kernel calls it, which it does inside
   a system call or where the program asks for it, never between two other
   instructions.  So if the signal of pthread_cancel comes after the test
   below, it interrupts the call or finds it finished, and the program needs no
   labels around the call: either the handler sees that the call would be made
   again (cancellation_pc_check), or EINTR says that it had no effect.  */
long int
__syscall_cancel_arch (volatile int *ch, __syscall_arg_t nr,
		       __syscall_arg_t a1, __syscall_arg_t a2,
		       __syscall_arg_t a3, __syscall_arg_t a4,
		       __syscall_arg_t a5, __syscall_arg_t a6)
{
  if (__glibc_unlikely (*ch & CANCELED_BITMASK))
    __syscall_do_cancel ();

  /* We may be in a signal's handler, on top of another such call.  */
  void *outer = THREAD_CANCELLABLE_CALL, *sp;
  __asm__ volatile ("global.get __stack_pointer\n\tlocal.set %0" : "=r" (sp));
  THREAD_CANCELLABLE_CALL = sp;
  __asm__ volatile ("" ::: "memory");
  long int result = INTERNAL_SYSCALL_NCS_CALL (nr, a1, a2, a3, a4, a5, a6);
  __asm__ volatile ("" ::: "memory");
  THREAD_CANCELLABLE_CALL = outer;

  if (__glibc_unlikely (result == -EINTR && (*ch & CANCELED_BITMASK)))
    __syscall_do_cancel ();
  return result;
}
