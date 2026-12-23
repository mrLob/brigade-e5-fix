import sys,re,bisect,struct,collections
T=sys.argv[1]; b=open(sys.argv[2],'rb').read()
order=[];ins={};tg=set();jt=set()
for l in open(T+'/e5.asm'):
    m=re.match(r'^ *([0-9a-f]+): *\t? *(\S+)\s*(.*)',l)
    if not m: continue
    a=int(m.group(1),16); ins[a]=(m.group(2),m.group(3)); order.append(a)
    t=re.match(r'0x([0-9a-f]+)',m.group(3))
    if m.group(2)=='call' and t: tg.add(int(t.group(1),16))
pe=struct.unpack_from('<I',b,0x3c)[0]; ns=struct.unpack_from('<H',b,pe+6)[0]; opt=struct.unpack_from('<H',b,pe+20)[0]
secs=[struct.unpack_from('<IIII',b,pe+24+opt+40*i+8) for i in range(ns)]; vs,va,rs,rp=secs[0]
byte=lambda a:b[a-0x400000-va+rp]
for s in secs[1:3]:
    for o in range(s[3],s[3]+s[2]-3,4):
        v=struct.unpack_from('<I',b,o)[0]
        if 0x401000<=v<0x6ecd00 and v%16==0 and byte(v-1) in (0x90,0xcc,0xc3): tg.add(v)
prev={}
for x,y in zip(order,order[1:]): prev[y]=x
ends=lambda v: v in prev and ins[prev[v]][0] in('ret','jmp','int3','nop')
for s in secs[1:3]:
    for o in range(s[3],s[3]+s[2]-3,4):
        v=struct.unpack_from('<I',b,o)[0]
        if 0x401000<=v<0x6d8000 and v in ins and ends(v): tg.add(v)
# code pointers used as immediates (callbacks)
for a in order:
    o,r=ins[a]
    if o in('push','mov'):
        for x in re.findall(r'(?<![\w\[+ -])0x([0-9a-f]+)$',r):
            v=int(x,16)
            if 0x401000<=v<0x6ecd00 and v in ins and ends(v): tg.add(v)
st=sorted(t for t in tg if 0x401000<=t<0x6ecd00 and t in ins)
F={}
for i,s in enumerate(st):
    e=st[i+1] if i+1<len(st) else 0x6ecd00
    L=order[bisect.bisect_left(order,s):bisect.bisect_left(order,e)]
    x=sum(1 for a in L if ins[a][0][0]=='f' or ins[a][0]=='wait'); c=set()
    for a in L:
        if ins[a][0]=='call':
            t=re.match(r'0x([0-9a-f]+)',ins[a][1])
            if t: c.add(int(t.group(1),16))
    F[s]=(e,x,c)
out=[];seen=set()
sys.setrecursionlimit(20000)
def go(s):
    if s in seen or s not in F: return
    seen.add(s)
    for c in sorted(F[s][2]): go(c)
    if F[s][1] and s!=0x6d8e04 and s<0x6d8000 : out.append(s)
for s in st: go(s)
open(T+'/jt/cand.txt','w').write(''.join('%x %x\n'%(s,F[s][0]) for s in out)); print('functions',len(st),'with x87',len(out))
