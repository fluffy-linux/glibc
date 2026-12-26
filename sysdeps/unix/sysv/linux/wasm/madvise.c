/* Advice about the use of memory.  Linux/WebAssembly version.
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
#include <memory-pages.h>
#include <sys/mman.h>
#include <sysdep.h>

int
__madvise (void *addr, size_t len, int advice)
{
  switch (advice)
    {
    case MADV_DONTNEED:
    case MADV_DONTNEED_LOCKED:
      /* The program counts on zeros.  */
      __memory_clear (addr, len);
      return 0;

    case MADV_REMOVE:
    case MADV_DONTFORK:
    case MADV_WIPEONFORK:
    case MADV_GUARD_INSTALL:
      /* It would count on these too, and nobody does them.  */
      return INLINE_SYSCALL_ERROR_RETURN_VALUE (EINVAL);

    default:
      /* The others have no effect that a program can see.  */
      return 0;
    }
}
libc_hidden_def (__madvise)
weak_alias (__madvise, madvise)
