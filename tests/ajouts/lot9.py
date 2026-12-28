# lot 9 : as et ld
def _ecrit(chemin, texte):
    machine.lance("rm -f %s" % chemin)
    for ligne in texte.split("\n"):
        machine.lance("printf '%%s\\n' '%s' >>%s" % (ligne, chemin))


_ecrit("/tmp/s.s", """.text
.globl _start
_start:
    mov $1, %eax
    mov $1, %edi
    lea texte(%rip), %rsi
    mov $longueur, %edx
    int $0x80
    xor %ecx, %ecx
    mov $5, %ebx
1:  add %ebx, %ecx
    dec %ebx
    jnz 1b
    mov %ecx, %edi
    mov $60, %eax
    int $0x80
.section .rodata
texte: .ascii "assemble ici\\n"
.set longueur, 13""")
essai("as et ld : un programme sans bibliotheque", "cd /tmp && as -o s.o s.s && ld -o s s.o && ./s; echo code=$?; cd /", "assemble ici", "code=15")
essai("as : les symboles", "nm /tmp/s.o", "_start", "texte")
_ecrit("/tmp/p.c", """int double_(int);
int printf(const char *, ...);
int main(void) { printf("vaut %d\\n", double_(21)); return 0; }""")
_ecrit("/tmp/d.s", """.text
.globl double_
double_:
    lea (%rdi,%rdi), %eax
    ret""")
essai("ld : C compile par c17, fonction en assembleur", "cd /tmp && c17 -c p.c && as -o d.o d.s && ld -o p p.o d.o /usr/lib/c17.o && ./p; cd /", "vaut 42", delai=90)
essai("ld : la fonction prise dans une archive", "cd /tmp && rm -f libd.a p && ar -r libd.a d.o && ld -o p p.o /usr/lib/c17.o -L /tmp -l d && ./p; cd /", "vaut 42", delai=90)
essai("ld : reference indefinie", "cd /tmp && ld -o q p.o /usr/lib/c17.o; cd /", "reference indefinie", "double_", delai=60)
essai("ld : definition en double", "cd /tmp && ld -o q d.o d.o; cd /", "defini deux fois")
essai("as : instruction inconnue", "echo 'xyz %eax' | as -o /tmp/x.o", "instruction inconnue", code=1)
essai("as : registre inconnu", "echo 'inc %zz' | as -o /tmp/x.o", "registre inconnu", code=1)
