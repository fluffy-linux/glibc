#ifndef _WORDEXP_H

#include <posix/wordexp.h>

#ifndef _ISOMAC
libc_hidden_proto (wordfree)
extern __typeof (wordexp) __libc_wordexp;
#endif

#endif
