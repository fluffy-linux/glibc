/* Find the first occurrence of a character in a string, or its end.
   WebAssembly version, with vectors.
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

#undef __strchrnul
#undef strchrnul

/* Zero where the byte is W's, or 0: the smaller of the byte and its
   difference.  */
#define ENDS(p) \
  ({ v128_t v = wasm_v128_load (p);	\
     wasm_u8x16_min (v, wasm_v128_xor (v, w)); })

char *
__strchrnul (const char *s, int c)
{
  const v128_t w = wasm_i8x16_splat (c);
  const char *p = (const char *) ((uintptr_t) s & -16);
  uint32_t m = vec_zeros (ENDS (p)) >> ((uintptr_t) s & 15);
  if (m != 0)
    return (char *) s + __builtin_ctz (m);
  for (;;)
    {
      p += 16;
      if (((uintptr_t) p & 63) == 0)
	while (wasm_i8x16_all_true (VEC_FOUR (wasm_u8x16_min, ENDS, p)))
	  p += 64;
      m = vec_zeros (ENDS (p));
      if (m != 0)
	return (char *) p + __builtin_ctz (m);
    }
}
libc_hidden_def (__strchrnul)
weak_alias (__strchrnul, strchrnul)
