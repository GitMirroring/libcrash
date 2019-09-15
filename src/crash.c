/***********************************************************************\
 * Libcrash is a library to aid in debugging programs when they crash. *
 * Copyright (C) 2019  Asher Gordon <AsDaGo@posteo.net>                *
 *                                                                     *
 * This file is part of libcrash.                                      *
 *                                                                     *
 * Libcrash is free software: you can redistribute it and/or modify    *
 * it under the terms of the GNU General Public License as published   *
 * by the Free Software Foundation, either version 3 of the License,   *
 * or (at your option) any later version.                              *
 *                                                                     *
 * Libcrash is distributed in the hope that it will be useful,         *
 * but WITHOUT ANY WARRANTY; without even the implied warranty of      *
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the       *
 * GNU General Public License for more details.                        *
 *                                                                     *
 * You should have received a copy of the GNU General Public License   *
 * along with libcrash.  If not, see <https://www.gnu.org/licenses/>.  *
\***********************************************************************/

/* crash.c -- print debugging message when we receive a signal that
   indicates a bug */

#ifdef HAVE_CONFIG_H
# include <config.h>
#endif

#include <stdio.h>
#include <unistd.h>
#include <stdlib.h>
#include <string.h>
#include <ctype.h>
#include <signal.h>
#include <sys/time.h>
#include <sys/resource.h>
#include <errno.h>
#include <crash.h>

#ifdef HAVE_STRERROR_R
# ifndef HAVE_DECL_STRERROR_R
#  ifdef STRERROR_R_CHAR_P
char *strerror_r(int, char *, size_t);
#  else /* !STRERROR_R_CHAR_P */
int strerror_r(int, char *, size_t);
#  endif /* !STRERROR_R_CHAR_P */
# endif /* !HAVE_DECL_STRERROR_R */
#else /* !HAVE_STRERROR_R */
/* Fall back to the unsafe strerror(). */
# define strerror_r(errnum, buf, buflen)	\
  strncpy(buf, strerror(errnum), buflen)

/* We now have a working strerror_r(). */
# define HAVE_STRERROR_R 1

/* The above definition returns a pointer to `buf' which is the same
   behavior as the GNU version. */
# define STRERROR_R_CHAR_P 1
#endif /* !HAVE_STRERROR_R */

#ifdef HAVE_BACKTRACE
# ifndef backtrace_size_t
/* Default to int */
#  define backtrace_size_t int
# endif /* backtrace_size_t */

# ifdef HAVE_EXECINFO_H
#  include <execinfo.h>
# else /* !HAVE_EXECINFO_H */
backtrace_size_t backtrace(void **, backtrace_size_t);
char **backtrace_symbols(void *const *, backtrace_size_t);
void backtrace_symbols_fd(void *const *, backtrace_size_t, int);
# endif /* !HAVE_EXECINFO_H */

/* The maximum backtrace size to print */
# define BACKTRACE_SIZE 100
#endif /* HAVE_BACKTRACE */

#include "sig2str.h"

/* Read until newline or EOF */
#define flush_stdin()				\
  while (!(c == EOF || c == '\n'))		\
    c = dgetc(STDIN_FILENO)

/* Information to put in the crash report. */
static char *package_string = NULL, *package_bugreport = NULL;

/* Which signals to print a debug message on. Note that if SIGSYS is
   not defined, the list will end with a trailing comma (assuming at
   least one of the other signals is defined). This has been legal in
   standard C for quite some time. */
static const int crash_signals[] =
  {
#ifdef SIGABRT
   SIGABRT,
#endif
#ifdef SIGBUS
   SIGBUS,
#endif
#ifdef SIGFPE
   SIGFPE,
#endif
#ifdef SIGILL
   SIGILL,
#endif
#ifdef SIGSEGV
   SIGSEGV,
#endif
#ifdef SIGSTKFLT
   SIGSTKFLT,
#endif
#ifdef SIGSYS
  SIGSYS
#endif
  };

