#!/usr/bin/env python3
"""Essai de sshd avec le client ssh de l'hote.
Usage : construire avec make iso SSH_DIR=dossier, puis python3 tests/ssh.py dossier
(dossier : id_ed25519, authorized_keys, cle_hote ; hors du depot)."""
import hashlib, os, subprocess, sys, tempfile, time

racine = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
sys.path.insert(0, os.path.join(racine, "tools"))
from qemu_sh import Machine

dossier = sys.argv[1]
total = reussis = 0


def verifie(nom, bon, detail=""):
    global total, reussis
    total += 1
    reussis += bool(bon)
    print("OK   " if bon else "ECHEC", nom, flush=True)
    if not bon and detail:
        print("     ", repr(detail[-600:]))


def ssh(commande, cle=None, entree=b""):
    return subprocess.run(["ssh", "-p", "2299", "-i", cle or os.path.join(dossier, "id_ed25519"), "-o", "IdentitiesOnly=yes",
                           "-o", "StrictHostKeyChecking=no", "-o", "UserKnownHostsFile=/dev/null", "-o", "BatchMode=yes",
                           "-o", "ConnectTimeout=20", "root@127.0.0.1", commande], input=entree, capture_output=True, timeout=300)


# -cpu max : le processeur emule doit avoir RDRAND, sinon le noyau n'a pas encore d'alea au demarrage
machine = Machine(os.path.join(racine, "build/posix-noyau.iso"),
                  ["-cpu", "max", "-nic", "user,model=e1000,hostfwd=tcp:127.0.0.1:2299-:22"])
verifie("demarrage", machine.demarre(90))
time.sleep(4)
r = ssh("id; exit 7")
verifie("commande et code de retour", r.returncode == 7 and b"uid=0" in r.stdout, r.stdout + r.stderr)
donnees = os.urandom(3000000)
r = ssh("cat >/tmp/g; sha256sum /tmp/g", entree=donnees)
verifie("envoi de 3 Mo", r.stdout.split()[:1] == [hashlib.sha256(donnees).hexdigest().encode()], r.stdout + r.stderr)
r = ssh("cat /tmp/g")
verifie("retour de 3 Mo", r.stdout == donnees)
with tempfile.TemporaryDirectory() as t:
    autre = os.path.join(t, "k")
    subprocess.run(["ssh-keygen", "-q", "-t", "ed25519", "-N", "", "-f", autre], check=True)
    r = ssh("echo NON", cle=autre)
    verifie("une autre cle est refusee", r.returncode == 255 and b"NON" not in r.stdout, r.stderr)
machine.arrete()
print("ssh : %d/%d" % (reussis, total))
sys.exit(reussis != total)
