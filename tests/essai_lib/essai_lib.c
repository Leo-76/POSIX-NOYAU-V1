/* essais des bibliotheques libcodec, libjson et libini, dans le noyau */
#include <libc.h>
#include <codec.h>
#include <ini.h>
#include <json.h>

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

int main(void)
{
    codages();
    essais_json();
    essais_ini();
    printf("bibliotheques : %d/%d\n", bons, total);
    return bons != total;
}
