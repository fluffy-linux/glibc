/* Define symbols used by rseq.  Linux/WebAssembly version.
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

#include <stddef.h>
#include <sys/rseq.h>
#include <libc-symbols.h>

/* Before the definitions: these have the hidden names then.  */
rtld_hidden_proto (__rseq_size)
rtld_hidden_proto (__rseq_offset)

/* _rseq_size and _rseq_offset are for the library, which sets them, the
   others for programs, which only read them.  They stay zero: the kernel has
   no restartable sequences for WebAssembly.  */

unsigned int _rseq_size attribute_hidden;
extern const unsigned int __rseq_size __attribute__ ((alias ("_rseq_size")));
rtld_hidden_data_def (__rseq_size)

ptrdiff_t _rseq_offset attribute_hidden;
extern const ptrdiff_t __rseq_offset
  __attribute__ ((alias ("_rseq_offset")));
rtld_hidden_data_def (__rseq_offset)
