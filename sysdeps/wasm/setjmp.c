/* Save the calling environment.  WebAssembly version.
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
#include <stddef.h>

/* The compiler replaces every call of _setjmp by one of __wasm_setjmp, whose
   result is 0, and puts into the function that contains it a handler for the
   exceptions of tag __c_longjmp.  The handler asks __wasm_setjmp_test
   whether the environment has been filled in by this invocation of the
   function.  If so it goes on behind the call that has this LABEL, with the
   value that has been thrown; if not it throws again.  */

void
__wasm_setjmp (jmp_buf env, int label, void *invocation)
{
  env[0].__jmpbuf[0].__invocation = invocation;
  env[0].__jmpbuf[0].__label = label;
  env[0].__jmpbuf[0].__sp = __builtin_frame_address (0);
  env[0].__mask_was_saved = 0;
}

int
__wasm_setjmp_test (jmp_buf env, void *invocation)
{
  return (env[0].__jmpbuf[0].__invocation == invocation
	  ? env[0].__jmpbuf[0].__label : 0);
}
