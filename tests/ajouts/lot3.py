# lot 3 : bibliotheques de lib/ et leurs commandes

essai("essai_lib : codec, json, ini, v7, util, sbuf, md, execinfo, tree, ajouts POSIX, BSD et Mach", "essai_lib", "bibliotheques : 293/293")
essai("base64 : code", "echo -n bonjour | base64", "Ym9uam91cg==")
essai("base64 : aller et retour d'un programme", "base64 /bin/man | base64 -d | cmp - /bin/man && echo pareil", "pareil")
essai("base64 -d refuse", "echo 'a*b=' | base64 -d", "texte incorrect", code=1)
essai("json : mise en forme", "echo '{\"a\":[1,2]}' | json", '{\n  "a": [\n    1,\n    2\n  ]\n}')
essai("json -q", "echo '{\"a\":{\"b\":\"oui\"}}' | json -q a.b", "oui")
essai("json -c", "echo '[ 1 , {} ]' | json -c", "[1,{}]")
essai("json : texte incorrect", "echo '[1,' | json", "incorrect", code=1)
essai("c17 lie avec libcodec",
      "cd /tmp; printf '#include <codec.h>\\n#include <stdio.h>\\nint main(void){char t[9]; base64_code(\"abc\",3,t); puts(t); return 0;}\\n' >c.c; "
      "c17 -o c c.c -l codec && ./c; cd /", "YWJj", delai=90)
essai("c17 lie avec libsbuf et sys/tree.h",
      "cd /tmp; printf '#include <sbuf.h>\\n#include <stdio.h>\\n#include <sys/tree.h>\\nstruct n{int k; RB_ENTRY(n) e;};\\n"
      "static int c(struct n*a,struct n*b){return a->k-b->k;}\\nRB_HEAD(t,n); RB_GENERATE(t,n,e,c)\\n"
      "int main(void){struct t r=RB_INITIALIZER(r); static struct n a[5]; struct n*x; struct sbuf*s=sbuf_new_auto(); "
      "for(int i=0;i<5;i++){a[i].k=(i*3)%%5; RB_INSERT(t,&r,&a[i]);} RB_FOREACH(x,t,&r) sbuf_putc(s,48+x->k); "
      "sbuf_finish(s); puts(sbuf_data(s)); return 0;}\\n' >s.c; c17 -o s s.c -l sbuf && ./s; cd /", "01234", delai=90)
