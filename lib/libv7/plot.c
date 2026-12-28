#include <plot.h>
#include "libc.h"

static void entier(int v) { putchar(v & 255); putchar(v >> 8 & 255); }
static void deux(int a, int b) { entier(a); entier(b); }
void openpl(void) { }
void closepl(void) { fflush(stdout); }
void erase(void) { putchar('e'); }
void space(int x0, int y0, int x1, int y1) { putchar('s'); deux(x0, y0); deux(x1, y1); }
void move(int x, int y) { putchar('m'); deux(x, y); }
void cont(int x, int y) { putchar('n'); deux(x, y); }
void line(int x0, int y0, int x1, int y1) { putchar('l'); deux(x0, y0); deux(x1, y1); }
void point(int x, int y) { putchar('p'); deux(x, y); }
void circle(int x, int y, int r) { putchar('c'); deux(x, y); entier(r); }
void label(const char *s) { putchar('t'); fputs(s, stdout); putchar('\n'); }
