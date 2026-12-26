/* What the string functions with vectors share.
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

#ifndef _WASM_STRING_VECTOR_H
#define _WASM_STRING_VECTOR_H 1

#include <stddef.h>
#include <stdint.h>
#include <wasm_simd128.h>

/* Memory has no pages that could fault: a load is right if it stays below
   the memory's end, which is a multiple of 64 KiB.  So an aligned load of
   16 bytes always is, also when it reads beside a string, and an unaligned
   one is unless it begins in the last 15 bytes of a block of 64 KiB.  */
static __always_inline int
vec_loads (const void *p)
{
  return ((uintptr_t) p & 65535) <= 65520;
}

/* One bit for each byte of V that is zero.  */
static __always_inline uint32_t
vec_zeros (v128_t v)
{
  return wasm_i8x16_bitmask (wasm_i8x16_eq (v, wasm_i8x16_const_splat (0)));
}

/* WHAT (p) for four vectors in a row, joined by JOIN.  */
#define VEC_FOUR(join, what, p) \
  join (join (what (p), what (p + 16)), join (what (p + 32), what (p + 48)))

/* Fewer than 16 bytes, by the largest whole number.  */
#define VEC_NUMBER(bits) \
static __always_inline uint##bits##_t					\
vec_get##bits (const void *p)						\
{									\
  uint##bits##_t x;							\
  __builtin_memcpy_inline (&x, p, sizeof x);				\
  return x;								\
}									\
static __always_inline void						\
vec_put##bits (void *p, uint##bits##_t x)				\
{									\
  __builtin_memcpy_inline (p, &x, sizeof x);				\
}
VEC_NUMBER (16)
VEC_NUMBER (32)
VEC_NUMBER (64)
#undef VEC_NUMBER

#endif
