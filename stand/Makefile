# demarrage : GRUB charge le noyau (Multiboot) avec ce menu
TOP = ..
include $(TOP)/share/mk/bsd.own.mk
.DEFAULT_GOAL := all
all: $(B)/isodir/boot/grub/grub.cfg
$(B)/isodir/boot/grub/grub.cfg: grub.cfg
	mkdir -p $(B)/isodir/boot/grub
	cp grub.cfg $@
.PHONY: all
