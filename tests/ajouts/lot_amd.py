# pilote AMD (sys/dev/amd.c), absent sous QEMU ; head -c par blocs et dd skip=
essai("AMD : pas de capteurs sous QEMU", "ls /dev/temperature /dev/smbus 2>/dev/null; echo fin", "fin")
essai("head -c : un fichier", "echo abcdefgh >/tmp/h; head -c 3 /tmp/h; echo", "abc")
essai("head -c : plusieurs blocs", "head -c 10000 /bin/sh | wc -c", "10000")
essai("head -c : plus que le fichier", "head -c 100 /tmp/h | wc -c", "9")
essai("dd skip : un fichier", "dd if=/tmp/h bs=1 skip=4 count=2 2>/dev/null; echo", "ef")
essai("dd skip : un tube", "echo abcdefgh | dd bs=1 skip=4 count=2 2>/dev/null; echo", "ef")
