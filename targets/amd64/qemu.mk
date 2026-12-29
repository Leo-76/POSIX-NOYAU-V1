# cible amd64 : lancer le noyau sous QEMU, inclus par le Makefile principal
QEMU = qemu-system-x86_64
QEMUFLAGS = -m 128 -nographic -no-reboot

# disque persistant facultatif (monte sur /disque)
$(B)/disque.img:
	dd if=/dev/zero of=$@ bs=1048576 count=32 2>/dev/null
run-disque: all $(B)/disque.img
	$(QEMU) -kernel $(B)/noyau.elf -drive file=$(B)/disque.img,format=raw,if=ide $(QEMUFLAGS)
run: all
	$(QEMU) -kernel $(B)/noyau.elf $(QEMUFLAGS)
.PHONY: run run-disque
