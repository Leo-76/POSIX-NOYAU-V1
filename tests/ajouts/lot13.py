# lot 13 : spell, tbl, eqn, troff, refer
_ecrit("/tmp/sp.txt", """Le chat mange les souris dans la maison.
.br
Les enfants chantaient une belle chanson, zorglub et brouzouf.""")
essai("spell : les seuls mots inconnus", "spell /tmp/sp.txt >/tmp/sp.out; cat /tmp/sp.out; wc -l </tmp/sp.out", "brouzouf", "zorglub", "2")
essai("spell +mots", "echo zorglub brouzouf >/tmp/sp.mots; spell +/tmp/sp.mots /tmp/sp.txt | wc -l", "0")
essai("tbl : cadre et alignement", "printf '.TS\\nallbox tab(;);\\nl n.\\npomme;1.50\\nkiwi;12\\n.TE\\n' | tbl",
      "| pomme |  1.50 |", "| kiwi  | 12    |", "+-------+-------+", ".nf")
essai("eqn", "printf '.EQ\\ndelim $$\\nx sup 2 + { a + b } over 2\\n.EN\\nsoit $sqrt { y sub 1 }$ ici\\n' | eqn", "x^2 + (a+b)/2", "soit sqrt(y_1) ici")
_ecrit("/tmp/t.ms", """.ce
Titre
.sp
Un texte (avec des parentheses) et un mot \\fBgras\\fP.""")
essai("troff : PostScript", "troff /tmp/t.ms", "%!PS-Adobe-3.0", "(Titre) show", "(\\(avec) show", "F2 setfont", "showpage", "%%Pages: 1")
_ecrit("/tmp/base", """%A A. Turing
%T Sur les nombres calculables
%D 1936

%A C. Shannon
%T Une theorie de la communication
%D 1948""")
essai("refer : numeros et liste", "printf 'Voir\\n.[\\nshannon\\n.]\\nPuis\\n.[\\nturing 1936\\n.]\\n' | refer -p /tmp/base",
      "Voir [1]", "Puis [2]", "[1] C. Shannon, Une theorie de la communication, 1948.", "[2] A. Turing")
essai("refer : usage", "refer", "usage", code=2)
