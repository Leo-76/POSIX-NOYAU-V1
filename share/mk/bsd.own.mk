# reglages communs ; chaque Makefile definit TOP (la racine des sources) avant de l'inclure
# compilation croisee x86_64 (x86_64-elf-gcc, ou gcc sous Linux x86_64 avec CROSS=)
CROSS ?= x86_64-elf-
CC = $(CROSS)gcc
LD = $(CROSS)ld
OBJCOPY = $(CROSS)objcopy
B = $(TOP)/build
COMMUN = -std=gnu11 -Os -ffreestanding -fno-pic -fno-pie -fno-stack-protector -mno-red-zone -fno-asynchronous-unwind-tables -fcf-protection=none -Wall -Wextra -Wno-unused-parameter
UFLAGS = $(COMMUN) -I$(TOP)/include -mcmodel=small -ffunction-sections -fno-tree-loop-distribute-patterns
# en-tetes installes dans /usr/include ; abi.h reste le dernier
ENTETES = $(filter-out $(TOP)/include/abi.h,$(wildcard $(TOP)/include/*.h $(TOP)/include/*/*.h)) $(TOP)/include/abi.h
# la bibliotheque, dans l'ordre de l'edition des liens
LIBOBJS = $(addprefix $(B)/u/,libc.o libc2.o libc3.o libc4.o libc5.o libc6.o libc7.o libc8.o libc9.o libc10.o libc11.o libc12.o libc13.o libc14.o libc15.o libc16.o libc17.o libc18.o libc19.o libm.o libm_env.o libm_complexe.o setjmp.o)
