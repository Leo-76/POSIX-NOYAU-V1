BINAIRE(fmod, reste(x, y, 0, NULL))
BINAIRE(remainder, reste(x, y, 1, NULL))
float remquof(float x, float y, int *q) { return (float)reste(x, y, 1, q); }
