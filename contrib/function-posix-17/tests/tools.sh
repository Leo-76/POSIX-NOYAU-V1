#!/bin/bash
# Differential tests of bc, ed, make and m4 against the host tools.
root=$(cd "$(dirname "$0")/.." && pwd)
tmp=$(mktemp -d); trap 'rm -rf "$tmp"' EXIT
n=0; bad=0
export LC_ALL=C
same() { # name, reference command, our command
    local a b
    a=$(cd "$tmp" && rm -rf w && mkdir w && cd w && eval "$2" 2>/dev/null; echo "status=$?")
    b=$(cd "$tmp" && rm -rf w && mkdir w && cd w && eval "$3" 2>/dev/null; echo "status=$?")
    n=$((n+1))
    if [ "$a" != "$b" ]; then bad=$((bad+1)); printf 'FAIL %s\n--- ref:\n%s\n--- p17:\n%s\n' "$1" "$a" "$b" | head -30; fi
}
if command -v bc >/dev/null; then
    while IFS= read -r -d '@' p; do
        p=${p#$'\n'}; [ -n "${p//[$'\n ']/}" ] || continue
        printf '%s' "$p" > "$tmp/b"
        same "bc: $p" "bc -q < ../b" "$root/bin/bc < ../b"
        same "bc -l: $p" "bc -q -l < ../b" "$root/bin/bc -l < ../b"
    done <<'EOF'
2+3*4; (2+3)*4; 10/3; 10%3; 2^10; -5+2; 1.5*1.25; .1+.2; 100-100.00
@
scale=10; 1/7; 22/7; sqrt(2); 7%3; -7/2; 1.23456789*9.87654321; 2^-3; 1.5^3
@
x=5; x; x+=3; x; x*=x; x; x++; x; --x; y=x; y; a[3]=7; a[3]+a[0]; (x=9); length(123.45); scale(123.4500)
@
99999999999999999999*99999999999999999999; 2^200; 3^100/2^50
@
obase=16; 3054; -255; 10.5; obase=2; 5; 0.5; obase=100; 12345; obase=10; ibase=16; A1; 1F; ibase=A; 10
@
define f(x) { auto i, r
  r=1
  for (i=1; i<=x; i++) r*=i
  return (r)
}
f(5); f(20); f(0)
@
i=0; while (i<5) { i+=1; if (i==3) break; i }; "done
"; 3<4; 4<=3; 5!=5
@
define g(a[]) { a[0]=99; return(a[0]) }
b[0]=1; g(b[]); b[0]
@
EOF
    printf 'scale=20; e(1); e(-2); l(2); l(100); s(2); c(3); a(1); a(-0.5); j(0,1); j(2,3); sqrt(e(1))\n' > "$tmp/m"
    same "bc math library" "bc -q -l < ../m" "$root/bin/bc -l < ../m"
fi
if command -v ed >/dev/null; then
    while IFS= read -r -d '@' p; do
        p=${p#$'\n'}; [ -n "${p//[$'\n ']/}" ] || continue
        printf '%s' "$p" > "$tmp/e"
        same "ed: $p" "printf 'alpha\nbeta\ngamma\ndelta\nepsilon\n' > f; ed -s f < ../e; echo ===; cat f" "printf 'alpha\nbeta\ngamma\ndelta\nepsilon\n' > f; $root/bin/ed -s f < ../e; echo ===; cat f"
    done < "$root/tests/ed.cases"
fi
if command -v make >/dev/null; then
    mk() { # name, makefile text, make arguments
        printf '%b' "$2" > "$tmp/mk"
        same "make: $1" "cp ../mk Makefile; touch a.c b.c; env -u MAKEFLAGS -u MAKELEVEL -u MFLAGS make --no-builtin-variables $3" "cp ../mk Makefile; touch a.c b.c; env -u MAKEFLAGS $root/bin/make $3"
    }
    mk macros 'A = x\nB = $(A) y\nA = z\nC := $(B)\nA = w\nD += $(A)\nE ?= dflt\nL = a.c b.c\nall:\n\t@echo "$(B)|$(C)|${D}|$(E)|$(L:.c=.o)|$$HOME" | sed "s|$$HOME|H|"\n' ''
    mk cmdline 'X = file\nall: ; @echo $(X) $(Y)\n' 'X=cmd Y=why'
    mk deps 'all: out\nout: a.o b.o\n\t@echo link $@ $? ; touch $@\na.o: a.c\n\t@echo cc $< to $@; touch $@\nb.o: b.c ; @echo cc $?; touch $@\n' 'all; make -s -f Makefile all 2>/dev/null | grep -v date'
    mk suffix '.SUFFIXES:\n.SUFFIXES: .o .c\n.c.o:\n\t@echo compile $< into $@ for $*\n\t@touch $@\nall: a.o b.o\n\t@echo done $(?F)\n' ''
    mk vars 'dir/t: a.c b.c\n\t@mkdir -p $(@D); echo $(@F) $(@D) $(<F) $(?)\n' ''
    mk errors 'all: x y\nx:\n\t@false\ny:\n\t@echo y\n' ''
    mk keepgoing 'all: x y\nx:\n\t@false\ny:\n\t@echo y\n' '-k'
    mk ignore 'all:\n\t-@false\n\t@echo next\n' ''
    mk dryrun 'all:\n\t@echo one\n\techo two\n' '-n'
    mk silent 'all:\n\techo one\n' '-s'
    mk question 'out: a.c\n\ttouch out\n' '-q'
    mk phony '.PHONY: clean\nclean:\n\t@echo cleaning\n' 'clean clean'
    mk continuation 'L = one \\\n    two\nall:\n\t@echo $(L) \\\n\tthree\n' ''
    mk include 'all:\n\t@echo $(FROM)\ninclude inc.mk\n' '2>/dev/null; echo "FROM=included" > inc.mk; make -s'
    mk missing 'all: nothing.zz\n\t@echo no\n' ''
    mk dcolon 'all:: a.c\n\t@echo first\nall:: b.c\n\t@echo second\n' ''
    mk default '.DEFAULT:\n\t@echo default for $@\nall: ghost\n\t@echo after\n' ''
fi
if command -v m4 >/dev/null; then
    while IFS= read -r -d '@' p; do
        p=${p#$'\n'}; [ -n "${p//[$'\n ']/}" ] || continue
        printf '%s' "$p" > "$tmp/m4in"
        same "m4: $p" "m4 ../m4in" "$root/bin/m4 ../m4in"
    done < "$root/tests/m4.cases"
fi
echo "tools: $n comparisons, $bad failures"
[ "$bad" = 0 ]
