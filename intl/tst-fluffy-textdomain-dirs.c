/* Test the default message catalog search list: every package's catalogs.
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

/* gettext looks for a domain's catalog in the directory it is bound to
   and then in every directory of _PATH_TEXTDOMAIN_DIRS
   (/sw/<pkg>/share/locale), in byte order.  The test mounts a /sw of its
   own, in a mount namespace of its own, gives packages there catalogs it
   writes itself (so that it needs no msgfmt), and binds domains to a
   directory of its own.  Each case runs in a new process: the list is
   expanded once a process.  Last, allocation failures (as
   posix/tst-glob-nomem): a lookup is run once to count its allocations,
   and then once for each of them with that one failing.  */

#include <errno.h>
#include <libintl.h>
#include <locale.h>
#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/mount.h>

#include <support/check.h>
#include <support/namespace.h>
#include <support/support.h>
#include <support/temp_file.h>
#include <support/xstdio.h>
#include <support/xunistd.h>

/* The test's directory to bind domains to.  */
static char *bound;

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
  if (count == shared->failing_allocation) { }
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

/* Write a message catalog DOMAIN.mo for LOCALE under DIR (made if it
   isn't there) translating MSGID to MSGSTR, and, if MSGID2 is not NULL,
   MSGID2 to MSGSTR2 (MSGID2 sorting after MSGID): a .mo file of its
   header entry and those, with no hash table, its originals sorted.  */
static void
write_mo (const char *dir, const char *locale, const char *domain,
	  const char *msgid, const char *msgstr,
	  const char *msgid2, const char *msgstr2)
{
  const char *orig[] = { "", msgid, msgid2 };
  const char *trans[] = { "Content-Type: text/plain; charset=UTF-8\n",
			  msgstr, msgstr2 };
  uint32_t n = msgid2 == NULL ? 2 : 3;
  /* The header, then the two tables of N (length, offset) pairs, then
     the strings, each with its NUL.  */
  uint32_t header[7] = { 0x950412de, 0, n, 28, 28 + 8 * n, 0, 28 + 16 * n };
  uint32_t tables[2][3][2];
  uint32_t offset = 28 + 16 * n;
  for (uint32_t i = 0; i < n; ++i)
    {
      tables[0][i][0] = strlen (orig[i]);
      tables[0][i][1] = offset;
      offset += strlen (orig[i]) + 1;
    }
  for (uint32_t i = 0; i < n; ++i)
    {
      tables[1][i][0] = strlen (trans[i]);
      tables[1][i][1] = offset;
      offset += strlen (trans[i]) + 1;
    }

  char *msgdir = xasprintf ("%s/%s/LC_MESSAGES", dir, locale);
  xmkdirp (msgdir, 0755);
  char *path = xasprintf ("%s/%s.mo", msgdir, domain);
  FILE *f = xfopen (path, "w");
  TEST_COMPARE (fwrite (header, sizeof header, 1, f), 1);
  TEST_COMPARE (fwrite (tables[0], 8, n, f), n);
  TEST_COMPARE (fwrite (tables[1], 8, n, f), n);
  for (uint32_t i = 0; i < n; ++i)
    TEST_COMPARE (fwrite (orig[i], strlen (orig[i]) + 1, 1, f), 1);
  for (uint32_t i = 0; i < n; ++i)
    TEST_COMPARE (fwrite (trans[i], strlen (trans[i]) + 1, 1, f), 1);
  xfclose (f);
  free (path);
  free (msgdir);
}

/* NAME in the bound directory, a temporary file.  */
static void
add_bound_temp_file (const char *name)
{
  char *path = xasprintf ("%s/%s", bound, name);
  add_temp_file (path);
  free (path);
}

/* Messages in German (the locale; LANGUAGE unset).  */
static void
german (void)
{
  TEST_COMPARE (unsetenv ("LANGUAGE"), 0);
  TEST_VERIFY_EXIT (setlocale (LC_ALL, "de_DE.UTF-8") != NULL);
}

/* A domain bound to a directory that has its catalog: the bound
   directory's, though a package has one too.  */
static void
bound_has_it (void *closure)
{
  german ();
  TEST_VERIFY_EXIT (bindtextdomain ("tst-own", bound) != NULL);
  TEST_COMPARE_STRING (dgettext ("tst-own", "hello"), "own");
}

/* A domain bound to a directory that lacks it: the first package's
   (in byte order), and a message that one lacks from the next package
   that has it; a message none has is not translated.  */
static void
bound_lacks_it (void *closure)
{
  german ();
  TEST_VERIFY_EXIT (bindtextdomain ("tst-pkg", bound) != NULL);
  TEST_COMPARE_STRING (dgettext ("tst-pkg", "hello"), "aa");
  TEST_COMPARE_STRING (dgettext ("tst-pkg", "zbye"), "zz-zbye");
  TEST_COMPARE_STRING (dgettext ("tst-pkg", "nothing"), "nothing");
}

/* A domain bound to no directory (glibc's own directory, as libc is):
   the packages'; a domain no one has is not translated.  */
static void
unbound (void *closure)
{
  german ();
  TEST_COMPARE_STRING (dgettext ("tst-pkg", "hello"), "aa");
  TEST_COMPARE_STRING (dgettext ("tst-none", "hello"), "hello");
}

/* Messages in the languages of LANGUAGE, in a German locale.  */
static void
language (const char *language)
{
  TEST_COMPARE (setenv ("LANGUAGE", language, 1), 0);
  TEST_VERIFY_EXIT (setlocale (LC_ALL, "de_DE.UTF-8") != NULL);
}

