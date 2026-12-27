# POSIX-NOYAU : compilation croisee x86_64 (x86_64-elf-gcc, ou gcc sous Linux x86_64 avec CROSS=)
CROSS ?= x86_64-elf-
CC = $(CROSS)gcc
LD = $(CROSS)ld
OBJCOPY = $(CROSS)objcopy
COMMUN = -std=gnu11 -Os -ffreestanding -fno-pic -fno-pie -fno-stack-protector -mno-red-zone -fno-asynchronous-unwind-tables -fcf-protection=none -Wall -Wextra -Wno-unused-parameter
KFLAGS = $(COMMUN) -iquote include -mgeneral-regs-only -mcmodel=kernel -fno-tree-loop-distribute-patterns
UFLAGS = $(COMMUN) -mcmodel=small -ffunction-sections -fno-tree-loop-distribute-patterns -Iinclude
B = build
ENTETES = $(filter-out include/abi.h,$(wildcard include/*.h include/*/*.h)) include/abi.h
SOURCES_C17 = $(wildcard tests/c17/*)
# pour c17 : la bibliotheque en un seul objet, et les en-tetes
BIBLIO = $(addprefix $(B)/u/,crt0.o libc.o libc2.o libc3.o libc4.o libc5.o libc6.o libc7.o libc8.o libc9.o libc10.o libc11.o libc12.o libc13.o libc14.o libc15.o libc16.o libc17.o libc18.o libc19.o libm.o libm_env.o libm_complexe.o setjmp.o)
# les outils de developpement, et les bibliotheques -l l et -l y
DEVT = ar nm strip m4 patch make awk lex yacc cflow ctags cxref
ARCHIVES = $(B)/libl.a $(B)/liby.a
SOURCES_DEVT = $(wildcard tests/devt/*)
PROGS = init sh boite essais newgrp planif essai_if essai_fp vi essai_vi essai_reseau essai_base c17 essai_c17 $(DEVT) essai_devt essai_plus ipcs ipcrm essai_noyau
KOBJ = $(addprefix $(B)/k/,boot.o trap.o main.o lib.o mm.o proc.o signal.o fs.o file.o tty.o exec.o syscall.o verrou.o menu.o temps.o select.o mmap.o ipc.o fil.o sock.o ata.o disque.o binaires.o)

all: $(B)/noyau.elf

$(B)/k/%.o: sys/%.c sys/k.h include/abi.h sys/claviers.h | $(B)/k
	$(CC) $(KFLAGS) -c $< -o $@
$(B)/k/%.o: sys/%.S | $(B)/k
	$(CC) -c $< -o $@
# un dossier par commande : <dossier>/<nom>/<nom>.c
DOSSIERS = bin sbin usr.bin usr.sbin tests
ENTETES_CMD = $(wildcard $(addsuffix /*.h,$(DOSSIERS)) $(addsuffix /*/*.h,$(DOSSIERS)))
define REGLE_CMD
$$(B)/u/bin/$(1).o: $$(wildcard $$(addsuffix /$(1)/$(1).c,$$(DOSSIERS))) $$(ENTETES) $$(ENTETES_CMD) | $$(B)/u
	$$(CC) $$(UFLAGS) -c $$< -o $$@
endef
$(foreach p,$(PROGS),$(eval $(call REGLE_CMD,$(p))))
$(B)/u/lib/%.o: lib/libl/%.c $(ENTETES) | $(B)/u
	mkdir -p $(B)/u/lib
	$(CC) $(UFLAGS) -c $< -o $@
$(B)/u/lib/%.o: lib/liby/%.c $(ENTETES) | $(B)/u
	mkdir -p $(B)/u/lib
	$(CC) $(UFLAGS) -c $< -o $@
