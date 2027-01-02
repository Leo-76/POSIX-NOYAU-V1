# le noyau, qui incorpore les programmes et les installe au demarrage
TOP = ..
include $(TOP)/share/mk/bsd.own.mk

KFLAGS = $(COMMUN) -iquote $(TOP)/include -iquote sys -mgeneral-regs-only -mcmodel=kernel -fno-tree-loop-distribute-patterns
include conf/programmes.mk
# programmes installes hors de /bin : chemin dans build/, installes sous /usr
LIBEXEC = $(addprefix libexec/,getty atrun fingerd mail.local)
RESCUE = rescue/rescue
HORS_BIN = $(foreach p,$(LIBEXEC),/usr/$(p)=$(B)/$(p)) /$(RESCUE)=$(B)/$(RESCUE)
# image personnelle : make SSH_DIR=dossier (hors du depot) y met authorized_keys et cle_hote, et sshd demarre
ifdef SSH_DIR
HORS_BIN += /etc/ssh/authorized_keys=$(SSH_DIR)/authorized_keys /etc/ssh/cle_hote=$(SSH_DIR)/cle_hote
endif
SOURCES_C17 = $(wildcard $(TOP)/tests/c17/*)
SOURCES_DEVT = $(wildcard $(TOP)/tests/devt/*)
SOURCES_SHARE = $(B)/share/zoneinfo/zones.tab \
        $(patsubst $(TOP)/share/%,$(B)/share/%,$(wildcard $(TOP)/share/locale/*.loc $(TOP)/share/claviers/*.kbd $(TOP)/share/dict/* $(TOP)/share/misc/* $(TOP)/share/learn/*/* $(TOP)/share/examples/*))
ARCHIVES = $(addprefix $(B)/,libl.a liby.a libcodec.a libjson.a libini.a libreseau.a libson.a libv7.a libutil.a libsbuf.a libmd.a libexecinfo.a libcalendar.a libfetch.a)
SOURCES_ETC = $(wildcard $(TOP)/etc/rc.conf $(TOP)/etc/newsyslog.conf $(TOP)/etc/defaults/* $(TOP)/etc/periodic/*/*)
PAGES = $(wildcard $(TOP)/share/man/man1/*.1 $(TOP)/gnu/share/man/man1/*.1 $(TOP)/xnu/share/man/man1/*.1 $(TOP)/bsd/share/man/man1/*.1 $(TOP)/hybride/share/man/man1/*.1)
ETC = $(addprefix $(TOP)/etc/,passwd group hosts networks protocols services motd aide shadow at.deny cron.deny resolv.conf syslog.conf rc.d/syslogd rc.d/cron rc ttys shells)
include conf/objets.mk

vpath %.c tests crypto kern vm fs net dev bsd/kern bsd/vfs bsd/dev/random xnu/osfmk/kern gnu/kern gnu/linux xnu/osfmk/ipc xnu/osfmk/vm xnu/bsd/kern hybride
vpath %.S amd64

.DEFAULT_GOAL := all
all: $(B)/noyau.elf

$(B)/k/%.o: %.c sys/k.h $(TOP)/include/abi.h $(TOP)/include/sys/event.h $(TOP)/include/mach/mach_host.h $(TOP)/include/mach/message.h $(TOP)/include/mach/gsync.h $(TOP)/include/mach/pc_sample.h $(TOP)/include/gnu_linux.h gnu/linux/linux.h $(TOP)/include/sys/unistd.h $(TOP)/include/sys/procctl.h $(TOP)/include/sys/ktrace.h $(TOP)/include/sys/umtx.h $(TOP)/include/sys/user.h $(wildcard $(TOP)/include/mach/*.h) xnu/osfmk/ipc/ipc_port.h dev/claviers.h dev/pilote.h $(TOP)/include/reseau_dev.h $(wildcard */*/*.c */*/*.h netinet/* hybride/*.c) | $(B)/k
	$(CC) $(KFLAGS) -c $< -o $@
# SHA-256 de crypto/, compile comme le noyau
$(B)/k/sha256.o: $(TOP)/crypto/libcrypto/sha256.c $(TOP)/include/crypto.h | $(B)/k
	$(CC) $(KFLAGS) -I$(TOP)/include -c $< -o $@
$(B)/k/%.o: %.S | $(B)/k
	$(CC) -c $< -o $@
$(B)/k/etc.o: $(ETC) tools/incorpore_etc.sh | $(B)/k
	sh tools/incorpore_etc.sh $(ETC) > $(B)/k/etc.S
	$(CC) -c $(B)/k/etc.S -o $@
$(B)/k/binaires.o: $(addprefix $(B)/bin/,$(PROGS)) $(addprefix $(B)/,$(LIBEXEC) $(RESCUE)) $(B)/f77.o $(B)/c17.o $(ARCHIVES) $(ENTETES) $(SOURCES_C17) $(SOURCES_DEVT) $(PAGES) $(SOURCES_SHARE) $(SOURCES_ETC) tools/incorpore.sh | $(B)/k
	sh tools/incorpore.sh $(TOP) $(B) "$(PROGS) $(HORS_BIN)" $(ENTETES) $(SOURCES_C17) $(SOURCES_DEVT) $(ARCHIVES) $(PAGES) $(SOURCES_SHARE) $(SOURCES_ETC) $(B)/f77.o $(B)/c17.o > $(B)/k/binaires.S
	$(CC) -c $(B)/k/binaires.S -o $@

$(B)/noyau64.elf: $(KOBJ) amd64/linker.ld
	$(LD) -z max-page-size=0x1000 -T amd64/linker.ld -o $@ $(KOBJ)
# Multiboot 1 exige une enveloppe ELF 32 bits
$(B)/noyau.elf: $(B)/noyau64.elf
	$(OBJCOPY) -O elf32-i386 $< $@
$(B)/k:
	mkdir -p $@
.PHONY: all
