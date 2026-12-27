# usage : make && python3 tests/pts/compiler.py chemin/posixtestsuite-1.5.2
import subprocess, os, re, glob, collections, concurrent.futures as cf, json, sys
R=os.path.dirname(os.path.dirname(os.path.dirname(os.path.abspath(__file__)))); T=os.path.abspath(sys.argv[1]); P=R+'/build'; O=P+'/pts'
os.makedirs(O,exist_ok=True)
CF='-std=gnu11 -Os -ffreestanding -nostdinc -fno-pic -fno-pie -fno-stack-protector -mno-red-zone -fno-asynchronous-unwind-tables -fcf-protection=none -mcmodel=small -ffunction-sections -fno-tree-loop-distribute-patterns -w -Werror=implicit-function-declaration -Werror=int-conversion -Werror=incompatible-pointer-types'.split()
inc=['-I'+R+'/include','-I'+T+'/include']
# les objets de la bibliotheque, dans l'ordre de share/mk/bsd.own.mk
BIB=[R+'/build/u/%s.o'%x for x in 'crt0 base flux complements fils synchro regex spawn divers larges messages relatifs nombres terminfo curses reseau courantes c11 conversions systemv libm libm_env libm_complexe setjmp'.split()]
def un(f):
    nom=os.path.relpath(f,T+'/conformance/interfaces')[:-2]; base=O+'/'+nom.replace('/','__')
    c=subprocess.run(['x86_64-elf-gcc',*CF,*inc,'-c',f,'-o',base+'.o'],capture_output=True,text=True,errors='replace',env={**os.environ,'LC_ALL':'C'})
    if c.returncode:
        m=re.search(r'(?:fatal )?error: (.*)',c.stderr); return nom,'compilation',m.group(1) if m else c.stderr[:100]
    l=subprocess.run(['x86_64-elf-ld','-static','-s','--gc-sections','-z','max-page-size=0x1000','-T',R+'/lib/libc/user.ld','-o',base,R+'/build/u/crt0.o',base+'.o',*BIB[1:]],capture_output=True,text=True,env={**os.environ,'LC_ALL':'C'})
    os.remove(base+'.o')
    if l.returncode:
        s=re.findall(r"undefined reference to `(\w+)'",l.stderr); return nom,'liaison',' '.join(sorted(set(s))) or l.stderr[:100]
    return nom,'ok',base
fs=sorted(glob.glob(T+'/conformance/interfaces/*/[0-9]*-*.c'))
res=list(cf.ThreadPoolExecutor(8).map(un,fs))
json.dump(res,open(P+'/pts.json','w'))
c=collections.Counter(r[1] for r in res); print(len(res),dict(c))
h=collections.Counter(); s=collections.Counter()
for n,e,d in res:
    if e=='compilation': h[re.sub(r'\s+',' ',d)]+=1
    if e=='liaison': s.update(d.split())
print(h.most_common(15)); print(s.most_common(15))
