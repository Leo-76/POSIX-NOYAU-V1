# cible "contrib" : compile contrib/ et le lie a la bibliotheque de V1 ; ni make ni les essais ne la lancent
contrib:
	@$(MAKE) --no-print-directory -C lib
	@CC="$(CC)" LD="$(LD)" AR="$(CROSS)ar" NM="$(CROSS)nm" OBJDUMP="$(CROSS)objdump" UFLAGS="$(UFLAGS)" \
		LIBNOMS="$(basename $(notdir $(LIBOBJS)))" python3 tools/contrib.py $(CONTRIB)
.PHONY: contrib
