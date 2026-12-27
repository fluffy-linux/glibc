/* The pages of the program's memory.  Linux/WebAssembly version.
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

#ifndef _MEMORY_PAGES_H
#define _MEMORY_PAGES_H 1

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>
#include <string.h>
#include <sys/mman.h>
#include <sysdep.h>
#include <internal-signals.h>
#include <libc-lock.h>

/* A program has one memory, which begins at address 0 and can only grow, by
   pages of 64 KiB.  The kernel lets it grow, and that is all that its mmap
   does: so it knows how large the program is, and can refuse.  What becomes of
   the pages is the library's business: munmap keeps them for the next mmap.
   The program must not ask WebAssembly for the memory's size: the memory may
   have been another program's before and be larger than what is ours.  */

/* Behind the program's data lies the next file's: there is no place for a heap
   that grows.  Page 1 is the stack's: so sbrk fails, and malloc takes
   mappings.  */
#define __heap_base ((char *) 0x10000)

/* The address of page number N, and how many pages SIZE bytes need.  */
#define MEMORY_PAGE(n)		((char *) ((uintptr_t) (n) << 16))
#define MEMORY_PAGES(size)	(((uintptr_t) (size) + 0xffff) >> 16)

/* The library's programs are lowered to a memory of 32-bit addresses.  */
#define MEMORY_PAGES_MAX	(1 << 16)

/* For every page 1 if munmap has given it back, and 0 if it is in use or not
   ours.  (ld.so has pages and a table of its own.)  */
extern char __memory_free[MEMORY_PAGES_MAX] attribute_hidden;

/* Behind the last page that the kernel gave to this library.  */
extern size_t __memory_end attribute_hidden;

/* The end of the heap, which begins at __heap_base.  __curbrk isn't it: that
   is what brk remembers of the kernel's answers.  */
extern char *__memory_break attribute_hidden;
__libc_lock_define (extern, __memory_lock attribute_hidden)

/* While a thread has the lock it gets no signal.  Its handler may call _Fork,
   which has to wait for the lock (arch-fork.h) and would do so for ever; or
   mmap, which other machines' kernels do whatever the program was at.  */
static inline void
__memory_lock_take (internal_sigset_t *signals)
{
  internal_signal_block_all (signals);
  __libc_lock_lock (__memory_lock);
}

static inline void
__memory_lock_give (const internal_sigset_t *signals)
{
  __libc_lock_unlock (__memory_lock);
  internal_signal_restore_set (signals);
}

/* Make zeros of the LEN bytes at P, but write only where there is something
   else.  A page that the program has never written isn't in the computer's
   memory yet, and zeros would bring it there.  (Each thread that ends gives
   away its stack, of which it has used some KB.)  */
static inline void
__memory_clear (char *p, size_t len)
{
  const size_t block = 4096;	/* A page of most computers.  */

  for (; len >= block; p += block, len -= block)
    if (*p != 0 || memcmp (p, p + 1, block - 1) != 0)
      memset (p, 0, block);
  memset (p, 0, len);
}

/* N new pages from the kernel, which are zero, or NULL.  */
static inline char *
__memory_more (size_t n)
{
  long int p = INTERNAL_SYSCALL_CALL (mmap, NULL, n << 16,
				      PROT_READ | PROT_WRITE,
				      MAP_PRIVATE | MAP_ANONYMOUS, -1, 0);
  if (INTERNAL_SYSCALL_ERROR_P (p))
    return NULL;
  __memory_end = MEMORY_PAGES (p) + n;
  return (char *) p;
}

/* Take the pages from number FROM up to TO for a mapping, or the heap, that
   ends at FROM, if nobody else has one of them, and clear them.  The kernel's
   last page may be among them or right before them: then it is asked for the
   rest.  */
static inline bool
__memory_take (size_t from, size_t to)
{
  size_t old = from;

  if (to > MEMORY_PAGES_MAX)
    return false;
  while (old < to && __memory_free[old])
    old++;
  if (old < to)
    {
      if (old != __memory_end)
	return false;
      char *p = __memory_more (to - old);
      if (p == NULL)
	return false;
      if (p != MEMORY_PAGE (old))
	{
	  /* ld.so was faster, or this library in ld.so's place.  */
	  memset (&__memory_free[MEMORY_PAGES (p)], 1, to - old);
	  return false;
	}
    }
  memset (&__memory_free[from], 0, old - from);
  __memory_clear (MEMORY_PAGE (from), (old - from) << 16);
  return true;
}

#endif /* memory-pages.h */
