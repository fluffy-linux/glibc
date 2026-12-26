/* Run-time dynamic linker data structures for loaded shared objects.
   WebAssembly version.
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

#ifndef _WASM_LDSODEFS_H
#define _WASM_LDSODEFS_H 1

#include <elf.h>

/* See dl-machine.h.  */
struct La_wasm_regs;
struct La_wasm_retval;

#define ARCH_PLTENTER_MEMBERS						      \
    Elf64_Addr (*wasm_gnu_pltenter) (Elf64_Sym *, unsigned int, uintptr_t *,  \
				     uintptr_t *, struct La_wasm_regs *,      \
				     unsigned int *, const char *,	      \
				     long int *)
#define ARCH_PLTEXIT_MEMBERS						      \
    unsigned int (*wasm_gnu_pltexit) (Elf64_Sym *, unsigned int, uintptr_t *, \
				      uintptr_t *,			      \
				      const struct La_wasm_regs *,	      \
				      struct La_wasm_retval *, const char *)

#include_next <ldsodefs.h>

/* Who calls dlopen or dlsym through a pointer can't say who it is, see
   <bits/dlfcn.h>.  It counts as the main program.  */
#undef RETURN_ADDRESS
#define RETURN_ADDRESS(nr) \
  ((void *) GL (dl_ns)[LM_ID_BASE]._ns_loaded->l_map_start)

#endif /* ldsodefs.h */
