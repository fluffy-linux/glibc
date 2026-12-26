/* Startup code.  WebAssembly version.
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

#include <stddef.h>
#include <libc-start.h>

extern int main (int, char **, char **);
extern int __libc_start_main (int (*main) (int, char **, char **),
			      int argc, char **argv,
			      void (*init) (void), void (*fini) (void),
			      void (*rtld_fini) (void), void *stack_end)
     __attribute__ ((noreturn));

/* libc++abi's: calls main, and std::terminate for an exception that main
   doesn't catch.  An exception of WebAssembly unwinds the stack without
   looking for a handler first.  */
extern int __cxa_call_main (int (*) (int, char **, char **),
			    int, char **, char **) __attribute__ ((weak));

static int
call_main (int argc, char **argv, char **envp)
{
  if (__cxa_call_main != NULL)
    return __cxa_call_main (main, argc, argv, envp);
  return main (argc, argv, envp);
}

/* The program's entry.  Its first argument is the stack pointer, which points
   to the argument count; behind it lie the arguments, the environment and the
   auxiliary vector.  ld.so passes what is to be called at exit, too.  The
   kernel, which enters a static program here, passes 0 for it.  */
void
_start (long int *stack, void (*rtld_fini) (void))
{
  __libc_start_main (call_main, stack[0], (char **) &stack[1],
		     NULL, NULL, rtld_fini, stack);
}
