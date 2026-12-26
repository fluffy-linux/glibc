/* Where things are in a shared object, and at run time.  WebAssembly version.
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

#include_next <dl-lookupcfg.h>

/* A shared object is a module of WebAssembly, which has the code, and an ELF
   file, which has all the rest.  The ELF file is the contents of the module's
   first section, whose name is "linux.elf".  */
#define ELF_FILE_START 24

/* Its segments aren't mapped but read.  */
#define ELF_LOAD_PAGESIZE 1

/* An address in the file that is at least this is a function: its place in
   the object's part of the table.  */
#define ELF_FUNCTIONS (1UL << 32)

#define ELF_RELR_VALUE(map, base, value) \
  ((value) >= ELF_FUNCTIONS						      \
   ? (value) - ELF_FUNCTIONS + (map)->l_mach.table_base			      \
   : (value) + (base))

#define SYMBOL_ADDRESS(map, ref, map_set) \
  ((ref) == NULL ? 0							      \
   : (ref)->st_shndx == SHN_ABS || !((map_set) || (map)) ? (ref)->st_value    \
   : ELF_RELR_VALUE (map, (map)->l_addr, (ref)->st_value))

/* A function's address is its place in the table: a small number, where the
   memory has the first stack.  */
#define DL_ADDR_ELSEWHERE_IN_MAP(map, addr) \
  ((addr) - (map)->l_mach.table_base < (map)->l_mach.functions)
#define DL_ADDR_SYM_MATCH(L, SYM, MATCHSYM, ADDR) \
  (((SYM)->st_value >= ELF_FUNCTIONS) == DL_ADDR_ELSEWHERE_IN_MAP (L, ADDR)  \
   && (ADDR) >= SYMBOL_ADDRESS (L, SYM, true)				      \
   && ((((SYM)->st_shndx == SHN_UNDEF || (SYM)->st_size == 0)		      \
	&& (ADDR) == SYMBOL_ADDRESS (L, SYM, true))			      \
       || (ADDR) < SYMBOL_ADDRESS (L, SYM, true) + (SYM)->st_size)	      \
   && ((MATCHSYM) == NULL || (MATCHSYM)->st_value < (SYM)->st_value))

/* dlopen and dlsym can't find out who calls them.  */
#define DL_CALLER_IS_PASSED 1
