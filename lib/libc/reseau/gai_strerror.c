const char *gai_strerror(int e)
{
    switch (e) {
    case EAI_BADFLAGS: return "drapeaux incorrects"; case EAI_NONAME: return "nom ou service inconnu"; case EAI_AGAIN: return "reessayer plus tard";
    case EAI_FAIL: return "echec definitif"; case EAI_FAMILY: return "famille d'adresses non geree"; case EAI_SOCKTYPE: return "type de prise non gere";
    case EAI_SERVICE: return "service inconnu pour ce type de prise"; case EAI_MEMORY: return "memoire insuffisante"; case EAI_SYSTEM: return "erreur du systeme";
    case EAI_OVERFLOW: return "tampon trop petit";
    }
    return e ? "erreur inconnue" : "ok";
}
