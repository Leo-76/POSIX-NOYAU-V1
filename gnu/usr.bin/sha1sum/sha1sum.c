/* sha1sum [-c liste] [fichier...] : empreinte SHA-1 (controle d'integrite, pas de securite) */
#include <libc.h>
#include <sha.h>

#define sha1_debut SHA1_Init
#define sha1_ajoute SHA1_Update
#define sha1_fin(s, r) SHA1_Final((r), (s))
#define ALGO sha1
#define TAILLE 20
#include "../../../usr.bin/somme.h"
