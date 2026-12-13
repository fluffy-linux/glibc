/* Handle list of needed message catalogs
   Copyright (C) 1995-2026 Free Software Foundation, Inc.
   Written by Ulrich Drepper <drepper@gnu.org>, 1995.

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

#ifdef HAVE_CONFIG_H
# include <config.h>
#endif

#include <argz.h>
#include <errno.h>
#include <glob.h>
#include <paths.h>
#include <stdbool.h>
#include <stdio.h>
#include <sys/types.h>
#include <stdlib.h>
#include <string.h>

#if defined HAVE_UNISTD_H || defined _LIBC
# include <unistd.h>
#endif

#include "gettextP.h"
#ifdef _LIBC
# include <libintl.h>
#else
# include "libgnuintl.h"
#endif

/* Handle multi-threaded applications.  */
#ifdef _LIBC
# include <libc-lock.h>
# define gl_rwlock_define_initialized __libc_rwlock_define_initialized
# define gl_rwlock_rdlock __libc_rwlock_rdlock
# define gl_rwlock_wrlock __libc_rwlock_wrlock
# define gl_rwlock_unlock __libc_rwlock_unlock
#else
# include "lock.h"
#endif

/* @@ end of prolog @@ */
/* List of already loaded domains.  */
static struct loaded_l10nfile *_nl_loaded_domains;

/* The default search list (GLOB.md 3.2).  A program binds its domain to
   its own package's directory (bindtextdomain (PACKAGE, LOCALEDIR):
   /sw/<pkg>/share/locale), but Fluffy keeps a package's message
   catalogs with its language's, in a package of their own
   (/sw/lang-<language>/share/locale).  So a catalog is looked for in the
   bound directory and then in every directory of _PATH_TEXTDOMAIN_DIRS,
   expanded as every search list is: in byte order, directories only.
   The packages under /sw do not change under a running process, so it is
   expanded once, the first time a catalog is looked for, and kept: an
   argz vector of DEFAULT_DIRLIST_LEN bytes, NULL and 0 if no package has
   any.  Read and written with DEFAULT_DIRLIST_LOCK held.  */
static char *default_dirlist;
static size_t default_dirlist_len;
static bool default_dirlist_expanded;
__libc_lock_define_initialized (static, default_dirlist_lock)

/* Append the directories of the default search list to the argz vector
   *DIRLIST of *DIRLIST_LEN bytes, expanding the list if that is not done
   yet.  Returns 0, or ENOMEM if memory ran out; the next call tries the
   expansion again.  */
static error_t
default_dirlist_append (char **dirlist, size_t *dirlist_len)
{
  error_t err = 0;

  __libc_lock_lock (default_dirlist_lock);
  if (!default_dirlist_expanded)
    {
      glob64_t gl;
      int r = __glob64_notilde (_PATH_TEXTDOMAIN_DIRS,
				GLOB_PATHS | GLOB_ONLYDIR, NULL, &gl);
      if (r == GLOB_NOSPACE)
	err = ENOMEM;
      else if (r == 0)
	{
	  /* (r is GLOB_NOMATCH if no package has catalogs: an empty
	     list.)  */
	  for (size_t i = 0; err == 0 && i < gl.gl_pathc; ++i)
	    err = __argz_add (&default_dirlist, &default_dirlist_len,
			      gl.gl_pathv[i]);
	  __globfree64 (&gl);
	  if (err != 0)
	    {
	      free (default_dirlist);
	      default_dirlist = NULL;
	      default_dirlist_len = 0;
	    }
	}
      default_dirlist_expanded = err == 0;
    }
  if (err == 0)
    err = __argz_append (dirlist, dirlist_len, default_dirlist,
			 default_dirlist_len);
  __libc_lock_unlock (default_dirlist_lock);
  return err;
}

/* Return a data structure describing the message catalog described by
   the DOMAINNAME and CATEGORY parameters with respect to the currently
   established bindings.  */
