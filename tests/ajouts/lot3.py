# lot 3 : bibliotheques de lib/ et leurs commandes

essai("essai_lib : codec, json, ini, v7, ajouts POSIX et BSD", "essai_lib", "bibliotheques : 134/134")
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
