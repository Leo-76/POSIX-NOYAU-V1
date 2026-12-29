# POSIX-NOYAU : construit la bibliotheque, les commandes, puis le noyau qui les incorpore
TOP = .
include $(TOP)/share/mk/bsd.own.mk

COMMANDES = bin sbin usr.bin usr.sbin gnu xnu bsd secure packages games libexec rescue tests

.DEFAULT_GOAL := all
all:
	@$(MAKE) --no-print-directory -C lib
	@$(MAKE) --no-print-directory LIBS_OK=1 commandes
	@$(MAKE) --no-print-directory -C share
	@$(MAKE) --no-print-directory -C sys
	@$(MAKE) --no-print-directory -C stand
commandes: $(COMMANDES)
$(COMMANDES):
	@$(MAKE) --no-print-directory -C $@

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
	python3 tests/ajouts.py
iso: all
	@$(MAKE) --no-print-directory -C release
clean:
	rm -rf $(B)
.PHONY: all commandes $(COMMANDES) run run-disque test iso clean
