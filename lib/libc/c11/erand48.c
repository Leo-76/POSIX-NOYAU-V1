/* la famille drand48 : congruence sur 48 bits, constantes fixees par la norme */
static unsigned short x48[3] = { 0x330e, 0xabcd, 0x1234 }, a48[3] = { 0xe66d, 0xdeec, 0x0005 }, c48 = 0xb;
static unsigned long joint(const unsigned short v[3]) { return v[0] | (unsigned long)v[1] << 16 | (unsigned long)v[2] << 32; }
static unsigned long pas48(unsigned short x[3])
{
    unsigned long r = (joint(x) * joint(a48) + c48) & 0xffffffffffffUL;
    x[0] = r; x[1] = r >> 16; x[2] = r >> 32;
    return r;
}
double erand48(unsigned short x[3]) { return (double)pas48(x) / 281474976710656.0; }
