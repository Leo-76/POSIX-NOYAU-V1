#!/bin/sh
# Ecrit le tableau C de la police de la console (256 caracteres de 8 rangees de 5 bits, bit 4 a gauche).
# usage : police.sh share/polices/console.txt > police.h
exec awk '
/^#/ || NF == 0 { next }
NF != 9 || $1 < 0 || $1 > 255 { print "police.sh: ligne " NR " incorrecte" > "/dev/stderr"; faux = 1; exit 1 }
{
    for (i = 2; i <= 9; i++) {
        if (length($i) != 5 || $i ~ /[^.#]/) { print "police.sh: ligne " NR " : rangee incorrecte" > "/dev/stderr"; faux = 1; exit 1 }
        v = 0
        for (k = 1; k <= 5; k++) v = v * 2 + (substr($i, k, 1) == "#")
        g[$1 + 0, i - 2] = v
    }
}
END {
    if (faux) exit 1
    print "/* produit par tools/police.sh depuis share/polices/console.txt */"
    print "static const u8 police[256][8] = {"
    for (c = 0; c < 256; c++) {
        printf "{"
        for (r = 0; r < 8; r++) printf "%d,", g[c, r] + 0
        print "},"
    }
    print "};"
}' "$1"
