/* Define the machine-dependent type `jmp_buf'.  WebAssembly version.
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

#ifndef _BITS_SETJMP_H
#define _BITS_SETJMP_H 1

#if !defined _SETJMP_H && !defined _PTHREAD_H
# error "Never include <bits/setjmp.h> directly; use <setjmp.h> instead."
#endif

/* A program can neither read nor write its machine's registers and return
   addresses.  The compiler implements setjmp with exceptions: a function that
   calls _setjmp catches what __longjmp throws, and goes on behind the call
   that filled in this structure.  */
typedef struct __jmp_buf_internal_tag
  {
    /* The function's invocation, and which of its calls of _setjmp.  */
    void *__invocation;
    long int __label;
    /* The function's stack pointer.  */
    void *__sp;
    /* What __longjmp throws.  */
    struct
      {
	void *__env;
	int __val;
      } __thrown;
  } __jmp_buf[1];

/* The compiler knows _setjmp by its name, where it is called.  So sigsetjmp
   can't be a function that calls it.  */
#ifdef __USE_POSIX
# define sigsetjmp(env, savemask) \
  __extension__								      \
  ({									      \
    struct __jmp_buf_tag *__sigsetjmp_env = (env);			      \
    int __sigsetjmp_val = _setjmp (__sigsetjmp_env);			      \
    __sigsetjmp_val == 0						      \
    ? __sigjmp_save (__sigsetjmp_env, savemask) : __sigsetjmp_val;	      \
  })
#endif

/* (<pthread.h> includes this file where C++ declarations are C++'s.)  */
__BEGIN_DECLS
struct __jmp_buf_tag;
extern int __sigjmp_save (struct __jmp_buf_tag *__env, int __savemask);
__END_DECLS

/* For pthread_cleanup_push, which never wants the signal mask.  */
#define __sigsetjmp_cancel(env, savemask) \
  _setjmp ((struct __jmp_buf_tag *) (void *) (env))
__BEGIN_DECLS
extern int _setjmp (struct __jmp_buf_tag *__env) __THROWNL;
__END_DECLS

#endif /* bits/setjmp.h */
