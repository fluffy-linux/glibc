/* Copyright (C) 1995-2026 Free Software Foundation, Inc.
   Contributed by Ulrich Drepper <drepper@gnu.ai.mit.edu>, 1995.

   This program is free software: you can redistribute it and/or modify
   it under the terms of the GNU Lesser General Public License as published by
   the Free Software Foundation; either version 2.1 of the License, or
   (at your option) any later version.

   This program is distributed in the hope that it will be useful,
   but WITHOUT ANY WARRANTY; without even the implied warranty of
   MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
   GNU Lesser General Public License for more details.

   You should have received a copy of the GNU Lesser General Public License
   along with this program.  If not, see <https://www.gnu.org/licenses/>.  */

/* Tell glibc's <string.h> to provide a prototype for stpcpy().
   This must come before <config.h> because <config.h> may include
   <features.h>, and once <features.h> has been included, it's too late.  */
#ifndef _GNU_SOURCE
# define _GNU_SOURCE	1
#endif

#ifdef HAVE_CONFIG_H
# include <config.h>
#endif

#include <string.h>

#if defined _LIBC || defined HAVE_ARGZ_H
# include <argz.h>
#endif
#include <ctype.h>
#include <sys/types.h>
#include <stdlib.h>
#if IS_IN (libc)
# include <fswc-index.h>
# include <libc-lock.h>
# include <limits.h>
# include <stdbool.h>
# include <unistd.h>
#endif

#include "loadinfo.h"

/* On some strange systems still no definition of NULL is found.  Sigh!  */
#ifndef NULL
# if defined __STDC__ && __STDC__
#  define NULL ((void *) 0)
# else
#  define NULL 0
# endif
#endif

/* @@ end of prolog @@ */

#ifdef _LIBC
/* Rename the non ANSI C functions.  This is required by the standard
   because some ANSI C functions will require linking with this object
   file and the name space must not be polluted.  */
# ifndef stpcpy
#  define stpcpy(dest, src) __stpcpy(dest, src)
# endif
#else
# ifndef HAVE_STPCPY
static char *stpcpy (char *dest, const char *src);
# endif
#endif

/* (locale/programs/locarchive.c includes this file for
   _nl_normalize_codeset alone.)  */
#if IS_IN (libc)

/* Define function which are usually not available.  */

#if defined HAVE_ARGZ_COUNT
# undef __argz_count
# define __argz_count argz_count
#else
/* Returns the number of strings in ARGZ.  */
static size_t
argz_count__ (const char *argz, size_t len)
{
  size_t count = 0;
  while (len > 0)
    {
      size_t part_len = strlen (argz);
      argz += part_len + 1;
      len -= part_len + 1;
      count++;
    }
  return count;
}
# undef __argz_count
# define __argz_count(argz, len) argz_count__ (argz, len)
#endif	/* !_LIBC && !HAVE_ARGZ_COUNT */

#if defined HAVE_ARGZ_STRINGIFY
# undef __argz_stringify
# define __argz_stringify argz_stringify
#else
/* Make '\0' separated arg vector ARGZ printable by converting all the '\0's
   except the last into the character SEP.  */
static void
argz_stringify__ (char *argz, size_t len, int sep)
{
  while (len > 0)
    {
      size_t part_len = strlen (argz);
      argz += part_len;
      len -= part_len + 1;
      if (len > 0)
	*argz++ = sep;
    }
}
# undef __argz_stringify
# define __argz_stringify(argz, len, sep) argz_stringify__ (argz, len, sep)
#endif	/* !_LIBC && !HAVE_ARGZ_STRINGIFY */

#ifdef _LIBC
#elif defined HAVE_ARGZ_NEXT
# undef __argz_next
# define __argz_next argz_next
#else
static char *
argz_next__ (char *argz, size_t argz_len, const char *entry)
{
  if (entry)
    {
      if (entry < argz + argz_len)
        entry = strchr (entry, '\0') + 1;

      return entry >= argz + argz_len ? NULL : (char *) entry;
    }
  else
    if (argz_len > 0)
      return argz;
    else
      return 0;
}
# undef __argz_next
# define __argz_next(argz, len, entry) argz_next__ (argz, len, entry)
#endif	/* !_LIBC && !HAVE_ARGZ_NEXT */


