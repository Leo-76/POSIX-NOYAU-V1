/* essais des bibliotheques libcodec, libjson, libini et libv7, dans le noyau */
#include <libc.h>
#include <codec.h>
#include <ini.h>
#include <json.h>
#include <v7.h>
#include <mp.h>
#include <dbm.h>
#include <setjmp.h>
#include <sys/ioctl.h>

static int total, bons;
static void v(const char *nom, int ok)
{
    total++;
    bons += ok;
    if (!ok) printf("ECHEC %s\n", nom);
}

static void codages(void)
{
    static const char *const clair[] = { "", "f", "fo", "foo", "foob", "fooba", "foobar" };
    static const char *const code[] = { "", "Zg==", "Zm8=", "Zm9v", "Zm9vYg==", "Zm9vYmE=", "Zm9vYmFy" };
    char t[64], s[64];
    for (int i = 0; i < 7; i++) {
        size_t n = strlen(clair[i]);
        v("base64_code", base64_code(clair[i], n, t) == strlen(code[i]) && !strcmp(t, code[i]));
        v("base64_decode", base64_decode(code[i], strlen(code[i]), s) == (long)n && !memcmp(s, clair[i], n));
    }
    v("base64 : longueur", base64_decode("Zm9", 3, s) == -1);
    v("base64 : caractere", base64_decode("Zm!v", 4, s) == -1);
    v("base64 : bourrage au milieu", base64_decode("Zg==Zg==", 8, s) == -1);
    v("base64 : bits caches", base64_decode("Zh==", 4, s) == -1);
    unsigned char octets[256], retour[256];
    static char long_[HEXA_PLACE(256)];
    for (int i = 0; i < 256; i++) octets[i] = (unsigned char)i;
    v("base64 : 256 octets", base64_decode(long_, base64_code(octets, 256, long_), retour) == 256 && !memcmp(octets, retour, 256));
    v("hexa_code", hexa_code("\x00\x7f\xff", 3, t) == 6 && !strcmp(t, "007fff"));
    v("hexa : aller et retour", hexa_decode(long_, hexa_code(octets, 256, long_), retour) == 256 && !memcmp(octets, retour, 256));
    v("hexa : majuscules", hexa_decode("4AfF", 4, s) == 2 && s[0] == 0x4a && (unsigned char)s[1] == 0xff);
    v("hexa : incorrect", hexa_decode("0g", 2, s) == -1 && hexa_decode("0", 1, s) == -1);
    v("crc32 : valeur de controle", crc32_ajoute(0, "123456789", 9) == 0xCBF43926u);
    v("crc32 : en deux fois", crc32_ajoute(crc32_ajoute(0, "1234", 4), "56789", 5) == 0xCBF43926u);
}

static int incorrect(const char *t)
{
    size_t ou;
    struct json *j = json_analyse(t, &ou);
    json_libere(j);
    return !j;
}

static void essais_json(void)
{
    size_t ou = 0;
    struct json *j = json_analyse(" {\"a\": {\"b\": [1, -2.5e3, true, null]}, \"s\": \"x\\ny\\u00e9\\ud83d\\ude00\"} ", &ou);
    v("json : analyse", j != NULL);
    const struct json *e = json_cherche(j, "a.b.1");
    v("json : nombre tel qu'ecrit", e && e->genre == JSON_NOMBRE && !strcmp(e->texte, "-2.5e3"));
    e = json_cherche(j, "a.b.2");
    v("json : booleen", e && e->genre == JSON_BOOLEEN && e->vrai);
    e = json_cherche(j, "a.b.3");
    v("json : nul", e && e->genre == JSON_NUL);
    e = json_cherche(j, "s");
    v("json : echappements en UTF-8", e && !strcmp(e->texte, "x\ny\xc3\xa9\xf0\x9f\x98\x80"));
    v("json : chemin absent", !json_cherche(j, "a.c") && !json_cherche(j, "a.b.9") && !json_cherche(j, "a.b.x") && !json_cherche(j, "s.t"));
    char *texte = NULL;
    size_t n = 0;
    FILE *f = open_memstream(&texte, &n);
    json_ecrit(json_cherche(j, "a"), f, 0);
    fclose(f);
    v("json : ecriture", texte && !strcmp(texte, "{\"b\":[1,-2.5e3,true,null]}"));
    free(texte);
    json_libere(j);
    v("json : refus", incorrect("") && incorrect("[1,]") && incorrect("{\"a\" 1}") && incorrect("{a:1}") && incorrect("01")
      && incorrect("\"abc") && incorrect("[1] 2") && incorrect("\"\\x\"") && incorrect("\"\\ud800\"") && incorrect("1.") && incorrect("tru"));
    static char profond[2 * JSON_PROFONDEUR + 3];
    memset(profond, '[', JSON_PROFONDEUR); memset(profond + JSON_PROFONDEUR, ']', JSON_PROFONDEUR);
    v("json : profondeur permise", !incorrect(profond));
    memset(profond, '[', JSON_PROFONDEUR + 1); memset(profond + JSON_PROFONDEUR + 1, ']', JSON_PROFONDEUR + 1);
    v("json : trop profond", incorrect(profond));
    v("json : position de la faute", !json_analyse("[1, x]", &ou) && ou == 4);
}

