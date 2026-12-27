/* ---------- operations exactes ---------- */
#define TROIS_TYPES(nom, corps) \
    float nom##f(float x) { return (float)(corps); } \
    double nom(double x) { return (double)(corps); } \
    L nom##l(L x) { return (corps); }
float sqrtf(float x) { if (x < 0) errno = EDOM; __asm__("sqrtss %1, %0" : "=x"(x) : "x"(x)); return x; }
