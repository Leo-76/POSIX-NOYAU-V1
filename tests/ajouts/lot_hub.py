# un concentrateur USB (sys/dev/usb.c) : clavier et souris branches derriere lui
_monh = tempfile.mktemp()
_hub = Machine(iso, ["-machine", "pc,i8042=off", "-device", "qemu-xhci,id=x", "-device", "usb-hub,bus=x.0,port=1",
                     "-device", "usb-kbd,bus=x.0,port=1.1", "-device", "usb-mouse,bus=x.0,port=1.2",
                     "-monitor", "unix:%s,server,nowait" % _monh])
verifie("USB : demarrage avec un concentrateur", _hub.demarre(60))
_sortie, _code = _hub.lance("cat /dev/usb")
verifie("USB : le concentrateur, son clavier et sa souris", "concentrateur" in _sortie and ".1 " in _sortie
        and "clavier" in _sortie and "souris" in _sortie, _sortie)
_sortie, _code = _hub.lance("cat /dev/souris >/dev/null & sleep 1; kill $!; echo lu")
verifie("USB : /dev/souris presente derriere le concentrateur", "lu" in _sortie, _sortie)
_hub.journal = b""
_hub.tape("read k; echo \"lu=[$k]\"\n")
time.sleep(0.5)
_s = socket.socket(socket.AF_UNIX)
_s.connect(_monh)
for _t in ["q", "w", "ret"]:
    _s.sendall(("sendkey %s\n" % _t).encode())
    time.sleep(0.3)
_s.close()
_hub.attend(b"lu=[az]", 10)
verifie("USB : les frappes du clavier passent par le concentrateur", b"lu=[az]" in _hub.journal, _hub.journal.decode("latin-1"))
_hub.arrete()
