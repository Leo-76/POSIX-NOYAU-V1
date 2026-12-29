TOP = ..
include $(TOP)/share/mk/bsd.own.mk
SUBDIR = libc libm libl liby libauth libcodec libjson libini libreseau libson libv7 libf77 libutil libsbuf libmd libexecinfo libcalendar libfetch
BIBLIO = $(B)/u/crt0.o $(LIBOBJS)

.DEFAULT_GOAL := all
all: $(SUBDIR)
	@$(MAKE) --no-print-directory -C $(TOP)/crypto
	@$(MAKE) --no-print-directory $(B)/c17.o $(B)/f77.o
$(SUBDIR):
	@$(MAKE) --no-print-directory -C $@
# pour c17 : la bibliotheque en un seul objet
$(B)/c17.o: $(BIBLIO)
	$(LD) -r -o $@ $(BIBLIO)
	$(CROSS)strip -g $@
# la bibliotheque d'execution de f77
$(B)/f77.o: $(B)/u/f77rt.o
	cp $< $@
	$(CROSS)strip -g $@
.PHONY: all $(SUBDIR)
