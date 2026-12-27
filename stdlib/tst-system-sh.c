/* Test that system runs its shell as "sh -c", as POSIX says.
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

/* The system's own shell, not that of a container as in tst-system: where it
   is bash (Fluffy: /sw/bash/bin/sh -> bash), it must be in POSIX mode.  */

#include <paths.h>
#include <stdlib.h>
#include <support/check.h>
#include <unistd.h>

static int
do_test (void)
{
  if (access (_PATH_BSHELL, X_OK) != 0)
    FAIL_UNSUPPORTED ("no shell: %s", _PATH_BSHELL);

  TEST_COMPARE (system ("test -z \"$BASH_VERSION\""
                        " || case :$SHELLOPTS: in *:posix:*) ;; *) exit 1;; esac"),
                0);
  return 0;
}

#include <support/test-driver.c>
