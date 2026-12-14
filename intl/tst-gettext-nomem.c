/* Test gettext's lookup with allocations failing.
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

/* dgettext of a domain bound to a directory of the test's, whose catalog
   (written by the test, so that it needs no msgfmt) names its charset,
   so that the lookup sets up a conversion to the locale's.  It is run
   once to count its allocations, and then once for each of them with
   that one failing (as posix/tst-glob-nomem), each in a process of its
   own.  The lookup must then give the translation or, if the failure
   kept it from being found, the message itself, and not crash: the
   conversion's spec, which __gconv_create_spec allocates, was used
   unchecked, and its names freed uninitialized.  */

#include <errno.h>
#include <libintl.h>
#include <locale.h>
#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include <support/check.h>
#include <support/namespace.h>
#include <support/support.h>
#include <support/temp_file.h>
#include <support/xstdio.h>
#include <support/xunistd.h>

/* Allocation failures, in memory shared with the subprocesses.  */
struct shared_data
{
  /* Allocations counted so far, while COUNTING.  */
  volatile unsigned int allocation_count;
  /* The allocation that fails (~0U: none).  */
  volatile unsigned int failing_allocation;
  volatile bool counting;
};

static struct shared_data *shared;

static bool
fail_this_allocation (void)
{
  if (shared == NULL || !shared->counting)
    return false;
  unsigned int count = shared->allocation_count;
  shared->allocation_count = count + 1;
  return count == shared->failing_allocation;
}

void *
malloc (size_t size)
{
  if (fail_this_allocation ())
    {
      errno = ENOMEM;
      return NULL;
    }
  extern __typeof (malloc) __libc_malloc;
  return __libc_malloc (size);
}

void *
calloc (size_t a, size_t b)
{
  if (fail_this_allocation ())
    {
      errno = ENOMEM;
      return NULL;
    }
  extern __typeof (calloc) __libc_calloc;
  return __libc_calloc (a, b);
}

void *
realloc (void *ptr, size_t size)
{
  if (fail_this_allocation ())
    {
      errno = ENOMEM;
      return NULL;
    }
  extern __typeof (realloc) __libc_realloc;
  return __libc_realloc (ptr, size);
}

/* The directory the domain is bound to.  */
static char *bound;

/* Write PATH, a message catalog translating "hello" to "hallo", with its
   header entry: no hash table, the originals sorted.  */
static void
write_mo (const char *path)
{
  static const char orig[] = "\0hello";
  static const char trans[] = "Content-Type: text/plain; charset=UTF-8\n"
			      "\0hallo";
  const uint32_t header_len = sizeof "Content-Type: text/plain; "
			      "charset=UTF-8\n" - 1;
  /* The header, the two tables of (length, offset) pairs, the
     strings.  */
  uint32_t head[7] = { 0x950412de, 0, 2, 28, 44, 0, 60 };
  uint32_t tables[8] = { 0, 60, 5, 61,
			 header_len, 60 + sizeof orig,
			 5, 60 + sizeof orig + header_len + 1 };
  FILE *f = xfopen (path, "w");
  TEST_COMPARE (fwrite (head, sizeof head, 1, f), 1);
  TEST_COMPARE (fwrite (tables, sizeof tables, 1, f), 1);
  TEST_COMPARE (fwrite (orig, sizeof orig, 1, f), 1);
  TEST_COMPARE (fwrite (trans, sizeof trans, 1, f), 1);
  xfclose (f);
}

static void
lookup (void *closure)
{
  TEST_VERIFY_EXIT (setlocale (LC_ALL, "de_DE.UTF-8") != NULL);
  TEST_VERIFY_EXIT (bindtextdomain ("tst-gettext-nomem", bound) != NULL);
  shared->allocation_count = 0;
  shared->counting = true;
  const char *got = dgettext ("tst-gettext-nomem", "hello");
  shared->counting = false;
  if (shared->failing_allocation == ~0U)
    TEST_COMPARE_STRING (got, "hallo");
  else if (strcmp (got, "hallo") != 0 && strcmp (got, "hello") != 0)
    FAIL ("allocation %u failing: \"%s\"", shared->failing_allocation, got);
}

static int
do_test (void)
{
  bound = support_create_temp_directory ("tst-gettext-nomem-");
  /* Removed with the test's temporary files, last made first.  */
  char *dir = xasprintf ("%s/de", bound);
  xmkdir (dir, 0755);
  add_temp_file (dir);
  free (dir);
  dir = xasprintf ("%s/de/LC_MESSAGES", bound);
  xmkdir (dir, 0755);
  add_temp_file (dir);
  char *path = xasprintf ("%s/tst-gettext-nomem.mo", dir);
  write_mo (path);
  add_temp_file (path);
  free (path);
  free (dir);

  shared = support_shared_allocate (sizeof (*shared));
  shared->failing_allocation = ~0U;
  support_isolate_in_subprocess (lookup, NULL);
  unsigned int count = shared->allocation_count;
  TEST_VERIFY (count > 0);
  for (unsigned int i = 0; i < count; ++i)
    {
      shared->failing_allocation = i;
      support_isolate_in_subprocess (lookup, NULL);
    }
  support_shared_free (shared);
  shared = NULL;

  free (bound);
  return 0;
}

#include <support/test-driver.c>
