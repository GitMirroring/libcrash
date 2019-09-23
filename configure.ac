#                                               -*- Autoconf -*-
# Process this file with autoconf to produce a configure script.

dnl Libcrash is a library to aid in debugging programs when they crash.
dnl Copyright (C) 2019  Asher Gordon <AsDaGo@posteo.net>
dnl
dnl This file is part of libcrash.
dnl
dnl Libcrash is free software: you can redistribute it and/or modify
dnl it under the terms of the GNU General Public License as published
dnl by the Free Software Foundation, either version 3 of the License,
dnl or (at your option) any later version.
dnl
dnl Libcrash is distributed in the hope that it will be useful, but
dnl WITHOUT ANY WARRANTY; without even the implied warranty of
dnl MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the GNU
dnl General Public License for more details.
dnl
dnl You should have received a copy of the GNU General Public License
dnl along with libcrash.  If not, see <https://www.gnu.org/licenses/>.

dnl AC_PREREQ([2.69])
AC_INIT([libcrash], [0.1a1], [libcrash-bug@nongnu.org])
AC_CONFIG_AUX_DIR([build-aux])
AC_CONFIG_MACRO_DIRS([m4])
AC_CONFIG_SRCDIR([src/crash.c])
AC_CONFIG_HEADERS([config.h])
AC_CONFIG_FILES([Makefile src/Makefile lib/Makefile valgrind/Makefile])
AM_INIT_AUTOMAKE([-Wall -Werror])

# Don't override user variables (CFLAGS, CPPFLAGS, etc.); instead, use
# the AM_* variants.
AC_SUBST([AM_CFLAGS])
AC_SUBST([AM_LDFLAGS])
AC_SUBST([AM_CPPFLAGS])

# The library version information. Note that this is NOT the same as
# the package version. See (libtool) Versioning for more info.
VERSION_INFO=0:0:0
AC_SUBST([VERSION_INFO])

# Set default CFLAGS
: ${CFLAGS=""}

# Checks for programs.
AC_PROG_CC
AC_PROG_CC_STDC

# This must be invoked right after we ensure that the C compiler is
# working.
gl_EARLY

# Make sure we have at least C99
AS_IF([test "x$ac_cv_prog_cc_c99" = xno],
 [AC_MSG_ERROR([your compiler ($CC) does not support C99])])

# Enable system extensions.
AC_USE_SYSTEM_EXTENSIONS

# These have to go after AC_USE_SYSTEM_EXTENSIONS

# Check for `ar'
AM_PROG_AR
# Initialize Libtool
LT_INIT

