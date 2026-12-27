int fegetround(void) { return (mxcsr() >> 13 & 3) << 10; }
