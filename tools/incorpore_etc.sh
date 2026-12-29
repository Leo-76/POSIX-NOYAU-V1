#!/bin/sh
# Ecrit l'assembleur qui incorpore au noyau les fichiers de etc/ (symboles etc_nom et etc_nom_fin).
echo '.section .rodata'
for f in "$@"; do
    n=$(echo "${f##*/}" | tr . _)
    printf '.global etc_%s, etc_%s_fin\netc_%s: .incbin "%s"\netc_%s_fin:\n' $n $n $n "$f" $n
done
