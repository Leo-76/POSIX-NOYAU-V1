# les donnees installees dans /usr/share, preparees dans build/share
TOP = ..
include $(TOP)/share/mk/bsd.own.mk

FUSEAUX = $(addprefix zoneinfo/,europe afrique amerique asie oceanie)
COPIES = $(addprefix $(B)/share/,$(wildcard locale/*.loc claviers/*.kbd))
S = $(B)/share

.DEFAULT_GOAL := all
all: $(S)/zoneinfo/zones.tab $(COPIES)

$(S)/zoneinfo/zones.tab: $(FUSEAUX) | $(S)/zoneinfo
	cat $(FUSEAUX) > $@
$(S)/locale/%: locale/% | $(S)/locale
	cp $< $@
$(S)/claviers/%: claviers/% | $(S)/claviers
	cp $< $@
$(S)/zoneinfo $(S)/locale $(S)/claviers:
	mkdir -p $@
.PHONY: all
