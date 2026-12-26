/* Set a signal's action.  Linux/WebAssembly version.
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

#include <signal.h>

/* The kernel calls this function, whose address it has from sigaction, on the
   stack where the handler shall run, at the end of the system call that the
   signal interrupts.  SIGINFO is the action's SA_SIGINFO.  The handler leaves
   by returning, or by longjmp, which goes through the kernel's call as an
   exception.  */
static void
call_handler (void *handler, long int siginfo, int sig, siginfo_t *info,
	      void *context)
{
  if (siginfo)
    ((void (*) (int, siginfo_t *, void *)) handler) (sig, info, context);
  else
    ((void (*) (int)) handler) (sig);
}

/* The kernel's structure is arm64's, which has this member.  */
#define SA_RESTORER	0x04000000
#define SET_SA_RESTORER(kact, act) \
  (kact)->sa_restorer = (void (*) (void)) call_handler
#define RESET_SA_RESTORER(act, kact)	(act)->sa_restorer = NULL

#include <sysdeps/unix/sysv/linux/libc_sigaction.c>