#define CRASH_SIGNALS_ENTRIES (sizeof(crash_signals) / sizeof(*crash_signals))

/* Static helper functions */
static int dump_core(void);
static int dputl(long, int);
static int dputs(const char *, int);
static int dgetc(int);

/* Call crash_init_signals() with the default signals. */
int crash_init(const char *progname, const char *package_string_local,
	       const char *package_bugreport_local) {
  return crash_init_signals(progname, package_string_local,
			    package_bugreport_local,
			    crash_signals, CRASH_SIGNALS_ENTRIES);
}

/* Initialize crash reporting (trap `signals'). `progname' is the name
   to use when reporting errors. `package_string' and
   `package_bugreport' will be initialized from `package_string_local'
   and `package_bugreport_local' respectively. Returns zero on
   success, nonzero on error. */
int crash_init_signals(const char *progname, const char *package_string_local,
		       const char *package_bugreport_local,
		       const int *signals, size_t signals_entries) {
  struct sigaction action;

  if (signals_entries && !signals) {
    /* `signals' cannot be NULL if `signals_entries' is nonzero. */
    errno = EINVAL;
    fprintf(stderr, "%s: cannot initialize crash reporting: %m\n", progname);
    return 1;
  }

  if (package_string_local) {
    /* Duplicate `package_string_local'. Note that this will never be
       free()'d since we will need it for the entire scope of the
       program. */
    package_string = strdup(package_string_local);
    if (!package_string) {
      fprintf(stderr, "%s: cannot allocate space to copy \"%s\": %m\n",
	      progname, package_string_local);
      return 1;
    }
  }

  if (package_bugreport_local) {
    /* Likewise. */
    package_bugreport = strdup(package_bugreport_local);
    if (!package_bugreport) {
      fprintf(stderr, "%s: cannot allocate space to copy \"%s\": %m\n",
	      progname, package_bugreport_local);
      return 1;
    }
  }

  action.sa_handler = crash_abort;
  sigemptyset(&(action.sa_mask));
  action.sa_flags = SA_NODEFER; /* Since we will block all crash
				   signals (except SIGABRT) anyway and
				   we DON'T want to block SIGABRT (so
				   that we have a way to dump
				   core). */

  /* Add all the crash signals (except SIGABRT) to the signal mask */
  for (size_t i = 0; i < signals_entries; i++) {
    if (signals[i] != SIGABRT && sigaddset(&(action.sa_mask), signals[i])) {
      int errno_save = errno;
      char signame[SIG2STR_MAX];

      if (sig2str(signals[i], signame)) {
	fprintf(stderr,
		"%s: cannot add unknown signal (%d) to the signal mask: %s\n",
		progname, signals[i], strerror(errno_save));
      }
      else {
	fprintf(stderr, "%s: cannot add SIG%s (%d) to the signal mask: %s\n",
		progname, signame, signals[i], strerror(errno_save));
      }

      return 1;
    }
  }

  /* Trap signals which indicate bugs */
  for (size_t i = 0; i < signals_entries; i++) {
    if (sigaction(signals[i], &action, NULL)) {
      int errno_save = errno;
      char signame[SIG2STR_MAX];

      if (sig2str(signals[i], signame)) {
	fprintf(stderr, "%s: cannot trap unknown signal (%d): %s\n",
		progname, signals[i], strerror(errno_save));
      }
      else {
	fprintf(stderr, "%s: cannot trap SIG%s (%d): %s\n",
		progname, signame, signals[i], strerror(errno_save));
      }

      return 1;
    }
  }

  return 0;
}

