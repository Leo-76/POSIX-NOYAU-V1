# une bibliotheque : OBJS=les objets ; ARCHIVE=nom.a si l'on en fait une archive.
# OBJDIR : ou vont les objets (build/u par defaut)
include $(TOP)/share/mk/bsd.own.mk
-include ../Makefile.inc

OBJDIR ?= $(B)/u
CIBLES = $(addprefix $(OBJDIR)/,$(OBJS))

.DEFAULT_GOAL := all
all: $(if $(ARCHIVE),$(B)/$(ARCHIVE),$(CIBLES))

$(OBJDIR)/%.o: %.c $(ENTETES) $(wildcard *.h */*.c) | $(OBJDIR)
	$(CC) $(UFLAGS) -c $< -o $@
$(OBJDIR)/%.o: %.S | $(OBJDIR)
	$(CC) -c $< -o $@
ifdef ARCHIVE
$(B)/$(ARCHIVE): $(CIBLES)
	$(CROSS)ar rcs $@ $^
endif
$(OBJDIR):
	mkdir -p $@

.PHONY: all
.PRECIOUS: $(OBJDIR)/%.o
