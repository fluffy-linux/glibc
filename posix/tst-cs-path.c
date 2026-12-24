/* The default search path, for a program run without PATH.
   Copyright (C) 2026 Free Software Foundation, Inc.  */

#include <spawn.h>
#include <stdlib.h>
#include <string.h>
#include <sys/wait.h>
#include <unistd.h>

#include <support/check.h>
#include <support/xunistd.h>

static int
do_test (void)
{
  static char *argv[] = { (char *) "sh", (char *) "-c", (char *) "exit 7",
			  NULL };
  static char *envp[] = { NULL };

  /* What confstr and getconf PATH say is every package's bin.  */
  char path[64];
  TEST_COMPARE (confstr (_CS_PATH, path, sizeof path), sizeof "/sw/*/bin");
  TEST_COMPARE_STRING (path, "/sw/*/bin");

  /* And without PATH, posix_spawnp and execvp look there.  */
  TEST_COMPARE (unsetenv ("PATH"), 0);

  pid_t pid;
  int status;
  TEST_COMPARE (posix_spawnp (&pid, "sh", NULL, NULL, argv, envp), 0);
  TEST_COMPARE (xwaitpid (pid, &status, 0), pid);
  TEST_VERIFY (WIFEXITED (status));
  TEST_COMPARE (WEXITSTATUS (status), 7);

  pid = xfork ();
  if (pid == 0)
    {
      execvp ("sh", argv);
      _exit (127);
    }
  TEST_COMPARE (xwaitpid (pid, &status, 0), pid);
  TEST_VERIFY (WIFEXITED (status));
  TEST_COMPARE (WEXITSTATUS (status), 7);
  return 0;
}

#include <support/test-driver.c>