/* Fluffy looks for locales and message catalogs in every package, by search
   lists with a wildcard (GLOB.md 3.2: /sw/<pkg>/lib/locale).  With every
   language installed that is hundreds of directories, nearly all without
   the locale asked for.  So which packages have a directory of a locale's
   name is found out once a process (setlocale (LC_ALL, "") asks for one name
   in a dozen categories, a program for one in all its domains): NAME is an
   element of a list and a form of the locale's name,
   /sw/<star>/lib/locale/de_DE, and DIRS the directories it stands for, in
   order, an argz vector of DIRS_LEN bytes.  What is mounted under /sw does
   not change under a running process.  */
struct locale_dirs
{
  struct locale_dirs *next;
  char *dirs;
  size_t dirs_len;
  char name[];
};
static struct locale_dirs *known_locale_dirs;
__libc_lock_define_initialized (static, known_locale_dirs_lock)

static bool
add_dir (const struct fswc_candidate *c, void *closure)
{
  struct locale_dirs *d = closure;
  if (c->hint == FSWC_ABSENT || c->hint == FSWC_TOOLONG
      || (c->hint == FSWC_KERNEL && __access (c->path, F_OK) != 0))
    return true;
  return __argz_add (&d->dirs, &d->dirs_len, c->path) == 0;
}

/* The directories of NAME, whose first DIR_LEN bytes are the element, or
   NULL if memory ran out.  */
static const struct locale_dirs *
find_locale_dirs (struct fswc_call *call, const char *name, size_t dir_len)
{
  struct locale_dirs *d;

  __libc_lock_lock (known_locale_dirs_lock);
  for (d = known_locale_dirs; d != NULL; d = d->next)
    if (strcmp (d->name, name) == 0)
      break;
  if (d == NULL)
    {
      enum { SCRATCH_CAP = 64 * 1024 };
      size_t name_size = strlen (name) + 1;
      char *scratch = malloc (SCRATCH_CAP + PATH_MAX);
      d = calloc (1, sizeof (*d) + name_size);
      if (d != NULL)
	memcpy (d->name, name, name_size);
      if (d != NULL && scratch != NULL
	  && __fswc_walk (call, name, dir_len, name + dir_len + 1,
			  scratch + SCRATCH_CAP, PATH_MAX, scratch, SCRATCH_CAP,
			  add_dir, d) == 0)
	{
	  d->next = known_locale_dirs;
	  known_locale_dirs = d;
	}
      else if (d != NULL)
	{
	  free (d->dirs);
	  free (d);
	  d = NULL;
	}
      free (scratch);
    }
  __libc_lock_unlock (known_locale_dirs_lock);
  return d;
}

void
_nl_l10nflist_freeres (void)
{
  while (known_locale_dirs != NULL)
    {
      struct locale_dirs *d = known_locale_dirs;
      known_locale_dirs = d->next;
      free (d->dirs);
      free (d);
    }
}

/* Append DIR/FILENAME to the argz vector *FILES of *FILES_LEN bytes if
   there is such a file.  Returns false if memory ran out.  */
static bool
add_file (char **files, size_t *files_len, const char *dir,
	  const char *filename)
{
  size_t size = strlen (dir) + 1 + strlen (filename) + 1;
  char *longer = realloc (*files, *files_len + size);
  if (longer == NULL)
    return false;
  *files = longer;
  stpcpy (stpcpy (stpcpy (longer + *files_len, dir), "/"), filename);
  if (__access (longer + *files_len, F_OK) == 0)
    *files_len += size;
  return true;
}

