/* How a system call is made.  Linux/WebAssembly version.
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

#ifndef _INTERNAL_SYSCALL_H
#define _INTERNAL_SYSCALL_H 1

/* The kernel gives this function to the program as an import.  Its result is
   the system call's, or a negative error number.  */
extern long int __wasm_syscall (long int nr, long int a, long int b,
				long int c, long int d, long int e,
				long int f)
     __attribute__ ((import_module ("linux"), import_name ("syscall")));

#define INTERNAL_SYSCALL(name, nr, args...) \
  internal_syscall##nr (SYS_ify (name), args)

#define INTERNAL_SYSCALL_NCS(number, nr, args...) \
  internal_syscall##nr (number, args)

#define internal_syscall0(number, dummy...) \
  __wasm_syscall (number, 0, 0, 0, 0, 0, 0)
#define internal_syscall1(number, a) \
  __wasm_syscall (number, (long int) (a), 0, 0, 0, 0, 0)
#define internal_syscall2(number, a, b) \
  __wasm_syscall (number, (long int) (a), (long int) (b), 0, 0, 0, 0)
#define internal_syscall3(number, a, b, c) \
  __wasm_syscall (number, (long int) (a), (long int) (b), (long int) (c),     \
		  0, 0, 0)
#define internal_syscall4(number, a, b, c, d) \
  __wasm_syscall (number, (long int) (a), (long int) (b), (long int) (c),     \
		  (long int) (d), 0, 0)
#define internal_syscall5(number, a, b, c, d, e) \
  __wasm_syscall (number, (long int) (a), (long int) (b), (long int) (c),     \
		  (long int) (d), (long int) (e), 0)
#define internal_syscall6(number, a, b, c, d, e, f) \
  __wasm_syscall (number, (long int) (a), (long int) (b), (long int) (c),     \
		  (long int) (d), (long int) (e), (long int) (f))

#endif /* internal-syscall.h */
