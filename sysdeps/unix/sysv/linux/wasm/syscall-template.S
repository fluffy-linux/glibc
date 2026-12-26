/* C code template for system call stubs.  Linux/WebAssembly version.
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

/* This file is C in spite of its name: sysdeps/unix/make-syscalls.sh, which
   writes the code that includes it, and sysdeps/unix/syscall-template.S,
   which it replaces, are made for assembler.  See there for the macros that
   are defined here already.

   A stub in assembler leaves its caller's arguments in their registers and
   needn't know their types.  A function of WebAssembly has a type, and
   it should be the one of the function's prototype: a call by another type
   goes through one more function, which converts.  So this template takes the
   types from the key letters in syscalls.list.  And it doesn't include
   <sysdep.h>, which brings prototypes of some of these functions with it.  */

#include <stddef.h>
#include <sysdeps/unix/sysv/linux/sysdep.h>
#include <sys/syscall.h>
#include <internal-syscall.h>

#define SYSCALL_TYPE_i	int
#define SYSCALL_TYPE_n	size_t
#define SYSCALL_TYPE_U	unsigned long int
/* All others point to something.  */
#define SYSCALL_TYPE_a	void *
#define SYSCALL_TYPE_b	void *
#define SYSCALL_TYPE_B	void *
#define SYSCALL_TYPE_f	void *
#define SYSCALL_TYPE_N	void *
#define SYSCALL_TYPE_p	void *
#define SYSCALL_TYPE_P	void *
#define SYSCALL_TYPE_s	void *
#define SYSCALL_TYPE_S	void *
#define SYSCALL_TYPE_V	void *
#define SYSCALL_TYPE_W	void *

#define PARAMS_0(none)		void
#define PARAMS_1(t1)		SYSCALL_TYPE_##t1 a1
#define PARAMS_2(t1, t2)	PARAMS_1 (t1), SYSCALL_TYPE_##t2 a2
#define PARAMS_3(t1, t2, t3)	PARAMS_2 (t1, t2), SYSCALL_TYPE_##t3 a3
#define PARAMS_4(t1, t2, t3, t4) \
  PARAMS_3 (t1, t2, t3), SYSCALL_TYPE_##t4 a4
#define PARAMS_5(t1, t2, t3, t4, t5) \
  PARAMS_4 (t1, t2, t3, t4), SYSCALL_TYPE_##t5 a5
#define PARAMS_6(t1, t2, t3, t4, t5, t6) \
  PARAMS_5 (t1, t2, t3, t4, t5), SYSCALL_TYPE_##t6 a6

#define ARGS_0
#define ARGS_1	a1
#define ARGS_2	a1, a2
#define ARGS_3	a1, a2, a3
#define ARGS_4	a1, a2, a3, a4
#define ARGS_5	a1, a2, a3, a4, a5
#define ARGS_6	a1, a2, a3, a4, a5, a6

/* These indirections are needed so that the arguments get
   macro-expanded.  */
#define CONCAT(a, b)			a##b
#define TYPE(letter)			CONCAT (SYSCALL_TYPE_, letter)
#define PARAMS(nr, ...)			CONCAT (PARAMS_, nr) (__VA_ARGS__)
#define ARGS(nr)			CONCAT (ARGS_, nr)
#define NUMBER(name)			CONCAT (__NR_, name)
#define SYSCALL(number, nr, args...)	INTERNAL_SYSCALL_NCS (number, nr, args)
#define syscall_hidden_def(SYMBOL)	hidden_def (SYMBOL)

#ifdef SHARED
/* Before the definition: then that has the hidden name.  */
# define syscall_hidden_proto(SYMBOL)	hidden_proto (SYMBOL)
TYPE (SYSCALL_RESULT) SYSCALL_SYMBOL (PARAMS (SYSCALL_NARGS, SYSCALL_ARGS));
syscall_hidden_proto (SYSCALL_SYMBOL)
#endif

TYPE (SYSCALL_RESULT)
SYSCALL_SYMBOL (PARAMS (SYSCALL_NARGS, SYSCALL_ARGS))
{
  long int result = SYSCALL (NUMBER (SYSCALL_NAME), SYSCALL_NARGS,
			     ARGS (SYSCALL_NARGS));
#if SYSCALL_ERRVAL
  return -result;
#else
  if (!SYSCALL_NOERRNO && __glibc_unlikely (INTERNAL_SYSCALL_ERROR_P (result)))
    return INLINE_SYSCALL_ERROR_RETURN_VALUE (INTERNAL_SYSCALL_ERRNO (result));
  return result;
#endif
}
syscall_hidden_def (SYSCALL_SYMBOL)

#ifdef SHARED
/* What follows this file gives the function more names.  */
# undef hidden_weak
# define hidden_weak(name) \
  extern __typeof (name) __GI_##name \
    __attribute__ ((alias (#name), visibility ("hidden")));
#endif
