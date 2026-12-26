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

#include <errno.h>
#include <fcntl.h>
#include <string.h>
#include <sys/param.h>
#include <sys/stat.h>
#include <unistd.h>
#include <libc-lock.h>
#include <not-cancel.h>
#include <shared-map.h>

struct shared_map *__shared_maps;
__libc_lock_define_initialized (static, lock)

/* Contents that differ in one word always have different sums, others all but
   always.  */
static uint64_t
checksum (const char *page)
{
  const uint64_t *w = (const uint64_t *) page, by = 0x9e3779b97f4a7c15;
  uint64_t a = 1, b = 2, c = 3, d = 4;
  for (size_t i = 0; i < SHARED_PAGE / 8; i += 4)
    {
      a = (a ^ w[i]) * by;
      b = (b ^ w[i + 1]) * by;
      c = (c ^ w[i + 2]) * by;
      d = (d ^ w[i + 3]) * by;
    }
  a = (((a ^ a >> 32) * by ^ b ^ b >> 32) * by ^ c ^ c >> 32) * by ^ d ^ d >> 32;
  return a ?: 1;
}

int
__shared_map_new (void *record, char *p, size_t len, int fd, off64_t offset)
{
  struct shared_map *m = record;
  struct __stat64_t64 st;

  if ((__fcntl64_nocancel (fd, F_GETFL) & O_ACCMODE) != O_RDWR)
    return EACCES;
  if (__fstat64_time64 (fd, &st) < 0)
    return errno;
  /* Far from the numbers that the program's own files get, if that can be.  */
  m->fd = __fcntl64_nocancel (fd, F_DUPFD_CLOEXEC, 512);
  if (m->fd < 0)
    m->fd = __fcntl64_nocancel (fd, F_DUPFD_CLOEXEC, 3);
  if (m->fd < 0)
    return errno;
  m->addr = p;
  m->pages = (len + SHARED_PAGE - 1) / SHARED_PAGE;
  m->offset = offset;
  m->dev = st.st_dev;
  m->ino = st.st_ino;
  for (size_t i = 0; i < m->pages; i++)
    m->sum[i] = checksum (p + i * SHARED_PAGE);
  __libc_lock_lock (lock);
  m->next = __shared_maps;
  __shared_maps = m;
  __libc_lock_unlock (lock);
  return 0;
}

struct shared_map *
__shared_map_find (const void *addr)
{
  struct shared_map *m = __shared_maps;
  while (m != NULL
	 && (size_t) ((const char *) addr - m->addr) >= m->pages * SHARED_PAGE)
    m = m->next;
  return m;
}

/* The changed pages of M from number I up to END, each run of them at once.
   The file doesn't grow by that.  An error number, or 0.  */
static int
write_changed (struct shared_map *m, size_t i, size_t end)
{
  off64_t size = -1;
  int err = 0;
  while (i < end)
    {
      size_t first = i;
      for (uint64_t s; i < end && m->sum[i] != 0
	   && (s = checksum (m->addr + i * SHARED_PAGE)) != m->sum[i]; i++)
	m->sum[i] = s;
      if (i == first)
	{
	  i++;
	  continue;
	}
      if (size < 0)
	{
	  struct __stat64_t64 st;
	  if (__fstat64_time64 (m->fd, &st) < 0)
	    return errno;
	  size = st.st_size;
	}
      off64_t at = m->offset + first * SHARED_PAGE;
      off64_t to = MIN (m->offset + i * SHARED_PAGE, size);
      while (at < to)
	{
	  ssize_t n = __libc_pwrite64 (m->fd, m->addr + (at - m->offset),
				       to - at, at);
	  if (n <= 0)
	    {
	      err = n < 0 ? errno : EIO;
	      break;
	    }
	  at += n;
	}
    }
  return err;
}

struct shared_map *
__shared_maps_write (const void *addr, size_t len, _Bool gone, int *err)
{
  struct shared_map *left = NULL;
  uintptr_t from = (uintptr_t) addr, to = from + len;
  int old = errno;

  __libc_lock_lock (lock);
  for (struct shared_map **p = &__shared_maps, *m; (m = *p) != NULL; )
    {
      uintptr_t begin = (uintptr_t) m->addr, end = begin + m->pages * SHARED_PAGE;
      size_t i = 0;
      if (from < end && to > begin)
	{
	  size_t j = (MIN (to, end) - begin + SHARED_PAGE - 1) / SHARED_PAGE;
	  i = (MAX (from, begin) - begin) / SHARED_PAGE;
	  int e = write_changed (m, i, j);
	  if (e != 0 && err != NULL)
	    *err = e;
	  if (gone)
	    memset (&m->sum[i], 0, (j - i) * sizeof (uint64_t));
	  for (i = 0; i < m->pages && m->sum[i] == 0; i++)
	    ;
	}
      if (i < m->pages)
	{
	  p = &m->next;
	  continue;
	}
      *p = m->next;
      __close_nocancel_nostatus (m->fd);
      m->next = left;
      left = m;
    }
  __libc_lock_unlock (lock);
  __set_errno (old);
  return left;
}

void
__shared_maps_write_file (int fd)
{
  struct __stat64_t64 st;
  int old = errno;

  if (__shared_maps == NULL)
    return;
  if (__fstat64_time64 (fd, &st) == 0)
    {
      __libc_lock_lock (lock);
      for (struct shared_map *m = __shared_maps; m != NULL; m = m->next)
	if (m->ino == st.st_ino && m->dev == st.st_dev)
	  write_changed (m, 0, m->pages);
      __libc_lock_unlock (lock);
    }
  __set_errno (old);
}
