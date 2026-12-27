# construit chaque sous-dossier de SUBDIR
.DEFAULT_GOAL := all
all: $(SUBDIR)
$(SUBDIR):
	@$(MAKE) --no-print-directory -C $@
.PHONY: all $(SUBDIR)