$(B)/u/%.o: lib/libc/%.c $(ENTETES) $(wildcard lib/libc/*.h) | $(B)/u
	$(CC) $(UFLAGS) -c $< -o $@
$(B)/u/%.o: lib/libm/%.c $(ENTETES) $(wildcard lib/libm/*.h) | $(B)/u
	$(CC) $(UFLAGS) -c $< -o $@
$(B)/libl.a: $(B)/u/lib/l_main.o $(B)/u/lib/l_wrap.o
	$(CROSS)ar rcs $@ $^
$(B)/liby.a: $(B)/u/lib/y_main.o $(B)/u/lib/y_error.o
	$(CROSS)ar rcs $@ $^
$(B)/u/crt0.o: lib/libc/crt0.S | $(B)/u
	$(CC) -c $< -o $@
$(B)/u/setjmp.o: lib/libc/setjmp.S | $(B)/u
	$(CC) -c $< -o $@
$(B)/bin/%: $(B)/u/crt0.o $(B)/u/bin/%.o $(B)/u/libc.o $(B)/u/libc2.o $(B)/u/libc3.o $(B)/u/libc4.o $(B)/u/libc5.o $(B)/u/libc6.o $(B)/u/libc7.o $(B)/u/libc8.o $(B)/u/libc9.o $(B)/u/libc10.o $(B)/u/libc11.o $(B)/u/libc12.o $(B)/u/libc13.o $(B)/u/libc14.o $(B)/u/libc15.o $(B)/u/libc16.o $(B)/u/libc17.o $(B)/u/libc18.o $(B)/u/libc19.o $(B)/u/libm.o $(B)/u/libm_env.o $(B)/u/libm_complexe.o $(B)/u/setjmp.o lib/libc/user.ld | $(B)/bin
	$(LD) -static -s --gc-sections -z max-page-size=0x1000 -T lib/libc/user.ld -o $@ $(filter %.o,$^)

# les programmes sont incorpores au noyau, qui les installe dans /bin au demarrage
$(B)/c17.o: $(BIBLIO)
	$(LD) -r -o $@ $(BIBLIO)
	$(CROSS)strip -g $@
$(B)/k/binaires.o: $(addprefix $(B)/bin/,$(PROGS)) $(B)/c17.o $(ARCHIVES) $(ENTETES) $(SOURCES_C17) $(SOURCES_DEVT) | $(B)/k
	{ echo '.section .rodata'; for p in $(PROGS); do printf '.balign 16\nd_%s: .incbin "$(B)/bin/%s"\nf_%s:\nn_%s: .asciz "%s"\n' $$p $$p $$p $$p $$p; done; \
	  printf '.balign 8\n.global binaires\nbinaires:\n'; for p in $(PROGS); do echo ".quad n_$$p, d_$$p, f_$$p"; done; \
	  i=0; for f in $(ENTETES) $(SOURCES_C17) $(SOURCES_DEVT) $(ARCHIVES) $(B)/c17.o; do i=$$((i+1)); echo ".quad nf$$i, df$$i, ff$$i"; done; echo '.quad 0, 0, 0'; \
	  i=0; for f in $(ENTETES) $(SOURCES_C17) $(SOURCES_DEVT) $(ARCHIVES) $(B)/c17.o; do i=$$((i+1)); case $$f in include/*) d=/usr/include/$${f#include/};; tests/c17/*) d=/usr/share/c17/$${f#tests/c17/};; tests/devt/*) d=/usr/share/devt/$${f#tests/devt/};; *.a) d=/usr/lib/$${f##*/};; *) d=/usr/lib/c17.o;; esac; \
	    printf '.balign 16\ndf%s: .incbin "%s"\nff%s:\nnf%s: .asciz "%s"\n' $$i $$f $$i $$i $$d; done; } > $(B)/k/binaires.S
	$(CC) -c $(B)/k/binaires.S -o $@

$(B)/noyau64.elf: $(KOBJ) sys/linker.ld
	$(LD) -z max-page-size=0x1000 -T sys/linker.ld -o $@ $(KOBJ)
# Multiboot 1 exige une enveloppe ELF 32 bits
$(B)/noyau.elf: $(B)/noyau64.elf
	$(OBJCOPY) -O elf32-i386 $< $@

$(B)/k $(B)/u $(B)/bin:
	mkdir -p $@ $(B)/u/bin

# disque persistant facultatif (monte sur /disque)
$(B)/disque.img:
	dd if=/dev/zero of=$@ bs=1048576 count=32 2>/dev/null
run-disque: all $(B)/disque.img
	qemu-system-x86_64 -kernel $(B)/noyau.elf -drive file=$(B)/disque.img,format=raw,if=ide -m 128 -nographic -no-reboot
run: all
	qemu-system-x86_64 -kernel $(B)/noyau.elf -m 128 -nographic -no-reboot
test: all
	python3 tests/essais.py
	python3 tests/sans_serie.py
	python3 tests/disque.py
	python3 tests/systeme.py
iso: all
	sh iso/construire.sh
clean:
	rm -rf $(B)
.PHONY: all run run-disque test iso clean
.PRECIOUS: $(B)/u/bin/%.o $(B)/u/%.o $(B)/u/lib/%.o
