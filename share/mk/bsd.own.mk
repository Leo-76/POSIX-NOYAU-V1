# reglages communs ; chaque Makefile definit TOP (la racine des sources) avant de l'inclure
# la cible : compilateur et options du processeur
include $(TOP)/targets/amd64/toolchain.mk
B = $(TOP)/build
UFLAGS = $(COMMUN) -I$(TOP)/include -mcmodel=small -ffunction-sections -fno-tree-loop-distribute-patterns
# en-tetes installes dans /usr/include ; abi.h reste le dernier
ENTETES = $(filter-out $(TOP)/include/abi.h,$(wildcard $(TOP)/include/*.h $(TOP)/include/*/*.h)) $(TOP)/include/abi.h
# la bibliotheque, dans l'ordre de l'edition des liens
LIBOBJS = $(addprefix $(B)/u/,base.o flux.o complements.o fils.o synchro.o regex.o spawn.o divers.o larges.o messages.o relatifs.o nombres.o terminfo.o curses.o reseau.o courantes.o c11.o conversions.o systemv.o linux.o libm.o libm_env.o libm_complexe.o setjmp.o)
