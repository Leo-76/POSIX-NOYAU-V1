# libexec

Programmes lances par d'autres programmes ou par des demons, et non par l'utilisateur. Construits dans
`build/libexec`, installes dans `/usr/libexec`. Le code est celui de V1 ; seuls les noms et le rangement
suivent FreeBSD.

- `getty` : ouvre un terminal et lance `login` ; lance par `init` selon `/etc/ttys`.
- `atrun` : execute une fois les travaux `at` echus (`cron` le fait aussi, avec le meme code, `atrun/travaux.h`).
- `fingerd` : repond aux demandes finger ; a lancer a la main (V1 n'a pas d'inetd).
- `mail.local` : depose un message dans `/var/mail` ; reserve a root.

`save-entropy` n'est pas fait : V1 n'a pas de `/dev/random` et aucun moyen de rendre au noyau un alea garde
d'un demarrage a l'autre ; un fichier sauvegarde ne servirait a rien.