struct loaded_l10nfile *
_nl_find_domain (const char *dirname, char *locale,
		 const char *domainname, struct binding *domainbinding)
{
  struct loaded_l10nfile *retval;
  const char *language;
  const char *modifier;
  const char *territory;
  const char *codeset;
  const char *normalized_codeset;
  const char *alias_value;
  int mask;

  /* LOCALE can consist of up to four recognized parts for the XPG syntax:

		language[_territory][.codeset][@modifier]

     Beside the first part all of them are allowed to be missing.  If
     the full specified locale is not found, the less specific one are
     looked for.  The various parts will be stripped off according to
     the following order:
		(1) codeset
		(2) normalized codeset
		(3) territory
		(4) modifier
   */

  /* The directories to look in: DIRNAME, the bound one, then every
     package's (the default search list).  _nl_make_l10nflist looks for
     each form of the locale's name in turn, the most specific first
     (de_DE.UTF-8, ..., de_DE, ..., de), in each directory in order: of a
     catalog two directories have under one name, the first one's is
     taken, and a message it lacks is looked for in the next one's.  */
  char *dirlist = NULL;
  size_t dirlist_len = 0;
  if (__argz_add (&dirlist, &dirlist_len, dirname) != 0
      || default_dirlist_append (&dirlist, &dirlist_len) != 0)
    {
      free (dirlist);
      return NULL;
    }

  /* We need to protect modifying the _NL_LOADED_DOMAINS data.  */
  gl_rwlock_define_initialized (static, lock);
  gl_rwlock_rdlock (lock);

  /* If we have already tested for this locale entry there has to
     be one data set in the list of loaded domains.  */
  retval = _nl_make_l10nflist (&_nl_loaded_domains, dirlist, dirlist_len,
			       0, locale, NULL, NULL, NULL, NULL, domainname,
			       0);

  gl_rwlock_unlock (lock);

  if (retval != NULL)
    {
      free (dirlist);
      /* We know something about this locale.  */
      int cnt;

      if (retval->decided <= 0)
	_nl_load_domain (retval, domainbinding);

      if (retval->data != NULL)
	return retval;

      for (cnt = 0; retval->successor[cnt] != NULL; ++cnt)
	{
	  if (retval->successor[cnt]->decided <= 0)
	    _nl_load_domain (retval->successor[cnt], domainbinding);

	  if (retval->successor[cnt]->data != NULL)
	    break;
	}

      return retval;
      /* NOTREACHED */
    }

  /* See whether the locale value is an alias.  If yes its value
     *overwrites* the alias name.  No test for the original value is
     done.  */
  alias_value = _nl_expand_alias (locale);
  if (alias_value != NULL)
    {
      size_t len = strlen (alias_value) + 1;
      locale = (char *) malloc (len);
      if (locale == NULL)
	{
	  free (dirlist);
	  return NULL;
	}

      memcpy (locale, alias_value, len);
    }

  /* Now we determine the single parts of the locale name.  First
     look for the language.  Termination symbols are `_', '.', and `@'.  */
  mask = _nl_explode_name (locale, &language, &modifier, &territory, &codeset,
			   &normalized_codeset);
  if (mask != -1) /* Not out of memory?  */
    {
      /* We need to protect modifying the _NL_LOADED_DOMAINS data.  */
      gl_rwlock_wrlock (lock);

      /* Create all possible locale entries which might be interested in
         generalization.  */
      retval = _nl_make_l10nflist (&_nl_loaded_domains, dirlist,
				   dirlist_len, mask, language, territory,
				   codeset, normalized_codeset, modifier,
				   domainname, 1);

      gl_rwlock_unlock (lock);

      if (retval != NULL) /* Not out of memory?  */
	{
	  if (retval->decided <= 0)
	    _nl_load_domain (retval, domainbinding);
	  if (retval->data == NULL)
	    {
	      int cnt;
	      for (cnt = 0; retval->successor[cnt] != NULL; ++cnt)
		{
		  if (retval->successor[cnt]->decided <= 0)
		    _nl_load_domain (retval->successor[cnt], domainbinding);
		  if (retval->successor[cnt]->data != NULL)
		    break;
		}
	    }
	}

      /* The space for normalized_codeset is dynamically allocated.
         Free it.  */
      if (mask & XPG_NORM_CODESET)
	free ((void *) normalized_codeset);
    }

  /* The room for an alias was dynamically allocated.  Free it now.  */
  if (alias_value != NULL)
    free (locale);

  free (dirlist);
  return retval;
}

#ifdef _LIBC
/* This is called from iconv/gconv_db.c's free_mem, as locales must
   be freed before freeing gconv steps arrays.  */
void
_nl_finddomain_subfreeres (void)
{
  struct loaded_l10nfile *runp = _nl_loaded_domains;

  while (runp != NULL)
    {
      struct loaded_l10nfile *here = runp;
      if (runp->data != NULL)
	_nl_unload_domain ((struct loaded_domain *) runp->data);
      runp = runp->next;
      free ((char *) here->filename);
      free (here);
    }

  free (default_dirlist);
  default_dirlist = NULL;
  default_dirlist_len = 0;
  default_dirlist_expanded = false;
}
#endif
