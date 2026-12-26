/* Determine the length of a string.  WebAssembly version, with vectors.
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

#include <string.h>
#include <string-vector.h>

#undef strlen

#ifdef STRLEN
# define __strlen STRLEN
#endif

size_t
__strlen (const char *s)
{
  const char *p = (const char *) ((uintptr_t) s & -16);
  uint32_t m = vec_zeros (wasm_v128_load (p)) >> ((uintptr_t) s & 15);
  if (m != 0)
    return __builtin_ctz (m);
  /* One vector at a time to the next 64 byte block, then four.  */
  for (;;)
    {
      p += 16;
      if (((uintptr_t) p & 63) == 0)
	while (wasm_i8x16_all_true (VEC_FOUR (wasm_u8x16_min,
					      wasm_v128_load, p)))
	  p += 64;
      m = vec_zeros (wasm_v128_load (p));
      if (m != 0)
	return p - s + __builtin_ctz (m);
    }
}
#ifndef STRLEN
weak_alias (__strlen, strlen)
libc_hidden_builtin_def (strlen)
#endif
