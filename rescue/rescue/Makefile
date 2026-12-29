# rescue : un seul programme lie statiquement, fait des sources de bin/ et de sbin/, sans copie.
# Chaque programme est compile avec son main renomme, ses fichiers reunis (ld -r), puis tous ses autres
# noms rendus locaux (objcopy) pour qu'ils ne se heurtent pas entre programmes.
TOP = ../..
include $(TOP)/share/mk/bsd.own.mk

# nom_DIR : le dossier des sources ; nom_SRCS : les fichiers .c (sans suffixe)
PROGS = sh boite disques
sh_DIR = $(TOP)/bin/sh
sh_SRCS = sh
boite_DIR = $(TOP)/bin/boite
boite_SRCS = boite z_deflate z_inflate
disques_DIR = $(TOP)/sbin/disques
disques_SRCS = disques verif sauve
LIBS = $(B)/libcodec.a

O = $(B)/u/rescue

.DEFAULT_GOAL := all
all:
ifndef LIBS_OK
	@$(MAKE) --no-print-directory -C $(TOP)/lib
endif
	@$(MAKE) --no-print-directory LIBS_OK=1 programme
programme: $(B)/rescue/rescue

define programme_de_secours
$(O)/$(1)/%.o: $$($(1)_DIR)/%.c $$(ENTETES) $$(wildcard $$($(1)_DIR)/*.h $$($(1)_DIR)/*/*.c $$($(1)_DIR)/*/*/*.c $$($(1)_DIR)/../*.h) | $(O)/$(1)
	$$(CC) $$(UFLAGS) -Dmain=main_$(1) -c $$< -o $$@
$(O)/$(1).ro: $$(patsubst %,$(O)/$(1)/%.o,$$($(1)_SRCS))
	$$(LD) -r -o $$@ $$^
	$$(OBJCOPY) --keep-global-symbol=main_$(1) $$@
$(O)/$(1):
	mkdir -p $$@
endef
$(foreach p,$(PROGS),$(eval $(call programme_de_secours,$(p))))

$(O)/rescue.o: rescue.c $(ENTETES) | $(O)/sh
	$(CC) $(UFLAGS) -c $< -o $@
$(B)/rescue/rescue: $(B)/u/crt0.o $(O)/rescue.o $(PROGS:%=$(O)/%.ro) $(LIBS) $(LIBOBJS) $(TOP)/lib/libc/user.ld | $(B)/rescue
	$(LD) -static -s --gc-sections -z max-page-size=0x1000 -T $(TOP)/lib/libc/user.ld -o $@ $(filter %.o %.ro %.a,$^)
$(B)/rescue:
	mkdir -p $@

.PHONY: all programme
