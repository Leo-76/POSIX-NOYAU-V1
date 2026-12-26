# essais du langage du shell : chaque ligne "OK" ou "ECHEC"
n=0; e=0
v() { n=$((n+1)); if [ "$2" != "$3" ]; then e=$((e+1)); echo "ECHEC $1 : attendu <$3>, obtenu <$2>"; fi; }
v if "$(if false; then echo a; elif true; then echo b; else echo c; fi)" b
v for "$(for i in 1 2 3; do printf %s $i; done)" 123
i=0; while [ $i -lt 5 ]; do i=$((i+1)); [ $i = 2 ] && continue; [ $i = 4 ] && break; done; v while $i 4
i=0; until [ $i -ge 3 ]; do i=$((i+1)); done; v until $i 3
v case "$(case abc.c in *.h) echo h;; *.c|*.s) echo c;; *) echo x;; esac)" c
f() { local a=dedans; echo "$a $1 $#"; return 3; }
a=dehors; v fonction "$(f un deux)" "dedans un 2"; f >/dev/null; v return $? 3; v local $a dehors
v substitution "$(echo $(echo imbrique) `echo anciens`)" "imbrique anciens"
v arithmetique $((2+3*4-(6/2)%2)) 13
v affect-arith "$((x=5))$x $((1<2 && 3>=3))" "55 1"
unset u; v defaut "${u:-def}" def; v affecte "${u:=mis}$u" mismis; v plus "${u:+oui}" oui; v longueur ${#u} 3
p=/a/b/c.tar.gz; v prefixe ${p##*/} c.tar.gz; v suffixe ${p%.*} /a/b/c.tar; v long ${p%%.*} /a/b/c; v court ${p#*/} a/b/c.tar.gz
set -- "un deux" trois; v arobase "$(for x in "$@"; do printf '[%s]' "$x"; done)" "[un deux][trois]"
v etoile "$(for x in $*; do printf '[%s]' $x; done)" "[un][deux][trois]"; shift; v shift "$1 $#" "trois 1"
IFS=:; l=a:b::c; set -- $l; unset IFS; v ifs $# 4
v heredoc "$(cat <<FIN
valeur $((1+1))
FIN
)" "valeur 2"
v heredoc-cite "$(cat <<'FIN'
$HOME
FIN
)" '$HOME'
v tube-compose "$(for i in b a c; do echo $i; done | { read x; read y; echo $y$x; })" ab
printf 'un deux trois\n' > /tmp/l; read a b < /tmp/l; v read "$a|$b" "un|deux trois"
v sous-shell "$(a=1; (a=2); echo $a)" 1
v groupe "$({ echo g; echo h; } | wc -l)" 2
v non "$(! false && echo ok)" ok
v statut "$(false; echo $?)" 1
v statut-subst "$(y=$(false); echo $?)" 1
v dup "$(ls /nexiste 2>&1 >/dev/null | wc -l)" 1
v jokers "$(cd /etc; echo pass*)" passwd
v tilde "$(HOME=/tmp; echo ~/x)" /tmp/x
v eval "$(c='echo $z'; z=ev; eval $c)" ev
echo 'w=source' > /tmp/s; . /tmp/s; v point $w source
v sh-c "$(sh -c 'echo $1 $0' nom arg)" "arg nom"
v errexit "$(sh -c 'set -e; false; echo non'; echo $?)" 1
v piege "$(sh -c 'trap "echo fin" EXIT; echo corps')" "corps
fin"
v signal "$(sh -c 'trap "echo recu" USR1; kill -10 $$; echo apres')" "recu
apres"
v test "$([ -d /tmp -a ! -f /tmp ] && echo oui)" oui
v exporte "$(Q=1; export Q; sh -c 'echo $Q')" 1
sleep 0 & wait $!; v fond $? 0
v uname "$(uname)" POSIX-NOYAU; v uname-sm "$(uname -s -m)" "POSIX-NOYAU x86_64"; uname a 2>/dev/null; v uname-erreur $? 1
rm /tmp/l /tmp/s
x=abc; x=; v affectation-vide "[$x]" "[]"; eval; v eval-vide $? 0
printf 'poire\npomme\nabricot\npomme\n' > /tmp/u
v sort-uniq "$(sort /tmp/u | uniq -c | sort -rn | head -1 | tr -s ' ')" " 2 pomme"
v sort-n "$(printf '10\n9\n100\n' | sort -n | tr '\n' ' ')" "9 10 100 "
v cut "$(echo a:b:c | cut -d: -f2-)" b:c; v cut-c "$(echo abcdef | cut -c2-4)" bcd
v tr "$(echo Bonjour | tr a-z A-Z)" BONJOUR; v tr-d "$(echo a1b2 | tr -d '[:digit:]')" ab
v tail "$(tail -n 2 /tmp/u | tr '\n' ' ')" "abricot pomme "
v grep "$(grep -c '^po' /tmp/u)" 3; v grep-E "$(grep -E '^(a|z).*t$' /tmp/u)" abricot
v sed "$(echo 'un deux trois' | sed 's/\(deux\) \(trois\)/\2 \1/')" "un trois deux"
v sed-n "$(sed -n '2,3p' /tmp/u | tr '\n' ' ')" "pomme abricot "
v sed-g "$(echo aaa | sed -e 's/a/b/g' -e '$a\
fin' | tr '\n' ' ')" "bbb fin "
v expr "$(expr 2 + 3 \* 4)" 14; v expr-motif "$(expr abc123 : '[a-z]*\([0-9]*\)')" 123
v seq "$(seq 3 | tr '\n' ' ')" "1 2 3 "; v basename "$(basename /a/b.c .c) $(dirname /a/b.c)" "b /a"
mkdir /tmp/fd /tmp/fd/s; : > /tmp/fd/s/x.c; v find "$(find /tmp/fd -name '*.c')" /tmp/fd/s/x.c
v xargs "$(printf 'a b\nc\n' | xargs echo z)" "z a b c"
v tee "$(echo t | tee /tmp/te)$(cat /tmp/te)" tt
v classe "$(case 7 in [[:digit:]]) echo chiffre;; *) echo autre;; esac)" chiffre
set -- -a -b val -cd reste; OPTIND=1; o=
while getopts ab:cd k; do o="$o$k${OPTARG:-}."; done; v getopts "$o$OPTIND" "a.bval.c.d.5"
OPTIND=1; o=; while getopts :a: k -z -a; do o="$o$k=$OPTARG."; done; v getopts-erreurs "$o" "?=z.:=a."
alias dire='echo bonjour'
v alias "$(dire toi)" "bonjour toi"
alias ls='ls'
v alias-recursif "$(ls /tmp/te)" /tmp/te
unalias dire ls
dire 2>/dev/null; v unalias $? 127
echo un > /tmp/nc; set -C; { echo deux > /tmp/nc; } 2>/dev/null; v noclobber "$? $(cat /tmp/nc)" "1 un"; echo trois >| /tmp/nc; v force "$(cat /tmp/nc)" trois; set +C
set -a; AA=1; set +a; v allexport "$(sh -c 'echo $AA')" 1
rm -r /tmp/u /tmp/te /tmp/nc /tmp/fd
echo "shell : $((n-e))/$n"
