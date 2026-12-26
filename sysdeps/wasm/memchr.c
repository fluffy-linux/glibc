/* Find the first occurrence of a byte in a range.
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

#undef memchr

#define SAME(p) wasm_i8x16_eq (wasm_v128_load (p), w)

void *
__memchr (const void *s, int c, size_t n)
{
  if (n == 0)
    return NULL;
  const v128_t w = wasm_i8x16_splat (c);
  const char *p = (const char *) ((uintptr_t) s & -16);
  const char *last = (const char *) s + n - 1;
  if (last < (const char *) s)
    last = (const char *) UINTPTR_MAX;
  uint32_t m = wasm_i8x16_bitmask (SAME (p)) & (-1u << ((uintptr_t) s & 15));
  while (m == 0)
    {
      if ((size_t) (last - p) < 16)
	return NULL;
      p += 16;
      if (((uintptr_t) p & 63) == 0)
	while ((size_t) (last - p) >= 64
	       && !wasm_v128_any_true (VEC_FOUR (wasm_v128_or, SAME, p)))
	  p += 64;
      m = wasm_i8x16_bitmask (SAME (p));
    }
  p += __builtin_ctz (m);
  return p <= last ? (void *) p : NULL;
}
weak_alias (__memchr, memchr)
libc_hidden_builtin_def (memchr)
