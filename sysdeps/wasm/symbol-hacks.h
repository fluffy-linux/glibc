/* Fix up ideal symbols.  WebAssembly version.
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

/* The linker doesn't know the sections that make it warn about the use of a
   symbol, and the assembler has another syntax for .section.  */
#undef link_warning
#define link_warning(symbol, msg)
#undef stub_warning
#define stub_warning(name)

/* The assembler can't make an alias of a symbol from another file.  */
#define NO_MEMPCPY_STPCPY_REDIRECT

/* Names in the middle of other objects (_IO_file_jumps in __io_vtables) are
   for programs that were linked before glibc hid those objects.  No such
   program exists here.  */
#undef declare_object_symbol_alias_1
#define declare_object_symbol_alias_1(symbol, original, size)

/* A function can't see its return address: it isn't in the program's
   memory.  */
#undef RETURN_ADDRESS
#define RETURN_ADDRESS(nr) ((void *) 0)

/* A symbol gets its version from the version script: there is only one of each,
   since this machine is new.  In C the alias has a name of its own:
   hidden_proto may have made NAME stand for a hidden symbol.  */
#undef _default_symbol_version
#define _default_symbol_version(real, name, version) \
  extern __typeof (real) __EV_##name __asm__ (#name)			      \
    __attribute__ ((weak, alias (#real)));

/* The generic version isn't included.  It makes the compiler's calls of memcpy
   and others go to libc.so's own by aliases in assembler, which can't be made
   here either.  */
