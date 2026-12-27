# un programme : PROG=nom, le source est nom.c dans le dossier de la commande
include $(TOP)/share/mk/bsd.own.mk
-include ../Makefile.inc

.DEFAULT_GOAL := all
all:
ifndef LIBS_OK
	@$(MAKE) --no-print-directory -C $(TOP)/lib
endif
	@$(MAKE) --no-print-directory LIBS_OK=1 programme
programme: $(B)/bin/$(PROG)

$(B)/u/bin/$(PROG).o: $(PROG).c $(ENTETES) $(wildcard *.h ../*.h */*.c) | $(B)/u/bin
	$(CC) $(UFLAGS) -c $< -o $@
$(B)/bin/$(PROG): $(B)/u/crt0.o $(B)/u/bin/$(PROG).o $(LIBOBJS) $(TOP)/lib/libc/user.ld | $(B)/bin
	$(LD) -static -s --gc-sections -z max-page-size=0x1000 -T $(TOP)/lib/libc/user.ld -o $@ $(filter %.o,$^)
$(B)/u/bin $(B)/bin:
	mkdir -p $@

.PHONY: all programme
.PRECIOUS: $(B)/u/bin/%.o
