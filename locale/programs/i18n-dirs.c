/* The directories of a search list of locale sources.
   Copyright (C) 2026 Free Software Foundation, Inc.
   This file is part of the GNU C Library.

   This program is free software; you can redistribute it and/or modify
   it under the terms of the GNU General Public License as published
   by the Free Software Foundation; version 2 of the License, or
   (at your option) any later version.

   This program is distributed in the hope that it will be useful,
   but WITHOUT ANY WARRANTY; without even the implied warranty of
   MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
   GNU General Public License for more details.

   You should have received a copy of the GNU General Public License
   along with this program; if not, see <https://www.gnu.org/licenses/>.  */

#ifdef HAVE_CONFIG_H
# include <config.h>
#endif

#include <error.h>
#include <glob.h>
#include <libintl.h>
#include <stdlib.h>
#include <string.h>

#include "localedef.h"
#include "i18n-dirs.h"

/* Fluffy has no one directory of locale sources but every package's,
   /sw/<pkg>/share/i18n: glibc's are a package of their own (glibc-i18n),
   which a system installs only to compile a locale that isn't shipped
   compiled.  So localedef (and locale -m, and iconv -f with a charmap)
   look for them, after I18NPATH's directories, in the directories of a
   search list, expanded as every search list is: in byte order,
   directories only.  The packages under /sw do not change under a
   running program, so each list is expanded once, the first time it is
   looked in, and kept.  */
struct expanded
{
  struct expanded *next;
  const char *list;
  glob_t gl;
};

static struct expanded *expanded;

char *const *
i18n_dirs (const char *list)
{
  /* For a list with no directory: GLOB_NOMATCH may leave gl_pathv
     NULL.  */
  static char *const none[] = { NULL };

  struct expanded *e;
  for (e = expanded; e != NULL; e = e->next)
    if (strcmp (e->list, list) == 0)
      break;
  if (e == NULL)
    {
      e = xmalloc (sizeof (*e));
      e->list = list;
      int r = glob (list, GLOB_PATHS | GLOB_ONLYDIR, NULL, &e->gl);
      if (r == GLOB_NOSPACE)
	/* As xmalloc fails.  */
	error (EXIT_FAILURE, 0, gettext ("memory exhausted"));
      if (r != 0)
	e->gl.gl_pathc = 0;
      e->next = expanded;
      expanded = e;
    }
  return e->gl.gl_pathc == 0 ? none : e->gl.gl_pathv;
}
