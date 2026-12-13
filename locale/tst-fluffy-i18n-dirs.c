/* Test localedef's default search lists: every package's locale sources.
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

/* localedef looks for a locale source, a charmap and a repertoire map
   after I18NPATH's directories in every directory of _PATH_LOCALE_SOURCE_DIRS
   (/sw/<pkg>/share/i18n/locales), _PATH_CHARMAP_DIRS and
   _PATH_REPERTOIREMAP_DIRS, in byte order, and locale -m lists the
   charmaps of them all.  The test mounts a /sw of its own, in a mount
   namespace of its own, gives a package there the source tree's locale
   sources and charmaps (as glibc-i18n has them), and others sources and
   maps of their own, and runs the built localedef and locale.  */

#include <langinfo.h>
#include <locale.h>
#include <paths.h>
#include <stdlib.h>
#include <string.h>
#include <sys/mount.h>
#include <sys/stat.h>

#include <support/capture_subprocess.h>
#include <support/check.h>
#include <support/namespace.h>
#include <support/subprocess.h>
#include <support/support.h>
#include <support/temp_file.h>
#include <support/xunistd.h>

/* The test's directory, where locales are compiled to, and its
   I18NPATH.  */
static char *dir;

/* Run the built PROGRAM (locale/PROGRAM) with ARGV's arguments (ending in
   NULL), I18NPATH set to the test's own sources if WITH_I18NPATH; its
   exit status must be STATUS.  Returns what it wrote to stdout and
   stderr, joined.  */
static char *
run (const char *program, bool with_i18npath, int status,
     const char *const *args)
{
  char *prog = xasprintf ("%s/locale/%s", support_objdir_root, program);
  const char *argv[10] = { prog };
  size_t n = 1;
  for (; args[n - 1] != NULL; ++n)
    argv[n] = args[n - 1];
  argv[n] = NULL;
  char *i18npath = xasprintf ("I18NPATH=%s/i18npath", dir);
  char *envp[] = { (char *) "LC_ALL=C",
		   with_i18npath ? i18npath : NULL, NULL };
  struct support_spawn_wrapped *w
    = support_spawn_wrap (prog, (char *const *) argv, envp,
			  support_spawn_wrap_force);
  struct support_capture_subprocess result
    = support_capture_subprogram (w->path, w->argv, w->envp);
  support_capture_subprocess_check (&result, program, status,
				    sc_allow_stdout | sc_allow_stderr);
  char *out = xasprintf ("%s%s", result.out.buffer ?: "",
			 result.err.buffer ?: "");
  support_capture_subprocess_free (&result);
  support_spawn_wrapped_free (w);
  free (i18npath);
  free (prog);
  return out;
}

/* Compile locale SOURCE with charmap CHARMAP (NULL: the default) into
   the test's directory as NAME; localedef's exit status must be
   STATUS (1: warnings, which the source tree's locales give with some
   charmaps).  */
static void
compile (const char *source, const char *charmap, const char *name,
	 bool with_i18npath, int status)
{
  char *out = xasprintf ("%s/%s", dir, name);
  const char *args[] = { "-c", "-i", source, "-f", charmap, out, NULL };
  if (charmap == NULL)
    {
      args[3] = out;
      args[4] = NULL;
    }
  free (run ("localedef", with_i18npath, status, args));
  free (out);
}

/* The name of Sunday in the test's compiled locale NAME (LOCPATH the
   test's directory), or NULL if there is none.  */
static const char *
sunday (const char *name)
{
  TEST_COMPARE (setenv ("LOCPATH", dir, 1), 0);
  locale_t l = newlocale (LC_ALL_MASK, name, 0);
  if (l == 0)
    return NULL;
  const char *s = xstrdup (nl_langinfo_l (DAY_1, l));
  freelocale (l);
  return s;
}

/* PATH, a symbolic link to the source tree's TARGET.  */
static void
link_source (const char *target, const char *path)
{
  char *t = xasprintf ("%s/%s", support_srcdir_root, target);
  xsymlink (t, path);
  free (t);
}