/* Write the locale's name, of the parts in MASK, to CP.  Returns its end.  */
static char *
add_name (char *cp, int mask, const char *language, const char *territory,
	  const char *codeset, const char *normalized_codeset,
	  const char *modifier)
{
  cp = stpcpy (cp, language);

  if ((mask & XPG_TERRITORY) != 0)
    {
      *cp++ = '_';
      cp = stpcpy (cp, territory);
    }
  if ((mask & XPG_CODESET) != 0)
    {
      *cp++ = '.';
      cp = stpcpy (cp, codeset);
    }
  if ((mask & XPG_NORM_CODESET) != 0)
    {
      *cp++ = '.';
      cp = stpcpy (cp, normalized_codeset);
    }
  if ((mask & XPG_MODIFIER) != 0)
    {
      *cp++ = '@';
      cp = stpcpy (cp, modifier);
    }
  return cp;
}

/* The entry of a file is found by the file's name (no DIRLIST: DIRLIST_LEN
   is 0).  That of a search list, by the list, the locale's name as it was
   asked for (so that the next lookup, which has not taken it apart yet,
   finds it) and FILENAME, and it only refers to the entries of the files
   there are.  */
struct loaded_l10nfile *
_nl_make_l10nflist (struct loaded_l10nfile **l10nfile_list,
		    const char *dirlist, size_t dirlist_len,
		    int mask, const char *language, const char *territory,
		    const char *codeset, const char *normalized_codeset,
		    const char *modifier,
		    const char *filename, int do_allocate)
{
  char *abs_filename;
  struct loaded_l10nfile *last = NULL;
  struct loaded_l10nfile *retval;
  char *cp;
  size_t entries;
  int cnt;

  /* Allocate room for the full file name.  */
  size_t size = (dirlist_len
		 + strlen (language)
		 + ((mask & XPG_TERRITORY) != 0
		    ? strlen (territory) + 1 : 0)
		 + ((mask & XPG_CODESET) != 0
		    ? strlen (codeset) + 1 : 0)
		 + ((mask & XPG_NORM_CODESET) != 0
		    ? strlen (normalized_codeset) + 1 : 0)
		 + ((mask & XPG_MODIFIER) != 0
		    ? strlen (modifier) + 1 : 0)
		 + 1 + strlen (filename) + 1);
  abs_filename = (char *) malloc (size);

  if (abs_filename == NULL)
    return NULL;

  retval = NULL;
  last = NULL;

  /* Construct file name.  */
  cp = abs_filename;
  if (dirlist_len != 0)
    {
      memcpy (cp, dirlist, dirlist_len);
      __argz_stringify (cp, dirlist_len, ':');
      cp += dirlist_len;
      cp[-1] = '/';
      cp = add_name (cp, mask & ~XPG_NORM_CODESET, language, territory,
		     codeset, normalized_codeset, modifier);
      *cp++ = '/';
    }
  stpcpy (cp, filename);

  /* Look in list of already loaded domains whether it is already
     available.  */
  last = NULL;
  for (retval = *l10nfile_list; retval != NULL; retval = retval->next)
    if (retval->filename != NULL)
      {
	int compare = strcmp (retval->filename, abs_filename);
	if (compare == 0)
	  /* We found it!  */
	  break;
	if (compare < 0)
	  {
	    /* It's not in the list.  */
	    retval = NULL;
	    break;
	  }

	last = retval;
      }

  if (retval != NULL || do_allocate == 0)
    {
      free (abs_filename);
      return retval;
    }

  /* The files of the search list, an argz vector: of each form of the
     locale's name, the most specific one first, those in each directory of
     the list in turn.  */
  char *files = NULL;
  size_t files_len = 0;
  struct fswc_call call = { 0 };
  char *name = malloc (size);
  bool ok = name != NULL;
  for (cnt = mask; cnt >= 0; --cnt)
    if ((cnt & ~mask) == 0
	/* No directory's name has the codeset twice.  */
	&& ((cnt & XPG_CODESET) == 0 || (cnt & XPG_NORM_CODESET) == 0))
      {
	/* Iterate over all elements of the DIRLIST.  */
	char *dir = NULL;

	while (ok && (dir = __argz_next ((char *) dirlist, dirlist_len, dir))
		     != NULL)
	  {
	    size_t dir_len = strlen (dir);
	    cp = __mempcpy (name, dir, dir_len);
	    *cp++ = '/';
	    add_name (cp, cnt, language, territory, codeset,
		      normalized_codeset, modifier);
	    /* A directory the program or LOCPATH names stands for itself, and
	       is looked at each time: it may get its files later.  */
	    struct locale_dirs itself = { .dirs = name,
					  .dirs_len = strlen (name) + 1 };
	    const struct locale_dirs *d = &itself;
	    if (strstr (dir, "/*/") != NULL)
	      d = find_locale_dirs (&call, name, dir_len);
	    ok = d != NULL;
	    char *found = NULL;
	    while (ok && (found = __argz_next (d->dirs, d->dirs_len, found))
			 != NULL)
	      ok = add_file (&files, &files_len, found, filename);
	  }
      }
  free (name);

  retval = NULL;
  if (ok)
    retval = (struct loaded_l10nfile *)
      malloc (sizeof (*retval) + (__argz_count (files, files_len)
				  * sizeof (struct loaded_l10nfile *)));
  if (retval == NULL)
    {
      free (files);
      free (abs_filename);
      return NULL;
    }

  retval->filename = abs_filename;
  /* We do not try to load data for a search list's entry, ever.  */
  retval->decided = dirlist_len != 0;
  retval->data = NULL;

  if (last == NULL)
    {
      retval->next = *l10nfile_list;
      *l10nfile_list = retval;
    }
  else
    {
      retval->next = last->next;
      last->next = retval;
    }

  entries = 0;
  char *file = NULL;
  while ((file = __argz_next (files, files_len, file)) != NULL)
    retval->successor[entries++]
      = _nl_make_l10nflist (l10nfile_list, NULL, 0, 0, "", NULL, NULL, NULL,
			    NULL, file, 1);
  free (files);
  retval->successor[entries] = NULL;

  return retval;
}
#endif

