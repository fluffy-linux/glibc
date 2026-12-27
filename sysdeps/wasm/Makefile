# WebAssembly: what a program is linked from.
# Copyright (C) 2026 Free Software Foundation, Inc.
# This file is part of the GNU C Library.
#
# The GNU C Library is free software; you can redistribute it and/or
# modify it under the terms of the GNU Lesser General Public
# License as published by the Free Software Foundation; either
# version 2.1 of the License, or (at your option) any later version.
#
# The GNU C Library is distributed in the hope that it will be useful,
# but WITHOUT ANY WARRANTY; without even the implied warranty of
# MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the GNU
# Lesser General Public License for more details.
#
# You should have received a copy of the GNU Lesser General Public
# License along with the GNU C Library; if not, see
# <https://www.gnu.org/licenses/>.

long-double-fcts = yes

# There is one rounding mode, and there are no floating-point exceptions: the
# compiler warns about the options that ask it to respect others.
sysdep-CFLAGS += -fno-rounding-math -fno-trapping-math

# These two become libraries for LD_PRELOAD, and call dlsym with RTLD_NEXT: they
# have to say who asks, or they find themselves (bits/dlfcn.h).
ifeq ($(subdir),malloc)
CFLAGS-malloc-debug.c += -D__DLFCN_CALLER_IS_PASSED
CFLAGS-memusage.c += -D__DLFCN_CALLER_IS_PASSED
endif
