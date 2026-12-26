/* pthread initialization called from __libc_early_init.  WebAssembly version.
   Copyright (C) 2021-2026 Free Software Foundation, Inc.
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

#ifndef _PTHREAD_EARLY_INIT_H
#define _PTHREAD_EARLY_INIT_H 1

#include <nptl/nptl-stack.h>
#include <pthreadP.h>
#include <pthread_mutex_conf.h>

static inline void
__pthread_early_init (void)
{
  /* The size of a stack for a thread whose creator doesn't name one.  Elsewhere
     that is RLIMIT_STACK, 8 MiB as a rule, of which a thread gets the pages
     that it touches.  Here it gets all of them, at once, out of what the
     browser gives all programs together.  And it needs less: only variables
     whose address somebody takes are in memory, the others and the calls
     themselves are the engine's.  RLIMIT_STACK is about that stack, which every
     thread has besides (arch/wasm/kernel/binfmt_wasm.c), and says nothing of
     this one.  */
  size_t size = ARCH_STACK_DEFAULT_SIZE;

  /* Make sure it meets the minimum size that allocate_stack
     (allocatestack.c) will demand, which depends on the page size.  */
  const uintptr_t pagesz = GLRO(dl_pagesize);
  const size_t minstack = (pagesz + __nptl_tls_static_size_for_stack ()
                           + MINIMAL_REST_STACK);
  if (size < minstack)
    size = minstack;

  __default_pthread_attr.internal.stacksize = ALIGN_UP (size, pagesz);
  __default_pthread_attr.internal.guardsize = GLRO (dl_pagesize);

  __pthread_tunables_init ();
}

#endif  /* _PTHREAD_EARLY_INIT_H */
