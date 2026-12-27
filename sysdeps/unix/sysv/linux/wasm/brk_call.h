/* Grow or shrink the program's heap.  Linux/WebAssembly version.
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

#include <sys/param.h>
#include <memory-pages.h>

/* What the brk system call does elsewhere: the result is the new end of the
   heap, or the old one if it can't move.  The heap ends where a mapping is in
   its way.  The memory never shrinks, so what the heap gets back must be
   cleared.  */
static inline void *
__brk_call (void *addr)
{
  char *new = addr, *old;
  internal_sigset_t signals;

  __memory_lock_take (&signals);
  old = __memory_break;
  if (new >= __heap_base && MEMORY_PAGES (new) < MEMORY_PAGES (old))
    memset (&__memory_free[MEMORY_PAGES (new)], 1,
	    MEMORY_PAGES (old) - MEMORY_PAGES (new));
  else if (new < __heap_base
	   || !__memory_take (MEMORY_PAGES (old), MEMORY_PAGES (new)))
    new = old;
  /* The rest of the last page.  */
  if (new > old)
    memset (old, 0, MIN (new, MEMORY_PAGE (MEMORY_PAGES (old))) - old);
  __memory_break = new;
  __memory_lock_give (&signals);
  return new;
}
