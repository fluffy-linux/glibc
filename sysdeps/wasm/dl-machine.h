/* Machine-dependent ELF dynamic relocation inline functions.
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

/* See dl-lookupcfg.h.  The ELF half of a shared object says that it is for
   arm64, whose data and system calls WebAssembly programs have too, and the
   relocations have arm64's numbers.  */

#ifndef dl_machine_h
#define dl_machine_h

#define ELF_MACHINE_NAME "WebAssembly"

#include <sysdep.h>
#include <dl-tls.h>
#include <dl-static-tls.h>
#include <dl-machine-rel.h>

/* Return nonzero iff ELF header is compatible with the running host.  */
static inline int __attribute_used__
elf_machine_matches_host (const ElfW(Ehdr) *ehdr)
{
  return ehdr->e_machine == EM_AARCH64;
}

/* Both from the linker.  */
extern const ElfW(Ehdr) __ehdr_start attribute_hidden;
extern ElfW(Dyn) _DYNAMIC[] attribute_hidden;

/* Return the run-time load address of the shared object.  */
static inline ElfW(Addr)
elf_machine_load_address (void)
{
  return (ElfW(Addr)) &__ehdr_start;
}

/* Return the link-time address of _DYNAMIC.  */
static inline ElfW(Addr)
elf_machine_dynamic (void)
{
  return (ElfW(Addr)) _DYNAMIC - elf_machine_load_address ();
}

/* Where this object's functions begin in the table.  */
__asm__ (".globaltype __table_base, i64, immutable");
static inline ElfW(Addr)
elf_machine_table_base (void)
{
  ElfW(Addr) base;
  __asm__ ("global.get __table_base\n\tlocal.set %0" : "=r" (base));
  return base;
}
#define ELF_MACHINE_BEFORE_RTLD_RELOC(map, dynamic_info) \
  ((map)->l_mach.table_base = elf_machine_table_base ())

/* The kernel calls ld.so's entry, like a static program's, with the stack
   pointer, which points to the argument count.  The program's entry gets one
   argument more: what to call at exit.  */
#define RTLD_START \
  static ElfW(Addr) _dl_start (void *);					      \
  void attribute_hidden							      \
  _start (long int *stack)						      \
  {									      \
    ElfW(Addr) entry = _dl_start (stack);				      \
    _dl_init (GL(dl_ns)[LM_ID_BASE]._ns_loaded, stack[0],		      \
	      (char **) &stack[1], (char **) &stack[stack[0] + 2]);	      \
    ((void (*) (long int *, void (*) (void))) entry) (stack, _dl_fini);	      \
  }

/* Names for functions of an audit module.  Nobody calls them: calls don't go
   through a procedure linkage table.  */
#define ARCH_LA_PLTENTER wasm_gnu_pltenter
#define ARCH_LA_PLTEXIT wasm_gnu_pltexit

#define ELF_MACHINE_JMP_SLOT R_AARCH64_JUMP_SLOT
#define elf_machine_type_class(type) \
  ((type) == R_AARCH64_JUMP_SLOT ? ELF_RTYPE_CLASS_PLT : 0)
#define elf_machine_plt_value(map, reloc, value) (value)

static inline ElfW(Addr)
elf_machine_fixup_plt (struct link_map *map, lookup_t t,
		       const ElfW(Sym) *refsym, const ElfW(Sym) *sym,
		       const ElfW(Rela) *reloc,
		       ElfW(Addr) *reloc_addr, ElfW(Addr) value)
{
  return *reloc_addr = value;
}

#endif /* !dl_machine_h */

#ifdef RESOLVE_MAP

static inline void
__attribute__ ((always_inline))
elf_machine_rela (struct link_map *map, struct r_scope_elem *scope[],
		  const ElfW(Rela) *reloc, const ElfW(Sym) *sym,
		  const struct r_found_version *version,
		  void *const reloc_addr_arg, int skip_ifunc)
{
  ElfW(Addr) *const reloc_addr = reloc_addr_arg;
  const unsigned int r_type = ELFW(R_TYPE) (reloc->r_info);
  ElfW(Sym) weak;

  /* All names are bound at once.  But where it might be done lazily, a function
     that nobody gives is an error only for who calls it: then its slot stays 0,
     and a call traps.  */
  if (r_type == R_AARCH64_JUMP_SLOT && map->l_mach.lazy)
    {
      weak = *sym;
      weak.st_info = ELFW(ST_INFO) (STB_WEAK, ELFW(ST_TYPE) (sym->st_info));
      sym = &weak;
    }
  struct link_map *sym_map = RESOLVE_MAP (map, scope, &sym, version, r_type);
  /* (It remembers the symbol by its address, and WEAK's is always the same.)  */
  map->l_lookup_cache.sym = NULL;

  switch (r_type)
    {
    case R_AARCH64_ABS64:
    case R_AARCH64_GLOB_DAT:
    case R_AARCH64_JUMP_SLOT:
      *reloc_addr = (sym == NULL ? 0 : SYMBOL_ADDRESS (sym_map, sym, true)
					+ reloc->r_addend);
      break;
    case R_AARCH64_RELATIVE:
      /* The linker says in DT_RELACOUNT that there are none, so that they
	 come here, where the map is known.  They are few: only for words that
	 aren't aligned; the others are in DT_RELR.  */
      *reloc_addr = ELF_RELR_VALUE (map, map->l_addr, reloc->r_addend);
      break;
    case R_AARCH64_TLS_DTPMOD:
      if (sym_map != NULL)
	*reloc_addr = sym_map->l_tls_modid;
      break;
    case R_AARCH64_TLS_DTPREL:
      if (sym != NULL)
	*reloc_addr = sym->st_value + reloc->r_addend;
      break;
    case R_AARCH64_TLS_TPREL:
      if (sym != NULL)
	{
	  CHECK_STATIC_TLS (map, sym_map);
	  *reloc_addr = (sym->st_value + reloc->r_addend
			 + sym_map->l_tls_offset);
	}
      break;
    default:
      _dl_reloc_bad_type (map, r_type, 0);
    }
}

static inline void
__attribute__ ((always_inline))
elf_machine_rela_relative (ElfW(Addr) l_addr, const ElfW(Rela) *reloc,
			   void *const reloc_addr)
{
  /* See elf_machine_rela.  */
}

static inline void
__attribute__ ((always_inline))
elf_machine_lazy_rel (struct link_map *map, struct r_scope_elem *scope[],
		      ElfW(Addr) l_addr, const ElfW(Rela) *reloc,
		      int skip_ifunc)
{
  _dl_reloc_bad_type (map, ELFW(R_TYPE) (reloc->r_info), 1);
}

static inline int
__attribute__ ((always_inline))
elf_machine_runtime_setup (struct link_map *map, struct r_scope_elem *scope[],
			   int lazy, int profile)
{
  map->l_mach.lazy = lazy;
  return lazy;
}

#endif /* RESOLVE_MAP */
