/* Change the size of a mapping.  Linux/WebAssembly version.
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

/* A mapping can grow where it is as long as the pages behind it are free.  It
   can't move without being copied.  */
void *
__mremap (void *addr, size_t old_len, size_t new_len, int flags, ...)
{
  size_t old = MEMORY_PAGES (old_len), new = MEMORY_PAGES (new_len);

  if ((flags & ~MREMAP_MAYMOVE) != 0 || old == 0 || new == 0)
    return (void *) INLINE_SYSCALL_ERROR_RETURN_VALUE (EINVAL);
  if (new < old)
    __munmap ((char *) addr + (new << 16), (old - new) << 16);
  if (new <= old)
    return addr;

  struct shared_map *m = __shared_map_find (addr);
  if (m != NULL)
    {
      /* It gets a new place, with what the file has there.  */
      if (!(flags & MREMAP_MAYMOVE))
	return (void *) INLINE_SYSCALL_ERROR_RETURN_VALUE (ENOMEM);
      __shared_maps_write (addr, old << 16, false, NULL);
      void *p = __mmap (NULL, new_len, PROT_READ | PROT_WRITE, MAP_SHARED,
			m->fd, m->offset + ((char *) addr - m->addr));
      if (p != MAP_FAILED)
	__munmap (addr, old << 16);
      return p;
    }

  size_t end = MEMORY_PAGES (addr) + old;
  internal_sigset_t signals;
  __memory_lock_take (&signals);
  bool taken = __memory_take (end, end + new - old);
  __memory_lock_give (&signals);
  if (taken)
    return addr;
  if (!(flags & MREMAP_MAYMOVE))
    return (void *) INLINE_SYSCALL_ERROR_RETURN_VALUE (ENOMEM);

  void *p = __mmap (NULL, new_len, PROT_READ | PROT_WRITE,
		    MAP_PRIVATE | MAP_ANONYMOUS, -1, 0);
  if (p != MAP_FAILED)
    {
      memcpy (p, addr, old << 16);
      __munmap (addr, old << 16);
    }
  return p;
}
libc_hidden_def (__mremap)
weak_alias (__mremap, mremap)
