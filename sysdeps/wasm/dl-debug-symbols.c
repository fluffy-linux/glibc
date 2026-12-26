/* Define symbols for debugger interface.  WebAssembly version.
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

#include <link.h>

/* The same in assembler gives _r_debug the size of its own type.  An alias in
   C has the size of what it stands for, which nothing here looks at.  */
struct r_debug_extended _r_debug_extended;
extern struct r_debug _r_debug __attribute__ ((alias ("_r_debug_extended")));
rtld_hidden_data_def (_r_debug)
