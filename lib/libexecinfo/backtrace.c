/* cadre x86_64 : [rbp] = rbp de l'appelant, [rbp + 8] = adresse de retour */
#include <execinfo.h>

#define LARGEUR 19              /* "0x", 16 chiffres et le zero */
#define ECART_MAX (1 << 20)     /* au-dela, ce n'est plus la meme pile */

size_t __attribute__((noinline)) backtrace(void **adresses, size_t max)
{
    uintptr_t cadre = (uintptr_t)__builtin_frame_address(0), lu[2];
    int tube[2], code = errno;
    size_t n = 0;
    /* le noyau refuse (EFAULT) d'ecrire depuis une adresse invalide : un tube sert de
       lecture sans risque de faute quand un registre ne contient pas un cadre */
    if (pipe(tube)) return 0;
    while (n < max && cadre && !(cadre & 7)) {
        if (write(tube[1], (void *)cadre, sizeof lu) != sizeof lu || read(tube[0], lu, sizeof lu) != sizeof lu) break;
        if (!lu[1]) break;
        adresses[n++] = (void *)lu[1];
        if (lu[0] <= cadre || lu[0] - cadre > ECART_MAX) break;
        cadre = lu[0];
    }
    close(tube[0]);
    close(tube[1]);
    errno = code;
    return n;
}

char **backtrace_symbols(void *const *adresses, size_t n)
{
    char **t = malloc(n * (sizeof *t + LARGEUR) + 1);
    if (!t) return NULL;
    char *texte = (char *)(t + n);
    for (size_t i = 0; i < n; i++, texte += LARGEUR) {
        t[i] = texte;
        snprintf(texte, LARGEUR, "0x%016lx", (unsigned long)adresses[i]);
    }
    return t;
}

int backtrace_symbols_fd(void *const *adresses, size_t n, int fd)
{
    for (size_t i = 0; i < n; i++)
        if (dprintf(fd, "0x%016lx\n", (unsigned long)adresses[i]) < 0) return -1;
    return 0;
}
