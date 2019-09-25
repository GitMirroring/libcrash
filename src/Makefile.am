#######################################################################
# Libcrash is a library to aid in debugging programs when they crash. #
# Copyright (C) 2019  Asher Gordon <AsDaGo@posteo.net>                #
#                                                                     #
# This file is part of libcrash.                                      #
#                                                                     #
# Libcrash is free software: you can redistribute it and/or modify    #
# it under the terms of the GNU General Public License as published   #
# by the Free Software Foundation, either version 3 of the License,   #
# or (at your option) any later version.                              #
#                                                                     #
# Libcrash is distributed in the hope that it will be useful,         #
# but WITHOUT ANY WARRANTY; without even the implied warranty of      #
# MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the       #
# GNU General Public License for more details.                        #
#                                                                     #
# You should have received a copy of the GNU General Public License   #
# along with libcrash.  If not, see <https://www.gnu.org/licenses/>.  #
#######################################################################

lib_LTLIBRARIES = libcrash.la
libcrash_la_SOURCES = crash.c crash.h core.c core.h io.c io.h strerror_r.h
libcrash_la_LDFLAGS = -version-info @VERSION_INFO@ \
		      -export-symbols-regex '^crash_'
include_HEADERS = crash.h

# Gnulib stuff
AM_CPPFLAGS += -I$(top_builddir)/lib -I$(top_srcdir)/lib
libcrash_la_LIBADD = $(top_builddir)/lib/libgnu.la