/* Normalize codeset name.  There is no standard for the codeset
   names.  Normalization allows the user to use any of the common
   names.  The return value is dynamically allocated and has to be
   freed by the caller.  */
const char *
_nl_normalize_codeset (const char *codeset, size_t name_len)
{
  size_t len = 0;
  int only_digit = 1;
  char *retval;
  char *wp;
  size_t cnt;
#if !IS_IN (libc)
  locale_t locale = newlocale (0, "C", NULL);
#else
# define locale _nl_C_locobj_ptr
#endif

  for (cnt = 0; cnt < name_len; ++cnt)
    if (__isalnum_l ((unsigned char) codeset[cnt], locale))
      {
	++len;

	if (! __isdigit_l ((unsigned char) codeset[cnt], locale))
	  only_digit = 0;
      }

  retval = (char *) malloc ((only_digit ? 3 : 0) + len + 1);

  if (retval != NULL)
    {
      if (only_digit)
	wp = stpcpy (retval, "iso");
      else
	wp = retval;

      for (cnt = 0; cnt < name_len; ++cnt)
	if (__isalpha_l ((unsigned char) codeset[cnt], locale))
	  *wp++ = __tolower_l ((unsigned char) codeset[cnt], locale);
	else if (__isdigit_l ((unsigned char) codeset[cnt], locale))
	  *wp++ = codeset[cnt];

      *wp = '\0';
    }

  return (const char *) retval;
}


/* @@ begin of epilog @@ */

/* We don't want libintl.a to depend on any other library.  So we
   avoid the non-standard function stpcpy.  In GNU C Library this
   function is available, though.  Also allow the symbol HAVE_STPCPY
   to be defined.  */
#if !_LIBC && !HAVE_STPCPY
static char *
stpcpy (char *dest, const char *src)
{
  while ((*dest++ = *src++) != '\0')
    /* Do nothing. */ ;
  return dest - 1;
}
#endif