static int
do_test (void)
{
  dir = support_create_temp_directory ("tst-fluffy-i18n-dirs-");

  support_become_root ();
  if (!support_enter_mount_namespace ())
    FAIL_UNSUPPORTED ("cannot enter a mount namespace");
  if (mount ("none", "/sw", "tmpfs", 0, NULL) != 0)
    FAIL_UNSUPPORTED ("cannot mount a tmpfs on /sw: %m");
  /* And the test's directory, which it compiles locales into.  */
  if (mount ("none", dir, "tmpfs", 0, NULL) != 0)
    FAIL_EXIT1 ("mount tmpfs on %s: %m", dir);

  /* zz-i18n: the source tree's sources and charmaps.  */
  xmkdirp ("/sw/zz-i18n/share/i18n", 0755);
  link_source ("localedata/locales", "/sw/zz-i18n/share/i18n/locales");
  link_source ("localedata/charmaps", "/sw/zz-i18n/share/i18n/charmaps");
  /* mm-mine: a locale of its own that copies one of zz-i18n's, a charmap
     of its own, and a repertoire map with a syntax error (so that
     localedef names it when it reads it).  */
  xmkdirp ("/sw/mm-mine/share/i18n/locales", 0755);
  support_write_file_string ("/sw/mm-mine/share/i18n/locales/xx_XX",
			     "LC_CTYPE\ncopy \"fr_FR\"\nEND LC_CTYPE\n"
			     "LC_COLLATE\ncopy \"fr_FR\"\nEND LC_COLLATE\n"
			     "LC_TIME\ncopy \"fr_FR\"\nEND LC_TIME\n"
			     "LC_NUMERIC\ncopy \"fr_FR\"\nEND LC_NUMERIC\n"
			     "LC_MONETARY\ncopy \"fr_FR\"\nEND LC_MONETARY\n"
			     "LC_MESSAGES\ncopy \"fr_FR\"\nEND LC_MESSAGES\n"
			     "LC_PAPER\ncopy \"fr_FR\"\nEND LC_PAPER\n"
			     "LC_NAME\ncopy \"fr_FR\"\nEND LC_NAME\n"
			     "LC_ADDRESS\ncopy \"fr_FR\"\nEND LC_ADDRESS\n"
			     "LC_TELEPHONE\ncopy \"fr_FR\"\nEND LC_TELEPHONE\n"
			     "LC_MEASUREMENT\ncopy \"fr_FR\"\n"
			     "END LC_MEASUREMENT\n"
			     "LC_IDENTIFICATION\ncopy \"fr_FR\"\n"
			     "END LC_IDENTIFICATION\n");
  xmkdirp ("/sw/mm-mine/share/i18n/charmaps", 0755);
  link_source ("localedata/charmaps/UTF-8",
	       "/sw/mm-mine/share/i18n/charmaps/TST-MAP");
  xmkdirp ("/sw/mm-mine/share/i18n/repertoiremaps", 0755);
  support_write_file_string ("/sw/mm-mine/share/i18n/repertoiremaps/tst-rep",
			     "CHARIDS\nbogus\nEND CHARIDS\n");
  /* aa-first: a de_DE of its own (en_US's), which comes before
     zz-i18n's, and an empty charmaps directory.  */
  xmkdirp ("/sw/aa-first/share/i18n/locales", 0755);
  link_source ("localedata/locales/en_US",
	       "/sw/aa-first/share/i18n/locales/de_DE");
  xmkdirp ("/sw/aa-first/share/i18n/charmaps", 0755);
  /* A package whose share/i18n is a file: no sources.  */
  xmkdirp ("/sw/ff-file/share", 0755);
  support_write_file_string ("/sw/ff-file/share/i18n", "");
  /* I18NPATH's: a de_DE of its own (zz-i18n's, so German).  */
  char *i18npath = xasprintf ("%s/i18npath/locales", dir);
  xmkdirp (i18npath, 0755);
  char *path = xasprintf ("%s/de_DE", i18npath);
  link_source ("localedata/locales/de_DE", path);
  free (path);
  free (i18npath);

  /* The first package's source (aa-first's de_DE, English), copying
     from the others' (en_US copies i18n and translit_combining, in
     zz-i18n), the charmap in the next package's that has it.  */
  compile ("de_DE", "UTF-8", "first", false, 0);
  TEST_COMPARE_STRING (sunday ("first"), "Sunday");
  /* A source copying from another package's.  */
  compile ("xx_XX", "UTF-8", "copied", false, 0);
  TEST_COMPARE_STRING (sunday ("copied"), "dimanche");
  /* I18NPATH's first.  */
  compile ("de_DE", "UTF-8", "i18npath", true, 0);
  TEST_COMPARE_STRING (sunday ("i18npath"), "Sonntag");
  /* A charmap by its file's name in a package, by an alias in a file of
     another (ISO-IR-100 is ISO-8859-1's), and the default
     (ANSI_X3.4-1968).  */
  compile ("en_US", "TST-MAP", "mine", false, 0);
  TEST_COMPARE_STRING (sunday ("mine"), "Sunday");
  compile ("en_US", "ISO-IR-100", "alias", false, 0);
  TEST_COMPARE_STRING (sunday ("alias"), "Sunday");
  compile ("en_US", NULL, "default", false, 0);
  TEST_COMPARE_STRING (sunday ("default"), "Sunday");

  /* A repertoire map in a package: read (its syntax error named, a
     warning).  */
  char *rep = xasprintf ("%s/rep", dir);
  char *out = run ("localedef", false, 0,
		   (const char *[]) { "-c", "-u", "tst-rep", "-i", "en_US",
				      "-f", "UTF-8", rep, NULL });
  free (rep);
  TEST_VERIFY (strstr (out, "/sw/mm-mine/share/i18n/repertoiremaps/tst-rep")
	       != NULL);
  free (out);

  /* locale -m: every package's charmaps, each name once.  */
  out = run ("locale", false, 0, (const char *[]) { "-m", NULL });
  TEST_VERIFY (strstr (out, "\nTST-MAP\n") != NULL);
  const char *utf8 = strstr (out, "\nUTF-8\n");
  TEST_VERIFY (utf8 != NULL && strstr (utf8 + 1, "\nUTF-8\n") == NULL);
  TEST_VERIFY (strstr (out, "\nISO-8859-1\n") != NULL);
  free (out);
  /* localedef --help names the lists.  */
  out = run ("localedef", false, 0, (const char *[]) { "--help", NULL });
  TEST_VERIFY (strstr (out, _PATH_CHARMAP_DIRS) != NULL);
  free (out);

  /* No package's sources (an empty /sw): no locale is compiled.  */
  if (mount ("none", "/sw", "tmpfs", 0, NULL) != 0)
    FAIL_EXIT1 ("mount tmpfs on /sw: %m");
  compile ("de_DE", "UTF-8", "none", false, 4);
  TEST_VERIFY (sunday ("none") == NULL);

  if (umount (dir) != 0)
    FAIL_EXIT1 ("umount %s: %m", dir);
  free (dir);
  return 0;
}

#include <support/test-driver.c>
