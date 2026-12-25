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
   directory of its own.  Each case runs in a new process: which packages
   have a locale is found out once a process.  Last, allocation failures
   (as posix/tst-glob-nomem): a lookup is run once to count its
   allocations, and then once for each of them with that one failing; and
   __libc_freeres, which must free all that lookups allocated.  */

#include <array_length.h>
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
  return count == shared->failing_allocation;
}

/* The blocks allocated while TRACKING and not freed since.  */
static bool tracking;
static void *blocks[10000];
static size_t nblocks;

static void *
track (void *ptr)
{
  if (tracking && ptr != NULL)
    {
      TEST_VERIFY_EXIT (nblocks < array_length (blocks));
      blocks[nblocks++] = ptr;
    }
  return ptr;
}

static void
untrack (void *ptr)
{
  for (size_t i = 0; i < nblocks; ++i)
    if (blocks[i] == ptr)
      {
	blocks[i] = blocks[--nblocks];
	break;
      }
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
  return track (__libc_malloc (size));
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
  return track (__libc_calloc (a, b));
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
  void *result = __libc_realloc (ptr, size);
  if (result != NULL || size == 0)
    untrack (ptr);
  return track (result);
}

void
free (void *ptr)
{
  untrack (ptr);
  extern __typeof (free) __libc_free;
  __libc_free (ptr);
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

/* DIR in the bound directory, with a German catalog of DOMAIN.  */
static void
add_bound_catalog (const char *dir, const char *domain)
{
  static const char *const parts[] =
    { "%s", "%s/de", "%s/de/LC_MESSAGES", "%s/de/LC_MESSAGES/%s.mo" };
  for (size_t i = 0; i < array_length (parts); ++i)
    {
      char *name = xasprintf (parts[i], dir, domain);
      add_bound_temp_file (name);
      free (name);
    }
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
   not for its language alone (pt), whose next language's is.  */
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

/* The languages of LANGUAGE again, in the same process: gettext keeps the
   translations it has found until this counter changes.  */
static void
next_language (const char *language)
{
  extern int _nl_msg_cat_cntr;
  TEST_COMPARE (setenv ("LANGUAGE", language, 1), 0);
  ++_nl_msg_cat_cntr;
}

/* The forms of a locale's name, the most specific first, whatever package
   each is in (the packages' byte order would be another); of the codeset,
   as given, then normalized.  Then other languages in the same process,
   and the first one again.  */
static void
forms (void *closure)
{
  language ("sr_RS.UTF-8@latin");
  TEST_COMPARE_STRING (dgettext ("tst-forms", "all"), "sr_RS.UTF-8@latin");
  TEST_COMPARE_STRING (dgettext ("tst-forms", "in 1-4"), "sr_RS.utf8@latin");
  TEST_COMPARE_STRING (dgettext ("tst-forms", "in 1-3"), "sr_RS@latin");
  TEST_COMPARE_STRING (dgettext ("tst-forms", "in 1-2"), "sr_RS");
  TEST_COMPARE_STRING (dgettext ("tst-forms", "in 1"), "sr");
  next_language ("sr_RS");
  TEST_COMPARE_STRING (dgettext ("tst-forms", "all"), "sr_RS");
  next_language ("sr@latin");
  TEST_COMPARE_STRING (dgettext ("tst-forms", "all"), "sr");
  next_language ("sr_RS.utf8@latin");
  TEST_COMPARE_STRING (dgettext ("tst-forms", "all"), "sr_RS.utf8@latin");
  next_language ("sr_RS.ISO-8859-5");
  TEST_COMPARE_STRING (dgettext ("tst-forms", "all"), "sr_RS");
  next_language ("fr:de");
  TEST_COMPARE_STRING (dgettext ("tst-forms", "all"), "all");
  TEST_COMPARE_STRING (dgettext ("tst-pkg", "hello"), "aa");
  next_language ("sr_RS.UTF-8@latin");
  TEST_COMPARE_STRING (dgettext ("tst-forms", "all"), "sr_RS.UTF-8@latin");
  TEST_COMPARE_STRING (dgettext ("tst-forms", "in 1"), "sr");
}

/* Directories to bind a domain each to whose names have the characters of
   a search list in them.  */
static const char *const names[] = { "a:b", "*", "*/x" };

/* The catalogs in those are found.  And a bound directory is looked at for
   each domain: it may get a catalog after another one was looked for there
   in vain.  */
static void
bound_names (void *closure)
{
  german ();
  for (size_t i = 0; i < array_length (names); ++i)
    {
      char *domain = xasprintf ("tst-name%zu", i);
      char *dir = xasprintf ("%s/%s", bound, names[i]);
      TEST_VERIFY_EXIT (bindtextdomain (domain, dir) != NULL);
      TEST_COMPARE_STRING (dgettext (domain, "hello"), names[i]);
      free (dir);
      free (domain);
    }

  char *later = xasprintf ("%s/later", bound);
  TEST_VERIFY_EXIT (bindtextdomain ("tst-none", later) != NULL);
  TEST_COMPARE_STRING (dgettext ("tst-none", "hello"), "hello");
  write_mo (later, "de", "tst-later", "hello", "later", NULL, NULL);
  TEST_VERIFY_EXIT (bindtextdomain ("tst-later", later) != NULL);
  TEST_COMPARE_STRING (dgettext ("tst-later", "hello"), "later");
  free (later);
}

/* A lookup in a language named by an alias (locale.alias, which
   expanding allocates) of a domain bound to a directory that lacks it,
   the default search list expanded on the way, with the allocation
   SHARED->FAILING_ALLOCATION failing: the translation, the next
   package's if loading the first one's failed, or, if the failure kept
   both from being found, the message itself.  Then, with memory again,
   another domain's: a package is not taken to lack what could not be
   looked for.  */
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
  next_language ("de");
  TEST_COMPARE_STRING (dgettext ("tst-own", "hello"), "bb");
}

/* What lookups keep for the next ones, the catalogs and the packages'
   directories, __libc_freeres frees.  */
static void
freed (void *closure)
{
  tracking = true;
  german ();
  TEST_VERIFY_EXIT (bindtextdomain ("tst-own", bound) != NULL);
  TEST_COMPARE_STRING (dgettext ("tst-own", "hello"), "own");
  TEST_COMPARE_STRING (dgettext ("tst-pkg", "hello"), "aa");
  TEST_VERIFY (nblocks > 0);
  extern void __libc_freeres (void);
  __libc_freeres ();
  tracking = false;
  TEST_COMPARE (nblocks, 0);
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
  /* Those with catalogs of their own, and the one that gets its later.  */
  for (size_t i = 0; i < array_length (names); ++i)
    {
      char *dir = xasprintf ("%s/%s", bound, names[i]);
      char *domain = xasprintf ("tst-name%zu", i);
      write_mo (dir, "de", domain, "hello", names[i], NULL, NULL);
      add_bound_catalog (names[i], domain);
      free (domain);
      free (dir);
    }
  add_bound_catalog ("later", "tst-later");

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
  /* The forms of one locale's name, each in a package of its own.  */
  static const struct
  {
    const char *package, *locale, *msgid;
  } forms_there[] =
    {
      { "/sw/f1", "sr", "in 1" },
      { "/sw/f2", "sr_RS", "in 1-2" },
      { "/sw/f3", "sr_RS@latin", "in 1-3" },
      { "/sw/f4", "sr_RS.utf8@latin", "in 1-4" },
      { "/sw/f5", "sr_RS.UTF-8@latin", "in 1-5" },
    };
  for (size_t i = 0; i < array_length (forms_there); ++i)
    {
      char *dir = xasprintf ("%s/share/locale", forms_there[i].package);
      write_mo (dir, forms_there[i].locale, "tst-forms",
		"all", forms_there[i].locale,
		forms_there[i].msgid, forms_there[i].locale);
      free (dir);
    }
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
  support_isolate_in_subprocess (forms, NULL);
  support_isolate_in_subprocess (bound_names, NULL);
  support_isolate_in_subprocess (no_packages, NULL);
  support_isolate_in_subprocess (freed, NULL);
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
