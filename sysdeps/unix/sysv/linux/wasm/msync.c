/* Write a mapping's changes to its file.  WebAssembly version.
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
#include <pthreadP.h>
#include <stdint.h>
#include <sys/mman.h>
#include <sysdep.h>
#include <shared-map.h>

/* Only files mapped with MAP_SHARED to be written have any: there the program
   has a copy.  (MS_INVALIDATE: the copy doesn't become the file's contents
   anew.)  A thread may be cancelled here, as POSIX has it.  */
int
msync (void *addr, size_t len, int flags)
{
  int err = 0;

  __pthread_testcancel ();
  if (((uintptr_t) addr & 0xffff) != 0
      || (flags & ~(MS_ASYNC | MS_INVALIDATE | MS_SYNC)) != 0
      || (flags & (MS_ASYNC | MS_SYNC)) == (MS_ASYNC | MS_SYNC))
    err = EINVAL;
  else if (__shared_maps != NULL)
    __shared_maps_write (addr, len, false, &err);
  return err == 0 ? 0 : INLINE_SYSCALL_ERROR_RETURN_VALUE (err);
}
