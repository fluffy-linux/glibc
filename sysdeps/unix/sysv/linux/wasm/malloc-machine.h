/* Parameters of malloc.  Linux/WebAssembly version.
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

#include_next <malloc-machine.h>

/* Pointers have 64 bits, but the memory ends at 4 GiB, and address space that
   is only reserved is taken from it too.  So the maximum for 32-bit platforms
   is right here (see malloc.c).  It also limits the heap of an arena, of
   which almost every thread has one: to 1 MiB instead of 64 MiB.  */
#define DEFAULT_MMAP_THRESHOLD_MAX (512 * 1024)
