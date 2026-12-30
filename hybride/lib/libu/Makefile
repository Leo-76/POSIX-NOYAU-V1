NOYAU := $(dir $(lastword $(MAKEFILE_LIST)))../../../sys/hybride
B ?= build
all:
	$(MAKE) -C $(NOYAU) $(B)/u/user/libu.o $(B)/u/user/crt.o
