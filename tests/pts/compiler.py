# usage : make && python3 tests/pts/compiler.py chemin/posixtestsuite-1.5.2
import subprocess, os, re, glob, collections, concurrent.futures as cf, json, sys
R=os.path.dirname(os.path.dirname(os.path.dirname(os.path.abspath(__file__)))); T=os.path.abspath(sys.argv[1]); P=R+'/build'; O=P+'/pts'
os.makedirs(O,exist_ok=True)
CF='-std=gnu11 -Os -ffreestanding -nostdinc -fno-pic -fno-pie -fno-stack-protector -mno-red-zone -fno-asynchronous-unwind-tables -fcf-protection=none -mcmodel=small -ffunction-sections -fno-tree-loop-distribute-patterns -w -Werror=implicit-function-declaration -Werror=int-conversion -Werror=incompatible-pointer-types'.split()
inc=['-I'+R+'/include','-I'+T+'/include']
def un(f):
    nom=os.path.relpath(f,T+'/conformance/interfaces')[:-2]; base=O+'/'+nom.replace('/','__')
    c=subprocess.run(['x86_64-elf-gcc',*CF,*inc,'-c',f,'-o',base+'.o'],capture_output=True,text=True,errors='replace',env={**os.environ,'LC_ALL':'C'})
    if c.returncode:
        m=re.search(r'(?:fatal )?error: (.*)',c.stderr); return nom,'compilation',m.group(1) if m else c.stderr[:100]
    l=subprocess.run(['x86_64-elf-ld','-static','-s','--gc-sections','-z','max-page-size=0x1000','-T',R+'/lib/libc/user.ld','-o',base,R+'/build/u/crt0.o',base+'.o',R+'/build/u/base.o',R+'/build/u/flux.o',R+'/build/u/complements.o',R+'/build/u/fils.o',R+'/build/u/synchro.o',R+'/build/u/regex.o',R+'/build/u/spawn.o',R+'/build/u/divers.o',R+'/build/u/larges.o',R+'/build/u/messages.o',R+'/build/u/relatifs.o',R+'/build/u/nombres.o',R+'/build/u/terminfo.o',R+'/build/u/curses.o',R+'/build/u/reseau.o',R+'/build/u/courantes.o',R+'/build/u/libm.o',R+'/build/u/libm_env.o',R+'/build/u/libm_complexe.o',R+'/build/u/setjmp.o'],capture_output=True,text=True,env={**os.environ,'LC_ALL':'C'})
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
