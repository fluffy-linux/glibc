/* Count the failures of a test, also those in its child processes.
   Linux/WebAssembly version.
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

#include <support/check.h>
#include <support/support.h>
#include <support/test-driver.h>

#include <errno.h>
#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>
#include <sys/ipc.h>
#include <sys/sem.h>
#include <unistd.h>

/* The generic version counts in a shared mapping.  Here every process has a
   copy of its own of all memory, and what a child found wrong was lost with it:
   a test runs in a child, so TEST_COMPARE failed and the test passed.  The
   values of semaphores are the kernel's.  */
enum { failures, accept_oom, values };
union semun
{
  int val;
  struct semid_ds *buf;
  unsigned short *array;
};
static int set = -1;
static pid_t owner;

static __attribute__ ((constructor)) void
init (void)
{
  owner = getpid ();
  set = semget (IPC_PRIVATE, values, 0600);
  if (set < 0)
    {
      printf ("error: could not make semaphores: %m\n");
      exit (1);
    }
}

static __attribute__ ((destructor)) void
fini (void)
{
  if (getpid () == owner)
    semctl (set, 0, IPC_RMID);
}

/* (More than 32767 failures are not counted.)  */
static int
change (int value, int by)
{
  struct sembuf op = { value, by, IPC_NOWAIT };
  int saved = errno, result;
  while ((result = semop (set, &op, 1)) < 0 && errno == EINTR)
    ;
  errno = saved;
  return result;
}

void
support_record_failure (void)
{
  change (failures, 1);
}

int
support_report_failure (int status)
{
  int count = semctl (set, failures, GETVAL);
  if (count != 0)
    printf ("error: %u test failures\n", count);

  if ((status == 0 || status == EXIT_UNSUPPORTED) && count != 0)
    /* If we have a recorded failure, it overrides a non-failure
       report from the test function.  */
    status = 1;
  return status;
}

void
support_record_failure_reset (void)
{
  semctl (set, failures, SETVAL, (union semun) { .val = 0 });
}

int
support_record_failure_is_failed (void)
{
  return semctl (set, failures, GETVAL) != 0;
}

void
support_record_failure_barrier (void)
{
  if (support_record_failure_is_failed ())
    {
      puts ("error: exiting due to previous errors");
      exit (1);
    }
}

void
support_accept_oom (bool onoff)
{
  if (change (accept_oom, onoff ? 1 : -1) < 0)
    {
      printf ("error: OOM acceptance counter %s\n",
	      onoff ? "overflow" : "underflow");
      exit (1);
    }
}

int
support_is_oom_accepted (void)
{
  return semctl (set, accept_oom, GETVAL) != 0;
}
