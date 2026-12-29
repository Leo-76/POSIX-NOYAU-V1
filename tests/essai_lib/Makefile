PROG = essai_lib
TOP = ../..
LIBS = $(B)/libcodec.a $(B)/libjson.a $(B)/libini.a $(B)/libv7.a $(B)/libutil.a $(B)/libsbuf.a $(B)/libmd.a $(B)/libexecinfo.a
# pour l'essai de backtrace
COMMUN += -fno-omit-frame-pointer
include $(TOP)/share/mk/bsd.prog.mk
$(B)/u/bin/essai_lib.o: essais_bsd.h
