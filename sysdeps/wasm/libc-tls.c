/* Initialization code for TLS in statically linked application.  WebAssembly
   version.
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

#include <csu/libc-tls.c>

/* The compiler finds the thread-local variables of every file with this
   function: also those of a static program, which are module 1.  */
void *
__tls_get_addr (tls_index *ti)
{
  return ((char *) THREAD_DTV ()[ti->ti_module].pointer.val + ti->ti_offset
	  + TLS_DTV_OFFSET);
}
