char *strerror(int e)
{
    static char *m[] = { "ok", "operation interdite", "fichier ou dossier inexistant", "processus inexistant", "appel interrompu",
        "erreur d'entree-sortie", "peripherique absent", "liste d'arguments trop longue", "format d'executable invalide",
        "descripteur invalide", "aucun processus fils", "ressource indisponible", "memoire insuffisante", "permission refusee",
        "adresse invalide" };
    if (e >= 0 && e < 15) return m[e];
    switch (e) {
    case ENODATA: return "attribut absent"; case EEXIST: return "existe deja"; case ENOTDIR: return "n'est pas un dossier"; case EISDIR: return "est un dossier";
    case ENOTSOCK: return "pas une prise"; case EADDRINUSE: return "adresse deja utilisee"; case EADDRNOTAVAIL: return "adresse indisponible";
    case ENETUNREACH: return "reseau inaccessible"; case ECONNRESET: return "connexion coupee par le correspondant"; case ECONNREFUSED: return "connexion refusee";
    case EISCONN: return "deja connectee"; case ENOTCONN: return "non connectee"; case EAFNOSUPPORT: return "famille d'adresses non geree";
    case EPROTOTYPE: return "type de prise inadapte"; case EPROTONOSUPPORT: return "protocole non gere"; case ENOPROTOOPT: return "option inconnue";
    case EDESTADDRREQ: return "destinataire manquant"; case EMSGSIZE: return "message trop long"; case EOPNOTSUPP: return "operation non geree";
    case EINVAL: return "argument invalide"; case ENOTEMPTY: return "dossier non vide"; case EPIPE: return "tube sans lecteur";
    case ENOSPC: return "plus de place"; case EFBIG: return "fichier trop grand"; case ENAMETOOLONG: return "nom trop long"; case ENOTTY: return "pas un terminal"; case ELOOP: return "trop de liens symboliques";
    }
    return "erreur";
}