/* Print a crash report and exit(). */
void __attribute__((__noreturn__)) crash_abort(int signum) {
  char signame[SIG2STR_MAX];
  struct sigaction action;
  char errstr[1024];
#ifdef HAVE_BACKTRACE
  void *bt_buf[BACKTRACE_SIZE];
  char **bt_str;
  backtrace_size_t bt_size;
#endif

  /* Reset SIGABRT to default (core dump) so that we have a way to
     dump core. Do it here rather than in dump_core() so that if we
     recieve SIGABRT again, we dump core right away, no questions
     asked. */
  action.sa_handler = SIG_DFL;
  sigemptyset(&(action.sa_mask));
  action.sa_flags = 0;

  if (sigaction(SIGABRT, &action, NULL))
    _exit(-signum);

  dputs("Terminated by ", STDERR_FILENO);
  if (sig2str(signum, signame)) {
    dputs("unknown signal (", STDERR_FILENO);
    dputl(signum, STDERR_FILENO);
    dputs(")", STDERR_FILENO);
  }
  else {
    dputs("SIG", STDERR_FILENO);
    dputs(signame, STDERR_FILENO);
    dputs(" (", STDERR_FILENO);
    dputl(signum, STDERR_FILENO);
    dputs(") ", STDERR_FILENO);
    dputs(sys_siglist[signum], STDERR_FILENO);
  }
  dputs("\n\n", STDERR_FILENO);

  dputs("You've found a bug", STDERR_FILENO);
  if (package_string) {
    dputs(" in ", STDERR_FILENO);
    dputs(package_string, STDERR_FILENO);
  }
  dputs("!\n", STDERR_FILENO);

  if (package_bugreport) {
    dputs("Please report it to <", STDERR_FILENO);
    dputs(package_bugreport, STDERR_FILENO);
    dputs(">.\n", STDERR_FILENO);
  }

  dputs("\n", STDERR_FILENO);

#ifdef HAVE_BACKTRACE
  /* Get the backtrace */
  bt_size = backtrace(bt_buf, BACKTRACE_SIZE);
  bt_str = backtrace_symbols(bt_buf, bt_size);

  if (!bt_str) {
    /* The GNU version (which we should have if we're running on GNU
       because we define _GNU_SOURCE in <config.h>) returns `char *'
       while the XSI version returns `int'. It doesn't matter which we
       have if we don't use the return value. */
    strerror_r(errno, errstr, sizeof(errstr));

    dputs("Could not allocate backtrace symbols: ", STDERR_FILENO);
    dputs(errstr, STDERR_FILENO);
    dputs("\nThis backtrace may not look as nice.\n", STDERR_FILENO);
  }

  dputs("Backtrace", STDERR_FILENO);
  if (bt_size >= BACKTRACE_SIZE)
    dputs(" (may be truncated)", STDERR_FILENO);
  dputs(":\n", STDERR_FILENO);

  if (bt_str) {
    /* Print the backtrace */
    for (char **cur_str = bt_str; bt_size; bt_size--, cur_str++) {
      /* This needs to hold at most as much as the whole backtrace,
	 and since the whole backtrace can't exceed the size of a
	 `backtrace_size_t', use that. */
      backtrace_size_t skipped = 0;

      dputs("#", STDERR_FILENO);
      dputl(bt_size, STDERR_FILENO);
      dputs(":\t", STDERR_FILENO);
      dputs(*cur_str, STDERR_FILENO);
      dputs("\n", STDERR_FILENO);

      /* Skip duplicate entries, but only if there is more than one
	 duplicate (this is useful since we have recursion). */
      if (bt_size > 2 && !strcmp(cur_str[1], cur_str[2])) {
	while (bt_size > 1 && !strcmp(cur_str[0], cur_str[1])) {
	  skipped++;

	  bt_size--;
	  cur_str++;
	}
      }

      /* Print how many we skipped if any */
      if (skipped) {
	dputs("[repeats ", STDERR_FILENO);
	dputl(skipped, STDERR_FILENO);
	dputs(" more times]\n", STDERR_FILENO);
      }
    }

    free(bt_str);
  }
  else {
    /* Fall back to backtrace_symbols_fd() */
    backtrace_symbols_fd(bt_buf, bt_size, STDERR_FILENO);
  }
#endif /* HAVE_BACKTRACE */

  dputs("\n", STDERR_FILENO);

  if (dump_core()) {
    strerror_r(errno, errstr, sizeof(errstr));

    dputs("Unable to generate core dump: ", STDERR_FILENO);
    dputs(errstr, STDERR_FILENO);
    dputs("\n", STDERR_FILENO);
  }

  exit(-signum);
}

