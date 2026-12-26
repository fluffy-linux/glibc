/* Copy a string, and return the address of its end.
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

#undef __stpcpy
#undef stpcpy

char *
__stpcpy (char *restrict d, const char *restrict s)
{
  for (;;)
    {
      if (__builtin_expect (vec_loads (s), 1))
	{
	  v128_t v = wasm_v128_load (s);
	  if (!wasm_i8x16_all_true (v))
	    {
	      size_t i = __builtin_ctz (vec_zeros (v));
	      memmove (d, s, i + 1);
	      return d + i;
	    }
	  wasm_v128_store (d, v);
	  s += 16;
	  d += 16;
	}
      else
	for (int i = 0; i < 16; i++)
	  if ((*d++ = *s++) == 0)
	    return d - 1;
    }
}
weak_alias (__stpcpy, stpcpy)
libc_hidden_def (__stpcpy)
libc_hidden_builtin_def (stpcpy)
