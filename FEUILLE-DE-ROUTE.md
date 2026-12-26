# Feuille de route

Objectif : un vrai noyau de type UNIX, conforme autant que possible à POSIX, sur x86_64.

| n° | étape | état au 25/12/2026 |
|---|---|---|
| 1 | Mesure avec posixtestsuite | faite |
| 2 | Bibliothèque C et en-têtes | faite en partie : ni flottants ni `math.h` |
| 3 | Signaux, minuteurs, select, ordonnancement | faite, quelques échecs restent |
| 4 | Shell | fait (`getopts`, `alias`, Ctrl-R ajoutés à l'étape 8) |
| 5 | Mémoire partagée (`mmap`, `shm_open`) puis threads (`pthread.h`) | faite : posixtestsuite 1 093 PASS sur 1 242 construits (646 sur 741 avant) |
| 6 | Sémaphores, files de messages, `aio` | faite : 1 395 PASS sur 1 634 construits, 75 FAIL, aucune réussite de l'étape 5 perdue |
| 7 | Disque : pilote et système de fichiers persistant | faite sous QEMU : pilote IDE, `/disque` persistant, `tests/disque.py` 6/6 |
| 8 | Commandes et fonctions de shell manquantes, nouvelle mesure | faite : commandes ajoutées ; 1 399 PASS sur 1 634 construits, 69 FAIL, 48 non résolus, 3 délais (relance après `fchmod`/`spawn.h` : 1 398, `pthread_cond_init/1-3` étant intermittent, 2 réussites sur 5 essais isolés) |
| — | Ajout demandé : `fchmod` et `spawn.h` (`posix_spawn`) | faite ; essais maison (posixtestsuite 1.5.2 ne les couvre pas) ; `posix_trace_*` non fait |
| 9 | Modernisation : réseau, plusieurs processeurs, UEFI | proposition ci-dessous, rien de commencé |

## Étape 9 : proposition

Ordre proposé, du plus utile au plus risqué. Rien de ceci n'est commencé.

1. **Bases manquantes d'abord** : SSE/x87 (puis `%f` et `math.h`), liens symboliques, `poll`, copie à
   l'écriture pour `fork`. Ce sont des manques POSIX plus gênants que la modernisation.
2. **UEFI** : démarrage par GRUB en UEFI (ISO hybride), avec Multiboot2 et un affichage sur tampon graphique
   à la place du texte VGA. Peu de changements dans le cœur du noyau, et nécessaire pour les PC récents.
3. **Réseau** : virtio-net sous QEMU, puis ARP, IPv4, ICMP, UDP, TCP et les sockets POSIX (avec `AF_UNIX`
   en premier, qui ne demande aucun pilote).
4. **Plusieurs processeurs** : APIC, démarrage des autres cœurs, verrous. En dernier : le noyau suppose
   partout qu'un seul processeur l'exécute et n'est pas préemptible ; un verrou global d'abord, puis des
   verrous plus fins.
