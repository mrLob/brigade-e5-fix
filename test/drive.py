# drive.py <list> <workers> <runs>: compares every function, skips the ones that hang; progress in full/res.<n>
import subprocess,os,sys,time,threading
D=os.path.dirname(os.path.abspath(__file__)); W='Z:'+D.replace('/','\\'); L,n,runs=sys.argv[1],int(sys.argv[2]),sys.argv[3]
wine=os.environ.get('WINE','wine')
env=dict(os.environ,WINEDEBUG='-all',WINEMSYNC='1',WINEESYNC='1')
os.makedirs(D+'/full',exist_ok=True); limit=time.time()+3000
def worker(w):
    res=open(D+'/full/res.%d'%w,'w'); start=0; tries=0
    while time.time()<limit:
        out='full/w%d_%d.out'%(w,start); path=D+'/'+out
        if os.path.exists(path): os.remove(path)
        p=subprocess.Popen(['nice','-n','10',wine,D+'/jt.exe',W+'\\E5copy.bin',W+'\\'+L,W+'\\'+out.replace('/','\\'),str(w),str(n),runs,'7f'],env=dict(env,JTFROM=str(start)),stdout=subprocess.PIPE,stderr=subprocess.DEVNULL)
        size=-1; t=time.time(); hung=False
        while True:
            try: p.wait(1); break
            except subprocess.TimeoutExpired: pass
            s=os.path.getsize(path) if os.path.exists(path) else 0
            if s!=size: size=s; t=time.time()
            if time.time()-t>(14 if size>0 else 40): hung=True; subprocess.run(['pkill','-9','-f','full.w%d_%d.out'%(w,start)]); break
        try: txt=open(path,errors='replace').read()
        except OSError: txt=''
        done=b'done' in (p.stdout.read() if not hung else b'')
        S=[l for l in txt.splitlines() if l.startswith('S ')]; res.write(''.join(l+'\n' for l in txt.splitlines() if l[:1] in 'FBNK'))
        if done: break
        F=sum(l.startswith('F ') for l in txt.splitlines())
        if S and len(S)>F: res.write('H %s\n'%S[-1].split()[1]); start+=len(S); tries=0
        else:
            tries+=1; start+=F
            if tries>3: res.write('E worker stopped at %d\n'%start); break
        res.flush()
    res.write('Z\n'); res.close()
th=[threading.Thread(target=worker,args=(i,)) for i in range(n)]; [t.start() for t in th]; [t.join() for t in th]
import collections; c=collections.Counter()
for i in range(n):
    for l in open(D+'/full/res.%d'%i): c[l[0]]+=1
print(dict(c))
