double sqrt(double x) { if (x < 0) errno = EDOM; __asm__("sqrtsd %1, %0" : "=x"(x) : "x"(x)); return x; }
