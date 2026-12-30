# un programme : construit par le Makefile du noyau
NOYAU := $(dir $(lastword $(MAKEFILE_LIST)))../sys/hybride
B ?= build
all:
	$(MAKE) -C $(NOYAU) $(B)/bin/$(PROG)
