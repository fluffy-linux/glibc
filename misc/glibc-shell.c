/* popen, system and wordexp, which run the shell, as a library of their own.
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

#include <stdio.h>
#include <stdlib.h>
#include <wordexp.h>

FILE *
popen (const char *command, const char *mode)
{
  return __libc_popen (command, mode);
}

int
system (const char *line)
{
  return __libc_system (line);
}

int
wordexp (const char *words, wordexp_t *pwordexp, int flags)
{
  return __libc_wordexp (words, pwordexp, flags);
}