/* A catalog under a locale's name (pt_BR) is taken for that locale and
   not for its language alone (pt), whose next language's is; each case
   a process of its own (gettext keeps the translations it has found
   until the locale changes).  */
static void
by_locale (void *closure)
{
  language ("pt_BR");
  TEST_COMPARE_STRING (dgettext ("tst-pkg", "hello"), "pt_BR");
}

static void
by_language (void *closure)
{
  language ("pt:de");
  TEST_COMPARE_STRING (dgettext ("tst-pkg", "hello"), "aa");
}

/* A lookup in a language named by an alias (locale.alias, which
   expanding allocates) of a domain bound to a directory that lacks it,
   the default search list expanded on the way, with the allocation
   SHARED->FAILING_ALLOCATION failing: the translation, the next
   package's if loading the first one's failed, or, if the failure kept
   both from being found, the message itself.  */
static void
nomem (void *closure)
{
  language ("deutsch");
  TEST_VERIFY_EXIT (bindtextdomain ("tst-pkg", bound) != NULL);
  shared->allocation_count = 0;
  shared->counting = true;
  const char *got = dgettext ("tst-pkg", "hello");
  shared->counting = false;
  if (shared->failing_allocation == ~0U)
    TEST_COMPARE_STRING (got, "aa");
  else if (strcmp (got, "aa") != 0 && strcmp (got, "zz") != 0
	   && strcmp (got, "hello") != 0)
    FAIL ("allocation %u failing: \"%s\"", shared->failing_allocation, got);
}

/* No package has catalogs (an empty /sw): a bound directory's are still
   found, and nothing else.  */
static void
no_packages (void *closure)
{
  TEST_VERIFY_EXIT (support_enter_mount_namespace ());
  if (mount ("none", "/sw", "tmpfs", 0, NULL) != 0)
    FAIL_EXIT1 ("mount tmpfs on /sw: %m");
  german ();
  TEST_VERIFY_EXIT (bindtextdomain ("tst-own", bound) != NULL);
  TEST_COMPARE_STRING (dgettext ("tst-own", "hello"), "own");
  TEST_COMPARE_STRING (dgettext ("tst-pkg", "hello"), "hello");
}

static int
do_test (void)
{
  bound = support_create_temp_directory ("tst-fluffy-textdomain-dirs-");

  support_become_root ();
  if (!support_enter_mount_namespace ())
    FAIL_UNSUPPORTED ("cannot enter a mount namespace");
  if (mount ("none", "/sw", "tmpfs", 0, NULL) != 0)
    FAIL_UNSUPPORTED ("cannot mount a tmpfs on /sw: %m");

  /* The bound directory: tst-own only, removed with the test's
     temporary files, last made first.  */
  write_mo (bound, "de", "tst-own", "hello", "own", NULL, NULL);
  add_bound_temp_file ("de");
  add_bound_temp_file ("de/LC_MESSAGES");
  add_bound_temp_file ("de/LC_MESSAGES/tst-own.mo");

  /* Packages: two with tst-pkg in German, the first without one of its
     messages; one with it in Brazilian Portuguese; one with tst-own too,
     which the bound directory's comes before.  */
  write_mo ("/sw/aa-de/share/locale", "de", "tst-pkg", "hello", "aa",
	    NULL, NULL);
  write_mo ("/sw/zz-de/share/locale", "de", "tst-pkg", "hello", "zz",
	    "zbye", "zz-zbye");
  write_mo ("/sw/mm-pt/share/locale", "pt_BR", "tst-pkg", "hello", "pt_BR",
	    NULL, NULL);
  write_mo ("/sw/bb-de/share/locale", "de", "tst-own", "hello", "bb",
	    NULL, NULL);
  /* A package with an empty share/locale, and one whose share/locale is
     a file: neither has catalogs.  */
  xmkdirp ("/sw/ee-empty/share/locale", 0755);
  xmkdirp ("/sw/ff-file/share", 0755);
  support_write_file_string ("/sw/ff-file/share/locale", "");
  /* glibc's locale.alias, in its package (with no catalogs), giving
     the alias the allocation failures are looked up in.  */
  if (strncmp (LOCALE_ALIAS_PATH, "/sw/", 4) != 0)
    FAIL_UNSUPPORTED ("locale.alias is not in a package: %s",
		      LOCALE_ALIAS_PATH);
  xmkdirp (LOCALE_ALIAS_PATH, 0755);
  support_write_file_string (LOCALE_ALIAS_PATH "/locale.alias",
			     "deutsch de_DE.UTF-8\n");


  support_isolate_in_subprocess (bound_has_it, NULL);
  support_isolate_in_subprocess (bound_lacks_it, NULL);
  support_isolate_in_subprocess (unbound, NULL);
  support_isolate_in_subprocess (by_locale, NULL);
  support_isolate_in_subprocess (by_language, NULL);
  support_isolate_in_subprocess (no_packages, NULL);
  shared = support_shared_allocate (sizeof (*shared));
  shared->failing_allocation = ~0U;
  support_isolate_in_subprocess (nomem, NULL);
  unsigned int count = shared->allocation_count;
  TEST_VERIFY (count > 0);
  for (unsigned int i = 0; i < count; ++i)
    {
      shared->failing_allocation = i;
      support_isolate_in_subprocess (nomem, NULL);
    }
  support_shared_free (shared);
  shared = NULL;

  free (bound);
  return 0;
}

#include <support/test-driver.c>
