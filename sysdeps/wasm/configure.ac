GLIBC_PROVIDES dnl See aclocal.m4 in the top level source directory.
# Local configure fragment for sysdeps/wasm.

# Every file can be moved: a program too, and a static one.
AC_DEFINE(SUPPORT_STATIC_PIE)

# The check for it assembles data into the text section, which can't be done.
# Only tests of position independent programs want to know.
libc_cv_pde_load_address=0
