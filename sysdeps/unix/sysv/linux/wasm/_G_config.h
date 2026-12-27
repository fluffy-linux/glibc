/* Configuration parameters for stdio - Linux/WebAssembly version.  */

#ifndef __G_CONFIG_H
#define __G_CONFIG_H 1

/* A mapping of a file is a copy of what it was (mmap64.c).  So stdio reads it
   instead, also with fopen's "m": who has mapped it sees nothing that is
   written later.  */
#define _G_HAVE_MMAP 0

#define _G_HAVE_MREMAP 0

#endif	/* bits/_G_config.h */
