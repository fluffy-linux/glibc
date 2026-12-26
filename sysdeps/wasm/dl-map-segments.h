/* Load a shared object's segments.  WebAssembly version.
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

#include <sysdep.h>

/* The kernel makes one more instance of a module in this process, on its
   memory and table: of the file FD, with these two bases.  A negative table
   base means the table's end.  The result is the table base.  */
#define __NR_instance 1000

/* There is no mapping of files.  The data are read into memory from the heap;
   the last segment is the functions, which are the kernel's business.  */
static __always_inline const char *
_dl_map_segments (struct link_map *l, int fd,
		  const ElfW(Ehdr) *header, int type,
		  struct dl_pt_load_iterator *it,
		  const size_t maplength, bool has_holes,
		  struct link_map *loader)
{
  size_t size = 0;
  for (ElfW(Half) i = 0; i < header->e_phnum; i++)
    {
      const ElfW(Phdr) *ph = _dl_pt_load_iterator_phdr_at (it, i);
      if (ph->p_type == PT_LOAD && ph->p_vaddr < ELF_FUNCTIONS)
	size = ph->p_vaddr + ph->p_memsz;
      else if (ph->p_type == PT_LOAD)
	l->l_mach.functions = ph->p_memsz;
    }

  void *start = __mmap (NULL, size, PROT_READ | PROT_WRITE,
			MAP_PRIVATE | MAP_ANONYMOUS, -1, 0);
  if (start == MAP_FAILED)
    return DL_MAP_SEGMENTS_ERROR_MAP_SEGMENT;
  l->l_addr = l->l_map_start = (ElfW(Addr)) start;
  l->l_map_end = l->l_map_start + size;
  l->l_contiguous = 1;

  for (ElfW(Half) i = 0; i < header->e_phnum; i++)
    {
      const ElfW(Phdr) *ph = _dl_pt_load_iterator_phdr_at (it, i);
      if (ph->p_type == PT_LOAD && ph->p_vaddr < ELF_FUNCTIONS
	  && (__pread64_nocancel (fd, start + ph->p_vaddr, ph->p_filesz,
				  ELF_FILE_START + ph->p_offset)
	      != ph->p_filesz))
	return DL_MAP_SEGMENTS_ERROR_MAP_SEGMENT;
    }

  long int table_base = INTERNAL_SYSCALL_CALL (instance, fd, start, -1);
  if (INTERNAL_SYSCALL_ERROR_P (table_base))
    return DL_MAP_SEGMENTS_ERROR_MAP_SEGMENT;
  l->l_mach.table_base = table_base;
  return NULL;
}
