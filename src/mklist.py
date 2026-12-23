# mklist.py <list "start end" in hex, callees first> <E5.exe> -> e5list.h (addresses only, plus a checksum of the code)
import sys,struct
b=open(sys.argv[2],'rb').read(); pe=struct.unpack_from('<I',b,0x3c)[0]; opt=struct.unpack_from('<H',b,pe+20)[0]; vs,va,rs,rp=struct.unpack_from('<IIII',b,pe+24+opt+8)
t=b[rp:rp+(vs&~3)]; h=0x811c9dc5
for w in struct.unpack('<%dI'%(len(t)//4),t): h=((h^w)*16777619)&0xffffffff
L=[tuple(int(x,16) for x in l.split()[:2]) for l in open(sys.argv[1]) if l.strip()]
print('/* made by mklist.py: functions of E5.exe 1.13 that calculate with x87, callees first */\n#define E5TEXT 0x%xu\n#define E5TEXTLEN 0x%xu\n#define E5HASH 0x%08xu\nstatic const struct { unsigned int from,len; } e5fn[]={'%(0x400000+va,vs&~3,h))
print(',\n'.join(','.join('{0x%x,0x%x}'%(a,e-a) for a,e in L[i:i+6]) for i in range(0,len(L),6))+'};')
