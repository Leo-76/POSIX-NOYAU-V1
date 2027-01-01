# son HD Audio (sys/dev/son_hda) : ce que QEMU joue est enregistre dans un fichier
_ondes, _monw = tempfile.mktemp(), tempfile.mktemp()
_hda = Machine(iso, ["-audiodev", "wav,id=h,path=" + _ondes, "-device", "intel-hda", "-device", "hda-output,audiodev=h",
                     "-monitor", "unix:%s,server,nowait" % _monw])
verifie("HD Audio : la machine demarre", _hda.demarre(60))
_sortie, _code = _hda.lance("ls -l /dev/son")
verifie("HD Audio : /dev/son est la", _code == 0 and "/dev/son" in _sortie, _sortie)
_sortie, _code = _hda.lance("bip 1000 500 && bip 500 200 && echo joue", 60)
verifie("HD Audio : deux sons joues", _code == 0 and "joue" in _sortie, "%d %s" % (_code, _sortie))
# le fichier n'est complet que si QEMU quitte de lui-meme
with socket.socket(socket.AF_UNIX) as _s:
    _s.connect(_monw)
    _s.sendall(b"quit\n")
    time.sleep(2)
_hda.arrete()
_pcm = open(_ondes, "rb").read()[44:]
_forts = sum(abs(v) > 4000 for v in struct.unpack("<%dh" % (len(_pcm) // 2), _pcm[:len(_pcm) // 2 * 2]))
verifie("HD Audio : le son arrive a la carte", _forts > 20000, "%d echantillons forts sur %d" % (_forts, len(_pcm) // 2))
os.unlink(_ondes)
