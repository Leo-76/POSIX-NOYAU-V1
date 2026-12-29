/* md5sum [-c liste] [fichier...] : empreinte MD5 (controle d'integrite, pas de securite) */
#include <libc.h>
#include <md5.h>

#define md5_debut MD5Init
#define md5_ajoute MD5Update
#define md5_fin(s, r) MD5Final((r), (s))
#define ALGO md5
#define TAILLE 16
#include "../../../usr.bin/somme.h"
