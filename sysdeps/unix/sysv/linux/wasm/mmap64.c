/* Allocate pages of memory.  Linux/WebAssembly version.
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
#include <sys/param.h>
#include <unistd.h>
#include <memory-pages.h>
#include <shared-map.h>
#include <not-cancel.h>

char __memory_free[MEMORY_PAGES_MAX];
size_t __memory_end;
char *__memory_break = __heap_base;
__libc_lock_define_initialized (, __memory_lock)

/* Take N pages in a row: the first free ones; or those free ones that lie at
   the end, and the rest from the kernel; or new ones.  */
static char *
allocate (size_t n)
{
  size_t found = 0, i = 0;
  while (i < __memory_end && found < n)
    found = __memory_free[i++] ? found + 1 : 0;
  if (found > 0 && __memory_take (i - found, i - found + n))
    return MEMORY_PAGE (i - found);
  return __memory_more (n);
}

/* A mapping is memory of the program's own: zeros, or a copy of a part of a
   file.  With MAP_SHARED, who only reads gets the file as it is now; who
   writes, see shared-map.h (ld.so doesn't).  Anonymous memory is shared only
   with children, which will have a copy instead when there is a fork.  There
   is no protection: PROT is ignored.  */
void *
__mmap64 (void *addr, size_t len, int prot, int flags, int fd, off64_t offset)
{
  size_t n = MEMORY_PAGES (len), record = 0;
  internal_sigset_t signals;
  char *p;

  if (len == 0 || (offset & 0xffff) != 0)
    return (void *) INLINE_SYSCALL_ERROR_RETURN_VALUE (EINVAL);
  if (len > (size_t) MEMORY_PAGE (MEMORY_PAGES_MAX))
    return (void *) INLINE_SYSCALL_ERROR_RETURN_VALUE (ENOMEM);
  if ((flags & MAP_TYPE) != MAP_PRIVATE && !(flags & MAP_ANONYMOUS)
      && (prot & PROT_WRITE))
    {
      if (IS_IN (rtld) || (flags & MAP_FIXED))
	return (void *) INLINE_SYSCALL_ERROR_RETURN_VALUE (ENODEV);
      record = MEMORY_PAGES (SHARED_RECORD_SIZE (len));
    }

  if (flags & MAP_FIXED)
    {
      /* Only pages that exist already, which this replaces.  */
      p = addr;
      if (((uintptr_t) p & 0xffff) != 0)
	return (void *) INLINE_SYSCALL_ERROR_RETURN_VALUE (EINVAL);
      if (MEMORY_PAGES (p) + n > __builtin_wasm_memory_size (0))
	return (void *) INLINE_SYSCALL_ERROR_RETURN_VALUE (ENOMEM);
      __memory_lock_take (&signals);
      memset (&__memory_free[MEMORY_PAGES (p)], 0, n);
      __memory_lock_give (&signals);
      __memory_clear (p, n << 16);
    }
  else
    {
      __memory_lock_take (&signals);
      p = allocate (n + record);
      __memory_lock_give (&signals);
      if (p == NULL)
	return (void *) INLINE_SYSCALL_ERROR_RETURN_VALUE (ENOMEM);
    }

  if (!(flags & MAP_ANONYMOUS))
    for (size_t done = 0; done < len; )
      {
	ssize_t r = __pread64_nocancel (fd, p + done, len - done,
					offset + done);
	if (r < 0)
	  {
	    int err = errno;
	    __munmap (p, (n + record) << 16);
	    return (void *) INLINE_SYSCALL_ERROR_RETURN_VALUE (err);
	  }
	if (r == 0)
	  break;
	done += r;
      }
#if !IS_IN (rtld)
  if (record != 0)
    {
      int err = __shared_map_new (p + (n << 16), p, len, fd, offset);
      if (err != 0)
	{
	  __munmap (p, (n + record) << 16);
	  return (void *) INLINE_SYSCALL_ERROR_RETURN_VALUE (err);
	}
    }
#endif
  return p;
}
weak_alias (__mmap64, mmap64)
libc_hidden_def (__mmap64)
weak_alias (__mmap64, mmap)
strong_alias (__mmap64, __mmap)
libc_hidden_def (__mmap)
