# lot 15 : f77 et ratfor
def _f77(nom, source):
    _ecrit("/tmp/%s" % nom, source)
    essai("f77 : compile %s" % nom, "cd /tmp && f77 -o %s.x %s; r=$?; cd /; test $r = 0" % (nom.split(".")[0], nom), delai=90)


_f77("prem.f", """      program premiers
      integer n, d, c
      logical ok
      c = 0
      do 20 n = 2, 100
         ok = .true.
         do 10 d = 2, n-1
            if (mod(n,d) .eq. 0) ok = .false.
   10    continue
         if (ok) c = c + 1
   20 continue
      print *, c, ": premiers sous 100"
      end""")
essai("f77 : boucles DO etiquetees et logique", "/tmp/prem.x", "25 : premiers sous 100")
_f77("mat.f", """      program mat
      parameter (n = 3)
      real a(n,n), t
      integer v(0:4), i, j
      data v / 5*7 /
      do i = 1, n
        do j = 1, n
          a(i,j) = i*10 + j
        end do
      end do
      call somme(a, n, t)
      write(*,100) t, a(2,3), v(0) + v(4)
  100 format (1x, total=, f7.2, 2x, f5.1, i4)
      write(*,(3i4)) 1, 2, 3, 4
      end
      subroutine somme(a, n, t)
      integer n
      real a(n,n), t
      t = 0.
      do i = 1, n
        do j = 1, n
          t = t + a(i,j)
        end do
      end do
      return
      end""".replace("total=,", "\"total=\",").replace("(*,(3i4))", "(*,\"(3i4)\")"))
essai("f77 : tableaux, sous-programme, DATA et FORMAT", "/tmp/mat.x", "total= 198.00   23.0  14", "   1   2   3", "   4")
_f77("fonc.f", """      program fonc
      integer fact, k
      common /compte/ appels
      integer appels
      character*10 nom
      nom = "Ada"
      print *, fact(5), 2**10, 2.0**3, 7/2, 7/2.0
      x = sqrt(2.0)
      print *, max(3, 9, 4), abs(-2.5), int(x*100), nint(2.6)
      if (nom .eq. "Ada") print *, "salut ", nom
      k = 2
      goto (1, 2), k
    1 print *, "un"
    2 print *, "deux", appels
      if (k - 2) 3, 4, 3
    3 print *, "non"
    4 continue
      end
      integer function fact(n)
      integer n, i, appels
      common /compte/ appels
      appels = appels + 1
      fact = 1
      i = n
      do while (i .gt. 1)
        fact = fact * i
        i = i - 1
      enddo
      end""")
essai("f77 : fonctions, COMMON, CHARACTER, GOTO", "/tmp/fonc.x >/tmp/fonc.out; cat /tmp/fonc.out; grep -c un /tmp/fonc.out; grep -c non /tmp/fonc.out",
      " 120 1024 8. 3 3.5", " 9 2.5 141 3", "salut  Ada", "deux 1", code=1)
_f77("lire.f", """      program lire
      integer n
      real s, x
      read *, n
      s = 0
      do 1 i = 1, n
      read(*,*) x
    1 s = s + x
      print *, "moyenne", s / n
      end""")
essai("f77 : READ", "printf '3\\n1 2\\n6\\n' | /tmp/lire.x", "moyenne 3.")
_ecrit("/tmp/r.r", """# somme des impairs
program r
integer s
s = 0
for (i = 1; i <= 100; i = i + 1) {
    if (mod(i, 2) == 0)
        next
    else if (i > 9) break
    s = s + i
}
j = 0
while (j < 10 && s > 0) j = j + 3
repeat { j = j - 1 } until (j <= 10)
do k = 1, 3
    s = s + k
print *, s, j
end""")
essai("ratfor : traduit", "ratfor /tmp/r.r", "continue", "goto 90", ".le.")
essai("f77 : un fichier .r", "cd /tmp && f77 -o r.x r.r && ./r.x; cd /", " 31 10", delai=90)
_ecrit("/tmp/err.f", """      program err
      x = (1 + 2
      y = 1
      goto
      end""")
essai("f77 : les erreurs sont datees", "cd /tmp && f77 -o err.x err.f; echo code=$?; test ! -e err.x && echo rien; cd /", "err.f:2:", "err.f:4:", "code=1", "rien")
essai("f77 : -S", "cd /tmp && f77 -S -o p.s prem.f && grep -c globl p.s; cd /", "1")
essai("f77 : usage", "f77", "usage", code=2)
essai("ratfor : bloc non ferme", "echo 'if (a) {' | ratfor", "manquante", code=1)
