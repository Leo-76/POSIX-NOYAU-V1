/* lecture d'un secret sur l'entree standard, sans echo si c'est un terminal */
#include <libc.h>
#include <auth.h>

int lit_secret(const char *invite, char *s, size_t max)
{
    struct termios avant, sans; size_t n = 0; char c; ssize_t k;
    int terminal = !tcgetattr(0, &avant);
    if (terminal) {
        sans = avant; sans.c_lflag &= ~ECHO;
        tcsetattr(0, TCSAFLUSH, &sans);
        dprintf(2, "%s", invite);
    }
    while ((k = read(0, &c, 1)) == 1 && c != '\n') if (n + 1 < max) s[n++] = c;
    s[n] = 0;
    if (terminal) { tcsetattr(0, TCSAFLUSH, &avant); dprintf(2, "\n"); }
    return k < 0 || (!k && !n) ? -1 : 0;
}
