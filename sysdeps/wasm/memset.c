/* Fill memory.  WebAssembly version, with vectors.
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

#undef memset

void *
memset (void *dst, int c, size_t n)
{
  char *d = dst;
  if (n <= 16)
    {
      uint64_t x = (unsigned char) c * 0x0101010101010101u;
      if (n >= 8)
	{
	  vec_put64 (d, x);
	  vec_put64 (d + n - 8, x);
	}
      else if (n >= 4)
	{
	  vec_put32 (d, x);
	  vec_put32 (d + n - 4, x);
	}
      else if (n >= 2)
	{
	  vec_put16 (d, x);
	  vec_put16 (d + n - 2, x);
	}
      else if (n == 1)
	*d = c;
      return dst;
    }
  if (n <= 64)
    {
      v128_t v = wasm_i8x16_splat (c);
      wasm_v128_store (d, v);
      wasm_v128_store (d + n - 16, v);
      if (n > 32)
	{
	  wasm_v128_store (d + 16, v);
	  wasm_v128_store (d + n - 32, v);
	}
      return dst;
    }
  if (n <= 256)
    {
      v128_t v = wasm_i8x16_splat (c);
      char *e = d + n - 32;
      for (; d < e; d += 32)
	{
	  wasm_v128_store (d, v);
	  wasm_v128_store (d + 16, v);
	}
      wasm_v128_store (e, v);
      wasm_v128_store (e + 16, v);
      return dst;
    }
  __asm__ volatile ("local.get %0\n\tlocal.get %1\n\tlocal.get %2\n\t"
		    "memory.fill 0" : : "r" (d), "r" (c), "r" (n) : "memory");
  return dst;
}
libc_hidden_builtin_def (memset)
