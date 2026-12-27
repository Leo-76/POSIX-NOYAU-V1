calc: y.tab.o lex.yy.o
	$(CC) -o $@ y.tab.o lex.yy.o -l y -l l
y.tab.c y.tab.h: calc.y
	$(YACC) -d calc.y
lex.yy.c: calc.l
	$(LEX) calc.l
lex.yy.o: y.tab.h
mots: mots.l
	$(LEX) -t mots.l > mots.c
	$(CC) -o $@ mots.c -l l
.PHONY: salut
salut:
	echo bonjour
