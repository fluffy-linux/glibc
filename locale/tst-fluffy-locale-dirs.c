/* Test the default locale search list: every package's compiled locales.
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

/* With LOCPATH unset, setlocale and newlocale look for a locale in every
   directory of _PATH_LOCALE_DIRS (/sw/<pkg>/lib/locale), in byte order,
   and with LOCPATH set, in its directories and then those; locale -a
   lists the locales of them all.  The test mounts a /sw of its own, in a
   mount namespace of its own, and gives packages there the build's
   de_DE.UTF-8 and en_US.UTF-8, and two more packages names for both.
   Each case runs in a new process: which packages have a locale is found
   out once a process.  */

#include <errno.h>
#include <langinfo.h>
#include <locale.h>
#include <stdlib.h>
#include <string.h>
#include <sys/mount.h>

#include <support/capture_subprocess.h>
#include <support/check.h>
#include <support/namespace.h>
#include <support/subprocess.h>
#include <support/support.h>
#include <support/temp_file.h>
#include <support/xunistd.h>

/* The test's directory for LOCPATH.  */
static char *locpath;

/* Set every category to NAME and return the name of Sunday in it, or
   NULL if setlocale failed.  */
static const char *
sunday (const char *name)
{
  if (setlocale (LC_ALL, name) == NULL)
    return NULL;
  return nl_langinfo (DAY_1);
}

/* The name of Sunday in a new locale NAME.  */
static void
check_newlocale (const char *name, const char *expected)
{
  locale_t l = newlocale (LC_ALL_MASK, name, 0);
  TEST_VERIFY_EXIT (l != 0);
  TEST_COMPARE_STRING (nl_langinfo_l (DAY_1, l), expected);
  freelocale (l);
}

/* LOCPATH unset: locales from several packages; of a name two packages
   have, the first package's; a name no package has.  */
static void
default_list (void *closure)
{
  TEST_COMPARE_STRING (sunday ("de_DE.UTF-8"), "Sonntag");
  TEST_COMPARE_STRING (sunday ("en_US.UTF-8"), "Sunday");
  TEST_COMPARE_STRING (sunday ("xx_XX.UTF-8"), "Sonntag");
  errno = 0;
  TEST_VERIFY (sunday ("fr_FR.UTF-8") == NULL);
  TEST_COMPARE (errno, ENOENT);
  check_newlocale ("en_US.UTF-8", "Sunday");
}

/* LOCPATH set: its directory first (its de_DE.UTF-8 is English), then
   the packages'.  */
static void
locpath_first (void *closure)
{
  TEST_COMPARE (setenv ("LOCPATH", locpath, 1), 0);
  TEST_COMPARE_STRING (sunday ("de_DE.UTF-8"), "Sunday");
  TEST_COMPARE_STRING (sunday ("xx_XX.UTF-8"), "Sonntag");
  check_newlocale ("de_DE.UTF-8", "Sunday");
  check_newlocale ("xx_XX.UTF-8", "Sonntag");
}

/* The name with the codeset as it was given before the one with it
   normalized, whatever package each is in; then other names in the same
   process, and the first one again.  */
static void
forms (void *closure)
{
  TEST_COMPARE_STRING (sunday ("yy_YY.UTF-8"), "Sunday");
  TEST_COMPARE_STRING (sunday ("yy_YY.utf8"), "Sonntag");
  TEST_COMPARE_STRING (sunday ("yy_YY.utf-8"), "Sonntag");
  TEST_VERIFY (sunday ("yy_YY") == NULL);
  check_newlocale ("yy_YY.UTF-8", "Sunday");
  check_newlocale ("yy_YY.utf8", "Sonntag");
}

/* A locale's name is no pattern: with the end of a search list in it, and
   the directory of LOCPATH, which has a de_DE.UTF-8 (GLOB.md 3.2: glob's
   {LIST}/NAME), it is still a name, that no package has.  */
static void
no_pattern (void *closure)
{
  char *name = xasprintf ("/x:%s}/de_DE.UTF-8", locpath);
  errno = 0;
  TEST_VERIFY (sunday (name) == NULL);
  TEST_COMPARE (errno, ENOENT);
  free (name);
}

/* newlocale is first to look, with LOCPATH set.  */
static void
newlocale_first (void *closure)
{
  TEST_COMPARE (setenv ("LOCPATH", locpath, 1), 0);
  check_newlocale ("xx_XX.UTF-8", "Sonntag");
}

/* No package has compiled locales (an empty /sw): nothing is found by
   default, and LOCPATH's locales still are.  */
