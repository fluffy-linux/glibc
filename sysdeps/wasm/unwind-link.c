/* Unwinding needs no library.  WebAssembly version.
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

#ifdef SHARED

#include <pointer_guard.h>
#include <unwind-link.h>

/* pthread_exit and pthread_cancel leave a thread's stack by an exception
   (nptl/unwind.c), which the engine unwinds.  Other machines have libgcc_s
   for that, and these functions ask here whether it is there.  Only backtrace
   calls something of it; but nobody can walk over the frames of a WebAssembly
   stack, so there are none.  */

static _Unwind_Reason_Code
no_backtrace (_Unwind_Trace_Fn callback, void *arg)
{
  return _URC_END_OF_STACK;
}

static struct unwind_link nothing;

struct unwind_link *
__libc_unwind_link_get (void)
{
  /* UNWIND_LINK_PTR demangles it.  */
  __typeof (nothing.ptr__Unwind_Backtrace) f = no_backtrace;
  PTR_MANGLE (f);
  nothing.ptr__Unwind_Backtrace = f;
  return &nothing;
}
libc_hidden_def (__libc_unwind_link_get)

void
__libc_unwind_link_after_fork (void)
{
}

void
__libc_unwind_link_freeres (void)
{
}

#endif /* SHARED */
