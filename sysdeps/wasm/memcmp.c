/* Compare two ranges of memory.  WebAssembly version, with vectors.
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

#undef memcmp

/* The difference of the first bytes that differ in X and Y, which do.  */
static __always_inline int
order (uint64_t x, uint64_t y)
{
  int i = __builtin_ctzll (x ^ y) & 56;
  return (int) (x >> i & 255) - (int) (y >> i & 255);
}

int
memcmp (const void *s, const void *t, size_t n)
{
  const char *a = s, *b = t;
  if (n >= 16)
    {
      const char *e = a + n - 16;
      ptrdiff_t d = b - a;
      for (;;)
	{
#define SAME(p) wasm_i8x16_eq (wasm_v128_load (p), wasm_v128_load (p + d))
	  while (e - a >= 64
		 && wasm_i8x16_all_true (VEC_FOUR (wasm_v128_and, SAME, a)))
	    a += 64;
	  v128_t x = SAME (a);
	  if (!wasm_i8x16_all_true (x))
	    {
	      int i = __builtin_ctz (~wasm_i8x16_bitmask (x));
	      return (unsigned char) a[i] - (unsigned char) a[i + d];
	    }
	  if (a == e)
	    return 0;
	  a = a + 16 < e ? a + 16 : e;
	}
    }
  if (n >= 8)
    {
      uint64_t x = vec_get64 (a), y = vec_get64 (b);
      if (x == y)
	{
	  x = vec_get64 (a + n - 8), y = vec_get64 (b + n - 8);
	  if (x == y)
	    return 0;
	}
      return order (x, y);
    }
  if (n >= 4)
    {
      uint64_t x = vec_get32 (a) | (uint64_t) vec_get32 (a + n - 4) << 32;
      uint64_t y = vec_get32 (b) | (uint64_t) vec_get32 (b + n - 4) << 32;
      return x == y ? 0 : order (x, y);
    }
  for (size_t i = 0; i < n; i++)
    if (a[i] != b[i])
      return (unsigned char) a[i] - (unsigned char) b[i];
  return 0;
}
libc_hidden_builtin_def (memcmp)
#undef bcmp
weak_alias (memcmp, bcmp)
#undef __memcmpeq
strong_alias (memcmp, __memcmpeq)
libc_hidden_def (__memcmpeq)
