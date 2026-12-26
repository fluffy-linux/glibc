/* Compare at most N bytes of two strings.  WebAssembly version, with vectors.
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

#undef strncmp

int
strncmp (const char *a, const char *b, size_t n)
{
  while (n != 0)
    {
      if (__builtin_expect (vec_loads (a) & vec_loads (b), 1))
	{
	  v128_t v = wasm_v128_load (a), w = wasm_v128_load (b);
	  v128_t x = wasm_v128_and (wasm_i8x16_eq (v, w), v);
	  if (!wasm_i8x16_all_true (x))
	    {
	      size_t i = __builtin_ctz (vec_zeros (x));
	      return i < n ? (unsigned char) a[i] - (unsigned char) b[i] : 0;
	    }
	  if (n <= 16)
	    return 0;
	  a += 16;
	  b += 16;
	  n -= 16;
	}
      else
	for (int i = 0; i < 16 && n != 0; i++, a++, b++, n--)
	  if (*a != *b || *a == 0)
	    return (unsigned char) *a - (unsigned char) *b;
    }
  return 0;
}
libc_hidden_builtin_def (strncmp)
