/* Give pages of memory back.  Linux/WebAssembly version.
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
#include <string.h>
#include <sys/mman.h>
#include <sysdep.h>
#include <memory-pages.h>
#include <shared-map.h>

/* The memory can't shrink.  The pages wait for the next mmap, which clears
   them.  */
int
__munmap (void *addr, size_t len)
{
  size_t first = MEMORY_PAGES (addr), n = MEMORY_PAGES (len);

  if (((uintptr_t) addr & 0xffff) != 0 || len == 0
      || first + n > __builtin_wasm_memory_size (0))
    return INLINE_SYSCALL_ERROR_RETURN_VALUE (EINVAL);
#if !IS_IN (rtld)
  struct shared_map *left = NULL;
  if (__shared_maps != NULL)
    left = __shared_maps_write (addr, n << 16, true, NULL);
#endif
  internal_sigset_t signals;
  __memory_lock_take (&signals);
#if !IS_IN (rtld)
  for (; left != NULL; left = left->next)
    memset (&__memory_free[MEMORY_PAGES (left)], 1,
	    MEMORY_PAGES (SHARED_RECORD_SIZE (left->pages * SHARED_PAGE)));
#endif
  memset (&__memory_free[first], 1, n);
  __memory_lock_give (&signals);
  return 0;
}
libc_hidden_def (__munmap)
weak_alias (__munmap, munmap)
