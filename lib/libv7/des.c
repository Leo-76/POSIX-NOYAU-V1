/* DES et l'ancien hachage des mots de passe : la cle chiffre vingt-cinq fois un bloc nul, et le sel
   echange des colonnes de l'expansion. */
#include <v7.h>

static const unsigned char IP[64] = {
    58,50,42,34,26,18,10,2, 60,52,44,36,28,20,12,4, 62,54,46,38,30,22,14,6, 64,56,48,40,32,24,16,8,
    57,49,41,33,25,17,9,1, 59,51,43,35,27,19,11,3, 61,53,45,37,29,21,13,5, 63,55,47,39,31,23,15,7 };
static const unsigned char E[48] = {
    32,1,2,3,4,5, 4,5,6,7,8,9, 8,9,10,11,12,13, 12,13,14,15,16,17,
    16,17,18,19,20,21, 20,21,22,23,24,25, 24,25,26,27,28,29, 28,29,30,31,32,1 };
static const unsigned char P[32] = {
    16,7,20,21, 29,12,28,17, 1,15,23,26, 5,18,31,10, 2,8,24,14, 32,27,3,9, 19,13,30,6, 22,11,4,25 };
static const unsigned char PC1[56] = {
    57,49,41,33,25,17,9, 1,58,50,42,34,26,18, 10,2,59,51,43,35,27, 19,11,3,60,52,44,36,
    63,55,47,39,31,23,15, 7,62,54,46,38,30,22, 14,6,61,53,45,37,29, 21,13,5,28,20,12,4 };
static const unsigned char PC2[48] = {
    14,17,11,24,1,5, 3,28,15,6,21,10, 23,19,12,4,26,8, 16,7,27,20,13,2,
    41,52,31,37,47,55, 30,40,51,45,33,48, 44,49,39,56,34,53, 46,42,50,36,29,32 };
static const unsigned char DECALAGES[16] = { 1,1,2,2,2,2,2,2,1,2,2,2,2,2,2,1 };
static const unsigned char S[8][64] = {
    { 14,4,13,1,2,15,11,8,3,10,6,12,5,9,0,7, 0,15,7,4,14,2,13,1,10,6,12,11,9,5,3,8,
      4,1,14,8,13,6,2,11,15,12,9,7,3,10,5,0, 15,12,8,2,4,9,1,7,5,11,3,14,10,0,6,13 },
    { 15,1,8,14,6,11,3,4,9,7,2,13,12,0,5,10, 3,13,4,7,15,2,8,14,12,0,1,10,6,9,11,5,
      0,14,7,11,10,4,13,1,5,8,12,6,9,3,2,15, 13,8,10,1,3,15,4,2,11,6,7,12,0,5,14,9 },
    { 10,0,9,14,6,3,15,5,1,13,12,7,11,4,2,8, 13,7,0,9,3,4,6,10,2,8,5,14,12,11,15,1,
      13,6,4,9,8,15,3,0,11,1,2,12,5,10,14,7, 1,10,13,0,6,9,8,7,4,15,14,3,11,5,2,12 },
    { 7,13,14,3,0,6,9,10,1,2,8,5,11,12,4,15, 13,8,11,5,6,15,0,3,4,7,2,12,1,10,14,9,
      10,6,9,0,12,11,7,13,15,1,3,14,5,2,8,4, 3,15,0,6,10,1,13,8,9,4,5,11,12,7,2,14 },
    { 2,12,4,1,7,10,11,6,8,5,3,15,13,0,14,9, 14,11,2,12,4,7,13,1,5,0,15,10,3,9,8,6,
      4,2,1,11,10,13,7,8,15,9,12,5,6,3,0,14, 11,8,12,7,1,14,2,13,6,15,0,9,10,4,5,3 },
    { 12,1,10,15,9,2,6,8,0,13,3,4,14,7,5,11, 10,15,4,2,7,12,9,5,6,1,13,14,0,11,3,8,
      9,14,15,5,2,8,12,3,7,0,4,10,1,13,11,6, 4,3,2,12,9,5,15,10,11,14,1,7,6,0,8,13 },
    { 4,11,2,14,15,0,8,13,3,12,9,7,5,10,6,1, 13,0,11,7,4,9,1,10,14,3,5,12,2,15,8,6,
      1,4,11,13,12,3,7,14,10,15,6,8,0,5,9,2, 6,11,13,8,1,4,10,7,9,5,0,15,14,2,3,12 },
    { 13,2,8,4,6,15,11,1,10,9,3,14,5,0,12,7, 1,15,13,8,10,3,7,4,12,5,6,11,0,14,9,2,
      7,11,4,1,9,12,14,2,0,6,10,13,15,3,5,8, 2,1,14,7,4,10,8,13,15,12,9,0,3,5,6,11 } };

