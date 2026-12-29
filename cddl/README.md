# cddl

Chez FreeBSD, la place des composants sous licence CDDL (DTrace, ZFS). Ici seuls le nom et le rangement sont
repris : **le code de ce dossier est ecrit pour V1 et il est sous la licence du projet (MIT), pas sous
CDDL.** Rien n'y vient de FreeBSD, d'illumos ni d'OpenZFS.

- `usr.sbin/dtrace` : compte ou suit les appels systeme d'une commande ou d'un processus, par programme et
  par appel, avec des noms de sondes `syscall::appel:entry`. Ce n'est pas DTrace : pas de langage D, pas de
  compilateur de sondes, pas d'instrumentation du noyau ; le releve vient de `ktrace`.

Pas faits : ZFS (rien ici n'en tient lieu), `libdtrace`, les autres fournisseurs de sondes, `ctfconvert`
et les outils CTF.
