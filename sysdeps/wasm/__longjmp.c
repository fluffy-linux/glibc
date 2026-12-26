/* Restore the environment saved by _setjmp.  WebAssembly version.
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

#include <setjmpP.h>

/* Every frame between here and the function that called _setjmp is left by the
   engine.  Tag 1 is the compiler's __c_longjmp; its value is a pointer to the
   environment and the value.  */
void
__longjmp (__jmp_buf env, int val)
{
  env[0].__thrown.__env = env;
  env[0].__thrown.__val = val;
  __builtin_wasm_throw (1, &env[0].__thrown);
}