static unsigned char cles[16][48], expansion[48];

/* un bit par octet, comme l'interface de setkey et encrypt */
void setkey(const char bits[64])
{
    unsigned char cd[56];
    for (int i = 0; i < 56; i++) cd[i] = bits[PC1[i] - 1] & 1;
    for (int t = 0; t < 16; t++) {
        for (int k = 0; k < DECALAGES[t]; k++) {
            unsigned char c = cd[0], d = cd[28];
            memmove(cd, cd + 1, 27); memmove(cd + 28, cd + 29, 27);
            cd[27] = c; cd[55] = d;
        }
        for (int i = 0; i < 48; i++) cles[t][i] = cd[PC2[i] - 1];
    }
    memcpy(expansion, E, sizeof expansion);
}

static void chiffre(char bloc[64], int dechiffre)
{
    unsigned char lr[64], f[32];
    for (int i = 0; i < 64; i++) lr[i] = bloc[IP[i] - 1] & 1;
    for (int t = 0; t < 16; t++) {
        const unsigned char *k = cles[dechiffre ? 15 - t : t];
        for (int s = 0; s < 8; s++) {
            int b[6];
            for (int j = 0; j < 6; j++) b[j] = lr[32 + expansion[s * 6 + j] - 1] ^ k[s * 6 + j];
            int v = S[s][(b[0] << 5) | (b[5] << 4) | (b[1] << 3) | (b[2] << 2) | (b[3] << 1) | b[4]];
            for (int j = 0; j < 4; j++) f[s * 4 + j] = v >> (3 - j) & 1;
        }
        for (int i = 0; i < 32; i++) {
            unsigned char g = lr[32 + i];
            lr[32 + i] = lr[i] ^ f[P[i] - 1];
            lr[i] = g;
        }
    }
    /* permutation finale : l'inverse de IP, apres l'echange des moities */
    for (int i = 0; i < 64; i++) bloc[IP[i] - 1] = lr[(i + 32) % 64];
}

void encrypt(char bits[64], int dechiffre) { chiffre(bits, dechiffre); }

char *crypt(const char *cle, const char *sel)
{
    static char rendu[14];
    char bloc[64] = { 0 };
    for (int i = 0; i < 8; i++) {
        unsigned char c = *cle ? *cle++ : 0;
        for (int j = 0; j < 7; j++) bloc[i * 8 + j] = c >> (6 - j) & 1;
    }
    setkey(bloc);
    memset(bloc, 0, sizeof bloc);
    int valeur[2];
    for (int i = 0; i < 2; i++) {
        int c = sel[i] ? (unsigned char)sel[i] : '.';
        rendu[i] = c;
        if (c > 'Z') c -= 6;
        if (c > '9') c -= 7;
        valeur[i] = (c - '.') & 63;
        if (!sel[i]) break;
    }
    for (int i = 0; i < 2; i++)
        for (int j = 0; j < 6; j++)
            if (valeur[i] >> j & 1) {
                unsigned char t = expansion[6 * i + j];
                expansion[6 * i + j] = expansion[6 * i + j + 24];
                expansion[6 * i + j + 24] = t;
            }
    for (int i = 0; i < 25; i++) chiffre(bloc, 0);
    for (int i = 0; i < 11; i++) {
        int c = 0;
        for (int j = 0; j < 6; j++) { int k = 6 * i + j; c = c << 1 | (k < 64 ? bloc[k] : 0); }
        c += '.';
        if (c > '9') c += 7;
        if (c > 'Z') c += 6;
        rendu[2 + i] = c;
    }
    rendu[13] = 0;
    return rendu;
}
