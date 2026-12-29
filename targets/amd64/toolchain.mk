# cible amd64 : compilateur croise et options du processeur, inclus par share/mk/bsd.own.mk
# compilation croisee x86_64 (x86_64-elf-gcc, ou gcc sous Linux x86_64 avec CROSS=)
CROSS ?= x86_64-elf-
CC = $(CROSS)gcc
LD = $(CROSS)ld
OBJCOPY = $(CROSS)objcopy
COMMUN = -std=gnu11 -Os -ffreestanding -fno-pic -fno-pie -fno-stack-protector -mno-red-zone -fno-asynchronous-unwind-tables -fcf-protection=none -Wall -Wextra -Wno-unused-parameter