static void
no_packages (void *closure)
{
  TEST_VERIFY_EXIT (support_enter_mount_namespace ());
  if (mount ("none", "/sw", "tmpfs", 0, NULL) != 0)
    FAIL_EXIT1 ("mount tmpfs on /sw: %m");
  errno = 0;
  TEST_VERIFY (sunday ("de_DE.UTF-8") == NULL);
  TEST_COMPARE (errno, ENOENT);
  TEST_COMPARE (setenv ("LOCPATH", locpath, 1), 0);
  TEST_COMPARE_STRING (sunday ("de_DE.UTF-8"), "Sunday");
  check_newlocale ("de_DE.UTF-8", "Sunday");
}

/* The output of the built locale program run with ARG.  */
static char *
run_locale (const char *arg)
{
  char *prog = xasprintf ("%s/locale/locale", support_objdir_root);
  char *argv[] = { prog, (char *) arg, NULL };
  char *envp[] = { (char *) "LC_ALL=C", NULL };
  struct support_spawn_wrapped *w
    = support_spawn_wrap (prog, argv, envp, support_spawn_wrap_force);
  struct support_capture_subprocess result
    = support_capture_subprogram (w->path, w->argv, w->envp);
  support_capture_subprocess_check (&result, arg, 0, sc_allow_stdout);
  char *out = xstrdup (result.out.buffer);
  support_capture_subprocess_free (&result);
  support_spawn_wrapped_free (w);
  free (prog);
  return out;
}

/* PATH, a symbolic link to the build's compiled locale NAME.  */
static void
link_locale (const char *name, const char *path)
{
  char *target = xasprintf ("%s/localedata/%s", support_objdir_root, name);
  xsymlink (target, path);
  free (target);
}

static int
do_test (void)
{
  /* (The test driver sets it to the build's locales.)  */
  TEST_COMPARE (unsetenv ("LOCPATH"), 0);
  locpath = support_create_temp_directory ("tst-fluffy-locale-dirs-");

  support_become_root ();
  if (!support_enter_mount_namespace ())
    FAIL_UNSUPPORTED ("cannot enter a mount namespace");
  if (mount ("none", "/sw", "tmpfs", 0, NULL) != 0)
    FAIL_UNSUPPORTED ("cannot mount a tmpfs on /sw: %m");

  xmkdirp ("/sw/aa-en/lib/locale", 0755);
  link_locale ("en_US.UTF-8", "/sw/aa-en/lib/locale/en_US.UTF-8");
  xmkdirp ("/sw/zz-de/lib/locale", 0755);
  link_locale ("de_DE.UTF-8", "/sw/zz-de/lib/locale/de_DE.UTF-8");
  xmkdirp ("/sw/mm-one/lib/locale", 0755);
  link_locale ("de_DE.UTF-8", "/sw/mm-one/lib/locale/xx_XX.UTF-8");
  xmkdirp ("/sw/nn-two/lib/locale", 0755);
  link_locale ("en_US.UTF-8", "/sw/nn-two/lib/locale/xx_XX.UTF-8");
  link_locale ("de_DE.UTF-8", "/sw/mm-one/lib/locale/yy_YY.utf8");
  link_locale ("en_US.UTF-8", "/sw/nn-two/lib/locale/yy_YY.UTF-8");
  /* A package with an empty locale directory, and one whose lib/locale
     is a file: neither has locales.  */
  xmkdirp ("/sw/ee-empty/lib/locale", 0755);
  xmkdirp ("/sw/ff-file/lib", 0755);
  support_write_file_string ("/sw/ff-file/lib/locale", "");
  char *path = xasprintf ("%s/de_DE.UTF-8", locpath);
  link_locale ("en_US.UTF-8", path);
  add_temp_file (path);
  free (path);

  support_isolate_in_subprocess (default_list, NULL);
  support_isolate_in_subprocess (locpath_first, NULL);
  support_isolate_in_subprocess (forms, NULL);
  support_isolate_in_subprocess (no_pattern, NULL);
  support_isolate_in_subprocess (newlocale_first, NULL);
  support_isolate_in_subprocess (no_packages, NULL);

  /* locale -a lists each name once; -v names the directory of the first
     package that has it.  */
  char *out = run_locale ("-a");
  TEST_COMPARE_STRING (out, "C\nPOSIX\nde_DE.UTF-8\nen_US.UTF-8\n"
		       "xx_XX.UTF-8\nyy_YY.UTF-8\nyy_YY.utf8\n");
  free (out);
  out = run_locale ("-av");
  TEST_VERIFY (strstr (out, "directory: /sw/aa-en/lib/locale/en_US.UTF-8\n")
	       != NULL);
  TEST_VERIFY (strstr (out, "directory: /sw/mm-one/lib/locale/xx_XX.UTF-8\n")
	       != NULL);
  TEST_VERIFY (strstr (out, "/sw/nn-two/lib/locale/xx_XX.UTF-8") == NULL);
  free (out);

  free (locpath);
  return 0;
}

#include <support/test-driver.c>
