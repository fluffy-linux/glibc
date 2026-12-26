/* _dl_executable_postprocess.  WebAssembly version.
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

/* There are no huge pages, nor pages at all.  */
static inline void
_dl_get_thp_config (void)
{
}

/* The program's functions begin in the table where its entry is, less the
   entry's place among them, which its ELF header has.  (A static program has
   found that out itself.)  And its last segment is the functions, which isn't
   memory.  */
static inline void
_dl_executable_postprocess (struct link_map *main_map,
			    const ElfW(Phdr) *phdr, ElfW(Word) phnum)
{
#ifdef SHARED
  const ElfW(Ehdr) *header = (const ElfW(Ehdr) *) main_map->l_addr;
  main_map->l_mach.table_base
    = main_map->l_entry - (header->e_entry - ELF_FUNCTIONS);
#endif

  main_map->l_map_end = 0;
  for (const ElfW(Phdr) *ph = phdr; ph < &phdr[phnum]; ++ph)
    if (ph->p_type == PT_LOAD && ph->p_vaddr < ELF_FUNCTIONS)
      main_map->l_map_end = main_map->l_addr + ph->p_vaddr + ph->p_memsz;
    else if (ph->p_type == PT_LOAD)
      main_map->l_mach.functions = ph->p_memsz;
}
