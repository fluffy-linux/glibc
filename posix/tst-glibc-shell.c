/* Test popen, system and wordexp as programs are linked with them.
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

#include <dlfcn.h>
#include <paths.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/wait.h>
#include <unistd.h>
#include <wordexp.h>
#include <gnu/lib-names.h>
#include <support/check.h>
#include <support/xdlfcn.h>
#include <support/xstdio.h>

#ifdef OLD
/* As a program calls them that was linked before they were in a library of
   their own.  */
# include <shlib-compat.h>
# if TEST_COMPAT (libc, GLIBC_2_0, GLIBC_2_44)
compat_symbol_reference (libc, popen, popen, GLIBC_2_1);
compat_symbol_reference (libc, system, system, GLIBC_2_0);
compat_symbol_reference (libc, wordexp, wordexp, GLIBC_2_1);
#  define HAVE_OLD
# endif
#endif

static int
do_test (void)
{
  /* Only a program that asks for them has the library.  */
  void *lib = dlopen (LIBGLIBC_SHELL_SO, RTLD_LAZY | RTLD_NOLOAD);
#ifdef OLD
# ifndef HAVE_OLD
  FAIL_UNSUPPORTED ("no program is older than libglibc-shell here");
# endif
  TEST_VERIFY (lib == NULL);
#else
  TEST_VERIFY_EXIT (lib != NULL);
  TEST_VERIFY (xdlsym (lib, "system") == (void *) system);
#endif

  if (access (_PATH_BSHELL, X_OK) != 0)
    FAIL_UNSUPPORTED ("no shell: %s", _PATH_BSHELL);

  TEST_VERIFY (system (NULL) != 0);
  int status = system ("exit 3");
  TEST_VERIFY (WIFEXITED (status));
  TEST_COMPARE (WEXITSTATUS (status), 3);

  char line[80];
  FILE *fp = popen ("echo hello; exit 4", "r");
  TEST_VERIFY_EXIT (fp != NULL);
  TEST_VERIFY_EXIT (fgets (line, sizeof line, fp) != NULL);
  TEST_COMPARE_STRING (line, "hello\n");
  status = pclose (fp);
  TEST_VERIFY (WIFEXITED (status));
  TEST_COMPARE (WEXITSTATUS (status), 4);

  wordexp_t we;
  TEST_COMPARE (wordexp ("a $(echo b)", &we, 0), 0);
  TEST_COMPARE (we.we_wordc, 2);
  TEST_COMPARE_STRING (we.we_wordv[1], "b");
  wordfree (&we);
  return 0;
}

#include <support/test-driver.c>
