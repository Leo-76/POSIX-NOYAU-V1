# zlib 1.4 (code tiers, voir LICENSE) construite pour la libc de V1 : libz.a et son programme d'essai
TOP = ../..
include $(TOP)/share/mk/bsd.own.mk
Z = $(B)/contrib/zlib
ZFLAGS = $(UFLAGS) -DHAVE_UNISTD_H -I.
OBJETS = $(patsubst %.c,$(Z)/%.o,$(wildcard *.c))
all: $(Z)/example
$(Z):
	mkdir -p $@
$(Z)/%.o: %.c $(wildcard *.h) | $(Z)
	$(CC) $(ZFLAGS) -c $< -o $@
$(Z)/example.o: test/example.c $(wildcard *.h) | $(Z)
	$(CC) $(ZFLAGS) -c $< -o $@
$(Z)/libz.a: $(OBJETS)
	$(CROSS)ar rcs $@ $^
$(Z)/example: $(Z)/example.o $(Z)/libz.a
	$(MAKE) --no-print-directory -C $(TOP)/lib
	$(LD) -static -s --gc-sections -z max-page-size=0x1000 -T $(TOP)/lib/libc/user.ld -o $@ $(B)/u/crt0.o $^ $(LIBOBJS)
.PHONY: all
