/* The thread pointer.  WebAssembly version.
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

#ifndef _SYS_THREAD_POINTER_H
#define _SYS_THREAD_POINTER_H

/* A global of WebAssembly that the kernel makes for each thread and gives to
   all its instances, like the stack pointer.  (__builtin_thread_pointer is
   something else: where the file's thread-local variables are.)  */
__asm__ (".globaltype __thread_pointer, i64");

static inline void *
__thread_pointer (void)
{
  void *tp;
  __asm__ volatile ("global.get __thread_pointer\n\tlocal.set %0" : "=r" (tp));
  return tp;
}

#endif /* _SYS_THREAD_POINTER_H */
