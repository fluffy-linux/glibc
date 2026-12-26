/* Files mapped with MAP_SHARED to be written.  WebAssembly version.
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

#ifndef _SHARED_MAP_H
#define _SHARED_MAP_H 1

#include <stddef.h>
#include <stdint.h>
#include <sys/types.h>

/* No memory belongs to two programs, nor to a program and a file.  So such a
   mapping is a copy of the file's part, and what the program changes in it is
   written to the file by msync, munmap, fsync, fdatasync and ftruncate and at
   the program's end.  Other programs see it from then on, if they read the
   file or map it anew.  Only pages that have changed are written, since others
   may have changed the rest of the file meanwhile.  */
struct shared_map
{
  struct shared_map *next;
  char *addr;
  size_t pages;			/* Of SHARED_PAGE bytes.  */
  off64_t offset;		/* Where the mapping begins in the file.  */
  int fd;			/* Our own, since the program may close its.  */
  dev_t dev;
  ino64_t ino;
  /* What each page's contents were when they were last the file's, as a
     checksum; 0 if the page isn't mapped any more.  */
  uint64_t sum[];
};

#define SHARED_PAGE 4096

/* The record lies behind the mapping, in pages of its own.  */
#define SHARED_RECORD_SIZE(len) \
  (sizeof (struct shared_map) \
   + ((len) + SHARED_PAGE - 1) / SHARED_PAGE * sizeof (uint64_t))

extern struct shared_map *__shared_maps attribute_hidden;

/* The LEN bytes at P are the part of the file FD at OFFSET, with room for the
   record at RECORD.  An error number, or 0.  */
extern int __shared_map_new (void *record, char *p, size_t len, int fd,
			     off64_t offset) attribute_hidden;

/* The mapping that ADDR lies in, or NULL.  */
extern struct shared_map *__shared_map_find (const void *addr)
     attribute_hidden;

/* Write what has changed in [ADDR, ADDR + LEN) to the files, and with GONE
   forget these pages: the records that have no page left are taken from the
   list and returned as a list, for their memory to be freed.  An error number
   in *ERR, if one can't be written.  */
extern struct shared_map *__shared_maps_write (const void *addr, size_t len,
					       _Bool gone, int *err)
     attribute_hidden;

/* The same for all mappings of the file FD.  */
extern void __shared_maps_write_file (int fd) attribute_hidden;

#endif /* shared-map.h */
