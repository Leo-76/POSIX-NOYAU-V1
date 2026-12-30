# les donnees installees dans /usr/share, preparees dans build/share
TOP = ..
include $(TOP)/share/mk/bsd.own.mk

FUSEAUX = $(addprefix zoneinfo/,europe afrique amerique asie oceanie)
COPIES = $(addprefix $(B)/share/,$(wildcard locale/*.loc claviers/*.kbd dict/* misc/* learn/*/* examples/*))
S = $(B)/share

.DEFAULT_GOAL := all
all: $(S)/zoneinfo/zones.tab $(COPIES)

$(S)/zoneinfo/zones.tab: $(FUSEAUX) | $(S)/zoneinfo
	cat $(FUSEAUX) > $@
$(S)/locale/%: locale/% | $(S)/locale
	cp $< $@
$(S)/examples/%: examples/% | $(S)/examples
	cp $< $@
$(S)/dict/%: dict/% | $(S)/dict
	cp $< $@
$(S)/misc/%: misc/% | $(S)/misc
	cp $< $@
$(S)/learn/%: learn/%
	mkdir -p $(@D) && cp $< $@
$(S)/claviers/%: claviers/% | $(S)/claviers
	cp $< $@
$(S)/zoneinfo $(S)/locale $(S)/claviers $(S)/dict $(S)/misc $(S)/examples:
	mkdir -p $@
.PHONY: all
