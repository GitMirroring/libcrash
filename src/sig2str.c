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

/* sig2str.c -- convert signal numbers to names */

#ifdef HAVE_CONFIG_H
# include <config.h>
#endif

#include <stddef.h> /* For NULL */
#include <signal.h> /* For signal definitions */

#define STR(x) #x
#define XSTR(x) STR(x)

#define SIG_RETURN(signame)			\
  if (signum == SIG##signame)			\
    return XSTR(signame)

/* Convert `signum' to a signal name (without the leading
   "SIG"). Returns the signal name on success, NULL on error. */
char *sig2str(int signum) {
#ifdef SIGHUP
  SIG_RETURN(HUP);
#endif
#ifdef SIGINT
  SIG_RETURN(INT);
#endif
#ifdef SIGQUIT
  SIG_RETURN(QUIT);
#endif
#ifdef SIGILL
  SIG_RETURN(ILL);
#endif
#ifdef SIGTRAP
  SIG_RETURN(TRAP);
#endif
#ifdef SIGABRT
  SIG_RETURN(ABRT);
#endif
#ifdef SIGFPE
  SIG_RETURN(FPE);
#endif
#ifdef SIGKILL
  SIG_RETURN(KILL);
#endif
#ifdef SIGSEGV
  SIG_RETURN(SEGV);
#endif
  /* On Haiku, SIGSEGV == SIGBUS, but we prefer SIGSEGV, so SIGBUS
     must be listed second. */
#ifdef SIGBUS
  SIG_RETURN(BUS);
#endif
#ifdef SIGPIPE
  SIG_RETURN(PIPE);
#endif
#ifdef SIGALRM
  SIG_RETURN(ALRM);
#endif
#ifdef SIGTERM
  SIG_RETURN(TERM);
#endif
#ifdef SIGUSR1
  SIG_RETURN(USR1);
#endif
#ifdef SIGUSR2
  SIG_RETURN(USR2);
#endif
#ifdef SIGCHLD
  SIG_RETURN(CHLD);
#endif
#ifdef SIGURG
  SIG_RETURN(URG);
#endif
#ifdef SIGSTOP
  SIG_RETURN(STOP);
#endif
#ifdef SIGTSTP
  SIG_RETURN(TSTP);
#endif
#ifdef SIGCONT
  SIG_RETURN(CONT);
#endif
#ifdef SIGTTIN
  SIG_RETURN(TTIN);
#endif
#ifdef SIGTTOU
  SIG_RETURN(TTOU);
#endif

  /* Signals required by POSIX 1003.1-2001 with the XSI extension. */
#ifdef SIGSYS
  SIG_RETURN(SYS);
#endif
#ifdef SIGPOLL
  SIG_RETURN(POLL);
#endif
#ifdef SIGVTALRM
  SIG_RETURN(VTALRM);
#endif
#ifdef SIGPROF
  SIG_RETURN(PROF);
#endif
#ifdef SIGXCPU
  SIG_RETURN(XCPU);
#endif
#ifdef SIGXFSZ
  SIG_RETURN(XFSZ);
#endif

  /* Unix Version 7. */
#ifdef SIGIOT
  SIG_RETURN(IOT);      /* Older name for ABRT. */
#endif
#ifdef SIGEMT
  SIG_RETURN(EMT);
#endif

  /* USG Unix. */
#ifdef SIGPHONE
  SIG_RETURN(PHONE);
#endif
#ifdef SIGWIND
  SIG_RETURN(WIND);
#endif

  /* Unix System V. */
#ifdef SIGCLD
  SIG_RETURN(CLD);
#endif
#ifdef SIGPWR
  SIG_RETURN(PWR);
#endif

  /* GNU/Linux 2.2 and Solaris 8. */
#ifdef SIGCANCEL
  SIG_RETURN(CANCEL);
#endif
#ifdef SIGLWP
  SIG_RETURN(LWP);
#endif
#ifdef SIGWAITING
  SIG_RETURN(WAITING);
#endif
#ifdef SIGFREEZE
  SIG_RETURN(FREEZE);
#endif
#ifdef SIGTHAW
  SIG_RETURN(THAW);
#endif
#ifdef SIGLOST
  SIG_RETURN(LOST);
#endif
#ifdef SIGWINCH
  SIG_RETURN(WINCH);
#endif

    /* GNU/Linux 2.2. */
#ifdef SIGINFO
  SIG_RETURN(INFO);
#endif
#ifdef SIGIO
  SIG_RETURN(IO);
#endif
#ifdef SIGSTKFLT
  SIG_RETURN(STKFLT);
#endif

  /* AIX 5L. */
#ifdef SIGDANGER
  SIG_RETURN(DANGER);
#endif
#ifdef SIGGRANT
  SIG_RETURN(GRANT);
#endif
#ifdef SIGMIGRATE
  SIG_RETURN(MIGRATE);
#endif
#ifdef SIGMSG
  SIG_RETURN(MSG);
#endif
#ifdef SIGPRE
  SIG_RETURN(PRE);
#endif
#ifdef SIGRETRACT
  SIG_RETURN(RETRACT);
#endif
#ifdef SIGSAK
  SIG_RETURN(SAK);
#endif
#ifdef SIGSOUND
  SIG_RETURN(SOUND);
#endif

  /* Older AIX versions. */
#ifdef SIGALRM1
  SIG_RETURN(ALRM1);    /* unknown; taken from Bash 2.05 */
#endif
#ifdef SIGKAP
  SIG_RETURN(KAP);      /* Older name for SIGGRANT. */
#endif
#ifdef SIGVIRT
  SIG_RETURN(VIRT);     /* unknown; taken from Bash 2.05 */
#endif
#ifdef SIGWINDOW
  SIG_RETURN(WINDOW);   /* Older name for SIGWINCH. */
#endif

  /* BeOS */
#ifdef SIGKILLTHR
  SIG_RETURN(KILLTHR);
#endif

  /* Older HP-UX versions. */
#ifdef SIGDIL
  SIG_RETURN(DIL);
#endif

  /* Korn shell and Bash, of uncertain vintage. */
  if (signum == 0)
    return "EXIT";

  /* Unknown signal. */
  return NULL;
}
