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

#ifndef _I18N_DIRS_H
#define _I18N_DIRS_H 1

/* The directories of the search list LIST (GLOB.md 3.2), one of
   <paths.h>'s _PATH_CHARMAP_DIRS, _PATH_LOCALE_SOURCE_DIRS and
   _PATH_REPERTOIREMAP_DIRS: a vector ending in NULL, empty if none is
   there.  */
extern char *const *i18n_dirs (const char *list);

#endif /* i18n-dirs.h */