# Debugging support (to actually debug libcrash, not the program using it)
AC_ARG_ENABLE([debug],
	      [AS_HELP_STRING([--enable-debug@<:@=ARG@:>@],
	      [compile with debugging support (for debugging libcrash
	       itself; you probably don't need this); if ARG, pass
	       -gARG to the compiler])],
	      [AS_IF([test "x$enableval" != xno],
	        [AC_DEFINE([DEBUG], [1], [Define if debugging is enabled])

		 AS_IF([test "x$enableval" = xyes],
		  [AX_APPEND_COMPILE_FLAGS([-g -O0], AM_CFLAGS)],
		 dnl else
		  [AX_CHECK_COMPILE_FLAG([-g$enableval],
		   AM_CFLAGS="$AM_CFLAGS -g$enableval"
		   AX_APPEND_COMPILE_FLAGS([-O0], AM_CFLAGS),
		   AX_APPEND_COMPILE_FLAGS([-g -O0], AM_CFLAGS),
		   [-O0])])])],
	      [enable_debug=no])

AS_IF([test "x$enable_debug" = xno],
 [AX_APPEND_COMPILE_FLAGS([-O3], AM_CFLAGS)])

# Debugging assertions
AC_ARG_ENABLE([assert],
	      [AS_HELP_STRING([--enable-assert],
	      [enable debugging assertions (default if --enable-debug)])],

	      [AS_IF([test "x$enableval" != xyes && test "x$enableval" != xno],
	       [AC_MSG_ERROR(
		[unsupported argument for --enable-assert: \`$enableval'])])],

	      [AS_IF([test "x$enable_debug" = xno],
	       [enable_assert=no],
	      dnl else
	       [enable_assert=yes])])

AS_IF([test "x$enable_assert" = xno],
  [AC_DEFINE([NDEBUG], [1], [Define if assertions are disabled])])

# Free memory at exit
AC_ARG_ENABLE([free],
	      [AS_HELP_STRING([--disable-free],
	      [don't add atexit() rule to free memory on exit; default
	       is to do this (if atexit() is available) to avoid
	       warnings in memory debuggers in otherwise clean
	       programs; see also --with-valgrind])],

	      [AS_IF([test "x$enableval" != xyes && test "x$enableval" != xno],
	       [AC_MSG_ERROR(
		[unsupported argument for --enable-assert: \`$enableval'])])],

	      [enable_free=maybe])

# Enable warnings
AC_ARG_ENABLE([Wall],
	      [AS_HELP_STRING([--disable-Wall],
	      [disable warnings enabled by -Wall])],

	      [AS_IF([test "x$enableval" = xyes],
	       [AX_CFLAGS_WARN_ALL([AM_CFLAGS])],
	      [test "x$enableval" != xno],
	       [AC_MSG_ERROR(
		[unsupported argument for --enable-Wall: \`$enableval'])])],

	      [AX_CFLAGS_WARN_ALL([AM_CFLAGS])])

# Make all warnings fatal
AC_ARG_ENABLE([Werror],
	      [AS_HELP_STRING([--enable-Werror],
	      [Make all warnings fatal])],
	      # Don't put -Werror in AM_CFLAGS yet, because it should
	      # not be set when we check for functions; just make sure
	      # our argument was either "yes" or "no"
	      [AS_IF([test "x$enableval" != xyes -a "x$enableval" != xno],
	       [AC_MSG_ERROR(
		[unsupported argument for --enable-Werror: \`$enableval'])])])

# Where to install Valgrind suppression files
valgrinddatadir='${libdir}/valgrind'
AC_ARG_WITH([valgrind],
	    [AS_HELP_STRING([--with-valgrind@<:@=DIR@:>@],
	    [install Valgrind suppressions to DIR @<:@LIBDIR/valgrind if
	     --disable-free@:>@])],

	    [AS_IF([test "x$withval" != xyes -a "x$withval" != xno],
	     [valgrinddatadir="$withval"
	      with_valgrind=yes])],

	    [with_valgrind=maybe])

AC_SUBST([valgrinddatadir])

# Initialize Gnulib
gl_INIT

# Checks for libraries.

# Check for backtrace() and friends
AX_EXECINFO

# Checks for header files.
AC_CHECK_HEADERS([limits.h stddef.h stdlib.h string.h sys/time.h unistd.h],
		 [], [AC_MSG_ERROR([required header not found])])

# Checks for typedefs, structures, and compiler characteristics.
AC_TYPE_SIZE_T
AC_CHECK_DECLS([sys_siglist], [], [],
	       [#include <signal.h>
		/* NetBSD declares sys_siglist in unistd.h.  */
		#ifdef HAVE_UNISTD_H
		# include <unistd.h>
		#endif
	       dnl Put this on a separate line since Emacs thinks that
	       dnl the '#' lines are comments and will be confused if
	       dnl it is on a line that starts with '#'.
	       ])

# Checks for library functions.
AC_FUNC_STRERROR_R
AC_CHECK_FUNCS([strdup strerror strtol],
	       [], [AC_MSG_ERROR([required library function not found])])

# We need atexit() to free() memory on exit.
AS_IF([test "x$enable_free" != xno],
 [AC_CHECK_FUNCS([atexit],
  [enable_free=yes],
  [AS_IF([test "x$enable_free" = xyes],
   [AC_MSG_ERROR([could not find atexit()])],
   [enable_free=no])])])

AS_IF([test "x$with_valgrind" = xmaybe],
 [# Choose a default based on --enable-free
  AS_IF([test "x$enable_free" = xyes],
   [with_valgrind=no],
   [with_valgrind=yes])])

AM_CONDITIONAL([WITH_VALGRIND], [test "x$with_valgrind" = xyes])

# After we've performed all the checks, it should be safe to add
# -Werror to AM_CFLAGS if that was requested
AS_IF([test "x$enable_Werror" = xyes],
      [AX_APPEND_COMPILE_FLAGS([-Werror], [AM_CFLAGS])])

AC_OUTPUT
