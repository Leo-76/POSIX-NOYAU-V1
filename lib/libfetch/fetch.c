/* client HTTP/1.0 minimal */
#include <libc.h>
#include <netdb.h>
#include <sys/socket.h>
#include <fetch.h>

static int echec(struct fetch *f, const char *quoi)
{
    strlcpy(f->erreur, quoi, sizeof f->erreur);
    fetch_ferme(f);
    return -1;
}

static int connecte(const char *hote, const char *port)
{
    struct addrinfo h = { 0 }, *r, *a;
    h.ai_socktype = SOCK_STREAM;
    if (getaddrinfo(hote, port, &h, &r)) return -1;
    int fd = -1;
    for (a = r; a && fd < 0; a = a->ai_next) {
        fd = socket(a->ai_family, a->ai_socktype, a->ai_protocol);
        if (fd >= 0 && connect(fd, a->ai_addr, a->ai_addrlen)) { close(fd); fd = -1; }
    }
    freeaddrinfo(r);
    return fd;
}

long fetch_lit(struct fetch *f, void *t, unsigned long n)
{
    if (f->debut < f->fin) {                /* ce qui suivait les en-tetes */
        unsigned long k = f->fin - f->debut < n ? f->fin - f->debut : n;
        memcpy(t, f->tampon + f->debut, k);
        f->debut += k;
        return k;
    }
    return read(f->fd, t, n);
}

static int ligne(struct fetch *f, char *l, size_t n)
{
    size_t k = 0;
    char c;
    while (fetch_lit(f, &c, 1) == 1) {
        if (c == '\n') { l[k] = 0; return 0; }
        if (c != '\r' && k + 1 < n) l[k++] = c;
        if (f->debut >= f->fin) {
            ssize_t r = read(f->fd, f->tampon, sizeof f->tampon);
            f->debut = 0;
            f->fin = r > 0 ? r : 0;
        }
    }
    return -1;
}

void fetch_ferme(struct fetch *f)
{
    if (f->fd >= 0) close(f->fd);
    f->fd = -1;
}

int fetch_ouvre(struct fetch *f, const char *url)
{
    char u[1024], suivant[1024];
    strlcpy(u, url, sizeof u);
    memset(f, 0, sizeof *f);
    f->fd = -1;
    for (int saut = 0; saut <= 5; saut++) {
        if (strncmp(u, "http://", 7)) return echec(f, "seul http:// est pris en charge");
        char hote[256], port[8] = "80", *chemin = strchr(u + 7, '/');
        size_t n = chemin ? (size_t)(chemin - u - 7) : strlen(u + 7);
        if (!n || n >= sizeof hote || strpbrk(u, " \r\n")) return echec(f, "adresse mal formee");
        memcpy(hote, u + 7, n);
        hote[n] = 0;
        char *p = strrchr(hote, ':');
        if (p) { *p++ = 0; strlcpy(port, p, sizeof port); }
        f->debut = f->fin = 0;
        if ((f->fd = connecte(hote, port)) < 0) return echec(f, "connexion impossible");
        char demande[1536];
        int l = snprintf(demande, sizeof demande, "GET %s HTTP/1.0\r\nHost: %s\r\nUser-Agent: fetch\r\nConnection: close\r\n\r\n",
                         chemin ? chemin : "/", hote);
        if (write(f->fd, demande, l) != l) return echec(f, "envoi impossible");
        char t[1024];
        if (ligne(f, t, sizeof t) || strncmp(t, "HTTP/", 5) || !strchr(t, ' ')) return echec(f, "reponse sans statut");
        f->code = atoi(strchr(t, ' ') + 1);
        f->taille = -1;
        *suivant = 0;
        for (;;) {
            if (ligne(f, t, sizeof t)) return echec(f, "en-tetes coupes");
            if (!*t) break;
            if (!strncasecmp(t, "Content-Length:", 15)) f->taille = atol(t + 15);
            if (!strncasecmp(t, "Location:", 9)) strlcpy(suivant, t + 9 + strspn(t + 9, " "), sizeof suivant);
        }
        if (f->code == 200) return 0;
        if ((f->code == 301 || f->code == 302 || f->code == 303 || f->code == 307) && *suivant) {
            fetch_ferme(f);
            if (*suivant == '/') snprintf(u, sizeof u, "http://%s:%s%s", hote, port, suivant);
            else strlcpy(u, suivant, sizeof u);
            continue;
        }
        snprintf(t, sizeof t, "statut HTTP %d", f->code);
        return echec(f, t);
    }
    return echec(f, "trop de redirections");
}