/***************************\
|* Static helper functions *|
\***************************/

/* Dump core. Does not return if core dump is successfully, returns
   nonzero on error (and errno will be set), and returns zero if
   coredump was user-aborted. */
static int dump_core(void) {
  struct rlimit corelim;
  int answer, c;
  char errstr[1024];

  /* Ask if we should generate a core dump */
  dputs("Dump core? ", STDERR_FILENO);

  c = answer = dgetc(STDIN_FILENO);
  flush_stdin();

  if (answer != 'y' && answer != 'Y')
    return 0;

  /* Get the core size limit */
  if (getrlimit(RLIMIT_CORE, &corelim)) {
    strerror_r(errno, errstr, sizeof(errstr));

    dputs("Unable to get core size limit: ", STDERR_FILENO);
    dputs(errstr, STDERR_FILENO);
    dputs("\nCore dump may fail.\n", STDERR_FILENO);
  }
  else {
    char set_corelim = 0; /* Whether to set the core size limit */

    if (!corelim.rlim_cur) {
      if (!corelim.rlim_max) {
	/* Both hard and soft limits are zero */

	dputs("Core dumps are hard disabled. Try to enable anyway? ",
	      STDERR_FILENO);

	c = answer = dgetc(STDIN_FILENO);
	flush_stdin();

	if (answer != 'y' && answer != 'Y')
	  return 0;

	corelim.rlim_cur = corelim.rlim_max = RLIM_INFINITY;
	set_corelim = 1;
      }
      else {
	/* Soft limit is zero but hard limit is not */

	dputs("Core dumps are disabled. Enable? ", STDERR_FILENO);

	c = answer = dgetc(STDIN_FILENO);
	flush_stdin();

	if (answer != 'y' && answer != 'Y')
	  return 0;

	if (corelim.rlim_max != RLIM_INFINITY) {
	  /* Hard limit is not zero but is not unlimited */

	  dputs("Core dump size is hard limited to ", STDERR_FILENO);
	  dputl(corelim.rlim_max, STDERR_FILENO);
	  dputs("B. Try to unlimit? ", STDERR_FILENO);

	  c = answer = dgetc(STDIN_FILENO);
	  flush_stdin();

	  if (answer == 'y' || answer == 'Y') {
	    rlim_t old_max = corelim.rlim_max;

	    corelim.rlim_cur = corelim.rlim_max = RLIM_INFINITY;
	    if (setrlimit(RLIMIT_CORE, &corelim)) {
	      strerror_r(errno, errstr, sizeof(errstr));

	      dputs("Unable to unlimit core size: ", STDERR_FILENO);
	      dputs(errstr, STDERR_FILENO);
	      dputs("\nFalling back to hard limit: ", STDERR_FILENO);
	      dputl(old_max, STDERR_FILENO);
	      dputs("B\n", STDERR_FILENO);

	      corelim.rlim_cur = corelim.rlim_max = old_max;
	      set_corelim = 1;
	    }
	  }
	  else {
	    corelim.rlim_cur = corelim.rlim_max;
	    set_corelim = 1;
	  }
	}
	else {
	  /* No hard limit */
	  corelim.rlim_cur = corelim.rlim_max;
	  set_corelim = 1;
	}
      }
    }
    else {
      /* Soft limit is not zero */

      if (corelim.rlim_cur != RLIM_INFINITY) {
	/* But it's not unlimited either */

	dputs("Core dump size is limited to ", STDERR_FILENO);
	dputl(corelim.rlim_cur, STDERR_FILENO);
	dputs("B. Unlimit? ", STDERR_FILENO);

	c = answer = dgetc(STDIN_FILENO);
	flush_stdin();

	if (answer == 'y' || answer == 'Y') {
	  if (corelim.rlim_max != RLIM_INFINITY) {
	    /* It is hard limited */

	    dputs("It is hard limited. Try to unlimit anyway? ",
		  STDERR_FILENO);

	    c = answer = dgetc(STDIN_FILENO);
	    flush_stdin();

	    if (answer == 'y' || answer == 'Y') {
	      rlim_t old_max = corelim.rlim_max;

	      corelim.rlim_cur = corelim.rlim_max = RLIM_INFINITY;
	      if (setrlimit(RLIMIT_CORE, &corelim)) {
		strerror_r(errno, errstr, sizeof(errstr));

		dputs("Unable to unlimit core size: ", STDERR_FILENO);
		dputs(errstr, STDERR_FILENO);
		dputs("\nFalling back to hard limit: ", STDERR_FILENO);
		dputl(old_max, STDERR_FILENO);
		dputs("B\n", STDERR_FILENO);

		corelim.rlim_cur = corelim.rlim_max = old_max;
		set_corelim = 1;
	      }
	    }
	  }
	  else {
	    /* It's not hard limited */
	    corelim.rlim_cur = corelim.rlim_max;
	    set_corelim = 1;
	  }
	}
      }
    }

    if (set_corelim && setrlimit(RLIMIT_CORE, &corelim)) {
      strerror_r(errno, errstr, sizeof(errstr));

      dputs("Unable to set core size limit to ", STDERR_FILENO);
      dputl(corelim.rlim_cur, STDERR_FILENO);
      dputs("B (hard limit ", STDERR_FILENO);
      dputl(corelim.rlim_max, STDERR_FILENO);
      dputs("B): ", STDERR_FILENO);
      dputs(errstr, STDERR_FILENO);
      dputs("\n", STDERR_FILENO);

      if (!getrlimit(RLIMIT_CORE, &corelim)) {
	dputs("Soft limit is ", STDERR_FILENO);
	dputl(corelim.rlim_cur, STDERR_FILENO);
	dputs("B and hard limit is ", STDERR_FILENO);
	dputl(corelim.rlim_max, STDERR_FILENO);
	dputs("B\n", STDERR_FILENO);
      }
    }
  }

  dputs("\nDumping core.\n\n"
	"Please note that core dumps may fail under certain conditions. "
	"The core dump\n"
	"will probably be called \"core\" or \"core.", STDERR_FILENO);
  dputl(getpid(), STDERR_FILENO);
  dputs("\". See the core(5) manpage for more\n"
	"info.\n", STDERR_FILENO);

  /* Finally dump core (or try to at least) */
  if (raise(SIGABRT))
    return 1;

  /* If we're still here, we failed to dump core */
  return -1;
}

/* Write an integer to `fd' in an async-signal-safe manner. Returns 0
   on success, nonzero on error. */
static int dputl(long num, int fd) {
  char c;
  long digit;
  long magnitude = 1;

  if (num < 0) {
    /* The number is negative. Write a minus sign... */
    c = '-';
    if (write(fd, &c, 1) < 1)
      return 1;

    /* ...and then the rest of the number. */
    return dputl(-num, fd);
  }

  /* Get the first digit. */
  for (digit = num; digit > 9; digit /= 10)
    magnitude *= 10;

  /* Write it. */
  c = digit + '0';
  if (write(fd, &c, 1) < 1)
    return 1;

  if (magnitude == 1) {
    /* We're done! */
    return 0;
  }

  /* Write the rest of the number. */
  return dputl(num - (digit * magnitude), fd);
}

/* Write a nul terminated string to `fd'. Returns 0 on success,
   nonzero on error. */
static int dputs(const char *buf, int fd) {
  size_t count = strlen(buf);

  return (write(fd, buf, count) < count);
}

/* Get a single character from `fd'. Returns the character on success,
   EOF on error. */
static int dgetc(int fd) {
  char c;

  if (read(fd, &c, 1) < 1)
    return EOF;

  return (int)c;
}
