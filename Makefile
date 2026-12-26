# POSIX-NOYAU : compilation croisee x86_64 (x86_64-elf-gcc, ou gcc sous Linux x86_64 avec CROSS=)
CROSS ?= x86_64-elf-
CC = $(CROSS)gcc
LD = $(CROSS)ld
OBJCOPY = $(CROSS)objcopy
COMMUN = -std=gnu11 -Os -ffreestanding -fno-pic -fno-pie -fno-stack-protector -mgeneral-regs-only -mno-red-zone -fno-asynchronous-unwind-tables -fcf-protection=none -Wall -Wextra -Wno-unused-parameter -Iinclude
KFLAGS = $(COMMUN) -mcmodel=kernel -fno-tree-loop-distribute-patterns
UFLAGS = $(COMMUN) -mcmodel=small -ffunction-sections -fno-tree-loop-distribute-patterns -Iuser/include
B = build
PROGS = init sh boite essais
KOBJ = $(addprefix $(B)/k/,boot.o trap.o main.o lib.o mm.o proc.o signal.o fs.o file.o tty.o exec.o syscall.o verrou.o menu.o temps.o select.o mmap.o fil.o ata.o disque.o binaires.o)

all: $(B)/noyau.elf

$(B)/k/%.o: kernel/%.c kernel/k.h include/abi.h kernel/claviers.h | $(B)/k
	$(CC) $(KFLAGS) -c $< -o $@
$(B)/k/%.o: kernel/%.S | $(B)/k
	$(CC) -c $< -o $@
$(B)/u/%.o: user/%.c user/include/posix.h user/include/posix2.h user/include/libc.h user/include/pthread.h user/include/semaphore.h user/include/mqueue.h user/include/aio.h user/include/regex.h user/include/spawn.h include/abi.h | $(B)/u
	$(CC) $(UFLAGS) -c $< -o $@
$(B)/u/bin/%.o: user/bin/%.c user/bin/essais_guide.h user/bin/essais_fils.h user/bin/essais_ipc.h user/bin/essais_spawn.h user/bin/outils.h user/include/posix.h user/include/posix2.h user/include/libc.h user/include/pthread.h user/include/semaphore.h user/include/mqueue.h user/include/aio.h user/include/regex.h user/include/spawn.h include/abi.h | $(B)/u
	$(CC) $(UFLAGS) -c $< -o $@
$(B)/u/crt0.o: user/crt0.S | $(B)/u
	$(CC) -c $< -o $@
$(B)/u/setjmp.o: user/setjmp.S | $(B)/u
	$(CC) -c $< -o $@
$(B)/bin/%: $(B)/u/crt0.o $(B)/u/bin/%.o $(B)/u/libc.o $(B)/u/libc2.o $(B)/u/libc3.o $(B)/u/libc4.o $(B)/u/libc5.o $(B)/u/libc6.o $(B)/u/libc7.o $(B)/u/setjmp.o user/user.ld | $(B)/bin
	$(LD) -static -s --gc-sections -z max-page-size=0x1000 -T user/user.ld -o $@ $(filter %.o,$^)

# les programmes sont incorpores au noyau, qui les installe dans /bin au demarrage
$(B)/k/binaires.o: $(addprefix $(B)/bin/,$(PROGS)) | $(B)/k
	{ echo '.section .rodata'; for p in $(PROGS); do printf '.balign 16\nd_%s: .incbin "$(B)/bin/%s"\nf_%s:\nn_%s: .asciz "%s"\n' $$p $$p $$p $$p $$p; done; \
	  printf '.balign 8\n.global binaires\nbinaires:\n'; for p in $(PROGS); do echo ".quad n_$$p, d_$$p, f_$$p"; done; echo '.quad 0, 0, 0'; } > $(B)/k/binaires.S
	$(CC) -c $(B)/k/binaires.S -o $@

$(B)/noyau64.elf: $(KOBJ) kernel/linker.ld
	$(LD) -z max-page-size=0x1000 -T kernel/linker.ld -o $@ $(KOBJ)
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
iso: all
	sh iso/construire.sh
clean:
	rm -rf $(B)
.PHONY: all run run-disque test iso clean
.PRECIOUS: $(B)/u/bin/%.o $(B)/u/%.o