static void essais_ini(void)
{
    const char *chemin = "/tmp/essai.ini";
    char val[32];
    FILE *f = fopen(chemin, "w");
    fputs("# commentaire\n nom = un deux \n[reseau]\n; autre\nport=80\nport = 8080\nvide=\n", f);
    fclose(f);
    v("ini : hors section", !ini_cherche(chemin, "", "nom", val, sizeof val) && !strcmp(val, "un deux"));
    v("ini : la derniere valeur", !ini_cherche(chemin, "reseau", "port", val, sizeof val) && !strcmp(val, "8080"));
    v("ini : valeur vide", !ini_cherche(chemin, "reseau", "vide", val, sizeof val) && !*val);
    v("ini : absent", ini_cherche(chemin, "reseau", "nom", val, sizeof val) == 1);
    f = fopen(chemin, "w"); fputs("a=1\nsans egal\n", f); fclose(f);
    v("ini : ligne incorrecte", ini_cherche(chemin, "", "a", val, sizeof val) == -1);
    unlink(chemin);
    v("ini : fichier absent", ini_cherche(chemin, "", "a", val, sizeof val) == -1);
}

static int vaut(MINT *a, const char *s)
{
    char *t = mtos(a);
    int ok = !strcmp(t, s);
    free(t);
    return ok;
}
static void essais_v7(void)
{
    /* references obtenues avec le crypt() de la machine qui construit */
    v("crypt 1", !strcmp(crypt("password", "ab"), "abJnggxhB/yWI"));
    v("crypt 2", !strcmp(crypt("secret", "Zz"), "ZzU3r240Q6iws"));
    int point, neg;
    v("ecvt", !strcmp(ecvt(-3.14159, 4, &point, &neg), "3142") && point == 1 && neg);
    v("fcvt", !strcmp(fcvt(12.345678, 2, &point, &neg), "1235") && point == 2 && !neg);
    char t[64];
    v("gcvt", !strcmp(gcvt(0.5, 3, t), "0.5"));
    long l[2] = { 0x123456, -2 }, r[2];
    char trois[6];
    ltol3(trois, l, 2);
    l3tol(r, trois, 2);
    v("l3tol et ltol3", r[0] == 0x123456 && r[1] == 0xfffffe);
    FILE *f = fopen("/tmp/mot", "w");
    putw(-12345, f);
    fclose(f);
    f = fopen("/tmp/mot", "r");
    v("putw et getw", getw(f) == -12345 && getw(f) == EOF);
    fclose(f);
    v("index et rindex", index("abcb", 'b')[1] == 'c' && !rindex("abcb", 'b')[1]);
    struct timeb tb;
    v("ftime", !ftime(&tb) && tb.time > 0 && tb.millitm < 1000);

    MINT *a = stom("123456789012345678901234567890"), *b = stom("-987654321"), *c = itom(0), *q = itom(0), *reste = itom(0);
    madd(a, b, c);
    v("mp : somme", vaut(c, "123456789012345678900246913569"));
    mult(a, b, c);
    v("mp : produit", vaut(c, "-121932631124828532112482853211126352690"));
    mdiv(c, b, q, reste);
    v("mp : quotient", !mcmp(q, a) && vaut(reste, "0"));
    mdiv(a, b, q, reste);
    mult(q, b, c);
    madd(c, reste, c);
    v("mp : division avec reste", !mcmp(c, a));
    MINT *deux = itom(2), *cent = itom(100), *m = itom(1000007);
    rpow(deux, 100, c);
    v("mp : puissance", vaut(c, "1267650600228229401496703205376"));
    msqrt(c, q, reste);
    v("mp : racine", vaut(q, "1125899906842624") && vaut(reste, "0"));
    mpow(deux, cent, m, c);
    MINT *d = itom(0);
    rpow(deux, 100, d);
    mdiv(d, m, q, reste);
    v("mp : puissance modulaire", !mcmp(c, reste));
    MINT *x = itom(462), *y = itom(1071);
    gcd(x, y, c);
    v("mp : pgcd", vaut(c, "21"));

    v("dbm : ouverture", !dbminit("/tmp/essaidbm"));
    datum cle = { "nom", 3 }, val = { "valeur", 6 };
    v("dbm : range", !store(cle, val));
    datum lu = fetch(cle);
    v("dbm : relit", lu.dsize == 6 && !memcmp(lu.dptr, "valeur", 6));
    v("dbm : premiere cle", firstkey().dsize == 3);
    v("dbm : efface", !delete(cle) && !fetch(cle).dptr);
    dbmclose();
}
static int saute(void)
{
    static jmp_buf ici;
    int r = _setjmp(ici);
    if (!r) _longjmp(ici, 7);
    return r;
}
static void essais_posix(void)
{
    v("toascii", toascii(0xc1) == 0x41 && _toupper('q') == 'Q' && _tolower('Q') == 'q');
    v("_setjmp", saute() == 7);
    char *t = tempnam("/tmp", "essai");
    v("tempnam", t && !strncmp(t, "/tmp/essai", 10) && access(t, F_OK));
    free(t);
    struct sigaction a;
    v("siginterrupt", !siginterrupt(SIGUSR1, 0) && !sigaction(SIGUSR1, NULL, &a) && (a.sa_flags & SA_RESTART));
    v("siginterrupt oui", !siginterrupt(SIGUSR1, 1) && !sigaction(SIGUSR1, NULL, &a) && !(a.sa_flags & SA_RESTART));
    int fd = open("/dev/null", O_RDONLY);
    errno = 0;
    v("ioctl", ioctl(fd, 0x9999, 0) == -1 && errno);
    close(fd);
}
int main(void)
{
    essais_posix();
    codages();
    essais_json();
    essais_ini();
    essais_v7();
    printf("bibliotheques : %d/%d\n", bons, total);
    return bons != total;
}
