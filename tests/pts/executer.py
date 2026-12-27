# apres compiler.py ; execute les tests lies dans le noyau sous QEMU
import json, subprocess, os, re, time, shutil, glob, sys
I=os.path.dirname(os.path.abspath(__file__)); R=os.path.dirname(os.path.dirname(I)); B=R+'/build'; P=B; W=B+'/pts-run'; os.makedirs(W,exist_ok=True)
tests=[(n,d) for n,e,d in json.load(open(P+'/pts.json')) if e=='ok']
choix=sys.argv[1:]          # noms de tests : essai partiel, avec leur sortie ; exec.json n'est pas touche
if choix: tests=[(n,d) for n,d in tests if n in choix]
CF='-std=gnu11 -Os -ffreestanding -fno-pic -fno-pie -fno-stack-protector -mno-red-zone -fno-asynchronous-unwind-tables -fcf-protection=none -ffunction-sections -fno-tree-loop-distribute-patterns -mcmodel=small -w'.split()
def sh(*a): subprocess.run(a,check=True,cwd=R)
resultats={}; reste=list(range(len(tests))); tour=0
while reste and tour<25:
    tour+=1
    lot=reste[:300]      # le noyau n'a que 512 inodes
    open(W+'/n.c','w').write('const int nb_tests=%d;\n'%len(lot))
    for s,o in ((I+'/lanceur.c','l.o'),(W+'/n.c','n.o')): sh('x86_64-elf-gcc',*CF,'-I'+R+'/include','-c',s,'-o',W+'/'+o)
    sh('x86_64-elf-ld','-static','-s','--gc-sections','-z','max-page-size=0x1000','-T','lib/libc/user.ld','-o',W+'/init',B+'/u/crt0.o',W+'/l.o',W+'/n.o',B+'/u/base.o',B+'/u/flux.o',B+'/u/complements.o',B+'/u/fils.o',B+'/u/synchro.o',B+'/u/regex.o',B+'/u/spawn.o',B+'/u/divers.o',B+'/u/larges.o',B+'/u/messages.o',B+'/u/relatifs.o',B+'/u/nombres.o',B+'/u/terminfo.o',B+'/u/curses.o',B+'/u/reseau.o',B+'/u/courantes.o',B+'/u/libm.o',B+'/u/libm_env.o',B+'/u/libm_complexe.o',B+'/u/setjmp.o')
    progs=[('init',W+'/init'),('sh',B+'/bin/sh'),('boite',B+'/bin/boite')]+[('t%d'%k,tests[i][1]) for k,i in enumerate(lot)]
    s='.section .rodata\n'+''.join('.balign 16\nd_%s: .incbin "%s"\nf_%s:\nn_%s: .asciz "%s"\n'%(n,f,n,n,n) for n,f in progs)
    s+='.balign 8\n.global binaires\nbinaires:\n'+''.join('.quad n_%s, d_%s, f_%s\n'%(n,n,n) for n,f in progs)+'.quad 0,0,0\n'
    open(W+'/bin.S','w').write(s)
    sh('x86_64-elf-gcc','-c',W+'/bin.S','-o',W+'/bin.o')
    k=sorted((os.path.basename(x)[:-2] for x in glob.glob(B+'/k/*.o') if not x.endswith('binaires.o')),key=lambda x:x!='boot')
    sh('x86_64-elf-ld','-z','max-page-size=0x1000','-T','sys/amd64/linker.ld','-o',W+'/noyau64.elf',*[B+'/k/%s.o'%x for x in k],W+'/bin.o')
    sh('x86_64-elf-objcopy','-O','elf32-i386',W+'/noyau64.elf',W+'/noyau.elf')
    log=W+'/serie%d.log'%tour; open(log,'w').close()
    q=subprocess.Popen(['qemu-system-x86_64','-kernel',W+'/noyau.elf','-m','512','-display','none','-serial','file:'+log,'-no-reboot'],stdin=subprocess.DEVNULL)
    taille,depuis=0,time.time()
    while q.poll() is None:
        time.sleep(2); t=open(log,'rb').read()
        if len(t)!=taille: taille,depuis=len(t),time.time()
        if b'@@TOUT' in t or time.time()-depuis>60: break
    q.kill(); q.wait()
    t=open(log,encoding='utf-8',errors='replace').read()
    fins={int(a):b.strip() for a,b in re.findall(r'@@FIN (\d+) ([^\r\n]+)',t)}
    debuts=[int(a) for a in re.findall(r'@@DEBUT (\d+)',t)]
    for k,r in fins.items(): resultats[tests[lot[k]][0]]=r
    perdu=[k for k in debuts if k not in fins]
    for k in perdu: resultats[tests[lot[k]][0]]='noyau bloque ou arrete'
    vus=set(debuts)
    print('tour',tour,'finis',len(fins),'perdus',[tests[lot[k]][0] for k in perdu],t[-300:] if perdu else '')
    if not vus: print(t[-800:]); break
    reste=[i for k,i in enumerate(lot) if k not in vus]+reste[len(lot):]
if choix:
    for i in range(1,tour+1): print(open(W+'/serie%d.log'%i,errors='replace').read().split('@@DEBUT',1)[-1])
else: json.dump(resultats,open(P+'/exec.json','w'))
import collections
noms={'code 0':'PASS','code 1':'FAIL','code 2':'UNRESOLVED','code 4':'UNSUPPORTED','code 5':'UNTESTED'}
print(len(resultats),dict(collections.Counter(noms.get(r,r) for r in resultats.values())))
