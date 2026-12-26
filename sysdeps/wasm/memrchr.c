/* Find the last occurrence of a byte in a range.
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

#undef __memrchr
#undef memrchr

void *
__memrchr (const void *s, int c, size_t n)
{
  if (n == 0)
    return NULL;
  const v128_t w = wasm_i8x16_splat (c);
  const char *last = (const char *) s + n - 1;
  const char *p = (const char *) ((uintptr_t) last & -16);
#define SAME(p) wasm_i8x16_bitmask (wasm_i8x16_eq (wasm_v128_load (p), w))
  /* Without the bytes behind the last one.  */
  uint32_t m = SAME (p) & (0xffff >> (15 - ((uintptr_t) last & 15)));
  while (m == 0)
    {
      if (p <= (const char *) s)
	return NULL;
      p -= 16;
      m = SAME (p);
    }
  p += 31 - __builtin_clz (m);
  return p >= (const char *) s ? (void *) p : NULL;
}
libc_hidden_def (__memrchr)
weak_alias (__memrchr, memrchr)
