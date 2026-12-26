/* Copy memory, also to a place that overlaps.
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

#undef memmove

/* Any overlap is right, too: up to 64 bytes, everything is read before the
   first write.  */
void *
memmove (void *dst, const void *src, size_t n)
{
  char *d = dst;
  const char *s = src;
  if (n <= 16)
    {
      if (n >= 8)
	{
	  uint64_t x = vec_get64 (s), y = vec_get64 (s + n - 8);
	  vec_put64 (d, x);
	  vec_put64 (d + n - 8, y);
	}
      else if (n >= 4)
	{
	  uint32_t x = vec_get32 (s), y = vec_get32 (s + n - 4);
	  vec_put32 (d, x);
	  vec_put32 (d + n - 4, y);
	}
      else if (n >= 2)
	{
	  uint16_t x = vec_get16 (s), y = vec_get16 (s + n - 2);
	  vec_put16 (d, x);
	  vec_put16 (d + n - 2, y);
	}
      else if (n == 1)
	*d = *s;
      return dst;
    }
  if (n <= 32)
    {
      v128_t x = wasm_v128_load (s), y = wasm_v128_load (s + n - 16);
      wasm_v128_store (d, x);
      wasm_v128_store (d + n - 16, y);
      return dst;
    }
  if (n <= 64)
    {
      v128_t x = wasm_v128_load (s), y = wasm_v128_load (s + 16);
      v128_t z = wasm_v128_load (s + n - 32), w = wasm_v128_load (s + n - 16);
      wasm_v128_store (d, x);
      wasm_v128_store (d + 16, y);
      wasm_v128_store (d + n - 32, z);
      wasm_v128_store (d + n - 16, w);
      return dst;
    }
  /* The engine's own copy is the fastest for much, but costs 6 to 15 ns to
     begin with.  */
  if (n <= 256)
    {
      ptrdiff_t by = d - s;
      if ((size_t) by >= n)
	{
	  /* Forwards; the last 64 bytes are read first, in case the ends
	     overlap.  */
	  const char *f = s + n - 64;
	  v128_t x = wasm_v128_load (f), y = wasm_v128_load (f + 16);
	  v128_t z = wasm_v128_load (f + 32), w = wasm_v128_load (f + 48);
	  char *e = d + n - 64;
	  for (; d < e; d += 32)
	    {
	      v128_t v = wasm_v128_load (d - by);
	      v128_t u = wasm_v128_load (d - by + 16);
	      wasm_v128_store (d, v);
	      wasm_v128_store (d + 16, u);
	    }
	  wasm_v128_store (e, x);
	  wasm_v128_store (e + 16, y);
	  wasm_v128_store (e + 32, z);
	  wasm_v128_store (e + 48, w);
	  return dst;
	}
    }
  __asm__ volatile ("local.get %0\n\tlocal.get %1\n\tlocal.get %2\n\t"
		    "memory.copy 0, 0"
		    : : "r" (d), "r" (s), "r" (n) : "memory");
  return dst;
}
libc_hidden_builtin_def (memmove)
