## Process this file with automake to produce Makefile.in ##

AM_CPPFLAGS = -I$(srcdir)/../src

LDADD = ../src/libglpk.la

bin_PROGRAMS = glpsol dual_collect

glpsol_SOURCES = glpsol.c

dual_collect_SOURCES = dual_collect.c

check: glpsol$(EXEEXT)
	./glpsol$(EXEEXT) --version
	./glpsol$(EXEEXT) --mps $(srcdir)/murtagh.mps --max

## eof ##
