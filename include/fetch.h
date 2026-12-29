/* libfetch (-l fetch) : lire une ressource HTTP sans chiffrement (pas de https). Interface propre a
   ce systeme. */
#ifndef FETCH_H
#define FETCH_H

struct fetch {
    int fd;                 /* le corps se lit avec fetch_lit */
    int code;               /* code HTTP */
    long taille;            /* Content-Length, ou -1 */
    char erreur[128];
    unsigned debut, fin;
    char tampon[2048];
};
/* ouvre http://hote[:port]/chemin, suit cinq redirections au plus ; 0 si le code est 200 */
int fetch_ouvre(struct fetch *, const char *url);
long fetch_lit(struct fetch *, void *, unsigned long);
void fetch_ferme(struct fetch *);
#endif
