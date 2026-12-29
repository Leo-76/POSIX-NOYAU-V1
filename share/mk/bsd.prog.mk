# un programme : PROG=nom, le source est nom.c dans le dossier de la commande ; SRCS=autres sources,
# LIBS=archives a lier
include $(TOP)/share/mk/bsd.own.mk
-include ../Makefile.inc
# dossier de sortie dans build/ : bin, sauf libexec et rescue
BINDIR ?= bin

.DEFAULT_GOAL := all
all:
ifndef LIBS_OK
	@$(MAKE) --no-print-directory -C $(TOP)/lib
endif
	@$(MAKE) --no-print-directory LIBS_OK=1 programme
programme: $(B)/$(BINDIR)/$(PROG)
AUTRES = $(patsubst %,$(B)/u/$(PROG)/%.o,$(SRCS))
$(B)/u/$(PROG)/%.o: %.c $(ENTETES) $(wildcard *.h) | $(B)/u/$(PROG)
	$(CC) $(UFLAGS) -c $< -o $@
$(B)/u/$(PROG):
	mkdir -p $@

$(B)/u/bin/$(PROG).o: $(PROG).c $(ENTETES) $(wildcard *.h ../*.h */*.c) $(PARTAGES) | $(B)/u/bin
	$(CC) $(UFLAGS) -c $< -o $@
$(B)/$(BINDIR)/$(PROG): $(B)/u/crt0.o $(B)/u/bin/$(PROG).o $(AUTRES) $(LIBS) $(LIBOBJS) $(TOP)/lib/libc/user.ld | $(B)/$(BINDIR)
	$(LD) -static -s --gc-sections -z max-page-size=0x1000 -T $(TOP)/lib/libc/user.ld -o $@ $(filter %.o %.a,$^)
$(sort $(B)/u/bin $(B)/$(BINDIR)):
	mkdir -p $@

.PHONY: all programme
.PRECIOUS: $(B)/u/bin/%.o
