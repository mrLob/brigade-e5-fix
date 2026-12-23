/* x87 -> SSE2 translator for a chosen list of functions of a 32-bit program.
   Rosetta 2 runs x87 arithmetic in software, tens of times slower than SSE2. Each function is
   decoded in memory at start-up, its x87 stack is mapped to xmm0..xmm5 (the depth is known at every
   instruction or the function is left alone), and its first bytes become a jump to the new code.
   Integer instructions are copied unchanged. xmm6/xmm7 hold the operands of the last comparison
   until fnstsw asks for them. Nothing of the program is stored in this file, only addresses. */
typedef unsigned char u8; typedef unsigned short u16; typedef unsigned int u32;
#define JMAX 0x8000

static u8 *jout,*jend; static u32 jlo,jhi;                /* code buffer, range of the program's code */
static u8 *jk;                                            /* constants */
static struct { u32 from; u8 *norm,*fast; int ret,flt; } jf[4096]; static int jn;
static int jS=1,jF,jout_;                                  /* 24-bit precision; float-only function; leaves to the original code */
static u32 jftol,jtwo[4]; static u8 *jcov;                         /* the program's float-to-int helper; test builds: coverage map */
static signed char jdep[JMAX]; static u8 jflag[JMAX]; static u32 jlast[JMAX]; static u8 *jadr[JMAX];
static u16 jwork[JMAX]; static const char *jwhy; static u32 jwhere;
#define PF (jF?0xf3:0xf2)
enum { V=1, RF=2, TG=4 };                                 /* visited, call returns float, branch target */
typedef struct { int len,modrm,op,two,rm,mod,reg,imm,pfx; u32 a; } Ins;

static int jmrm(const u8 *p,int a16){ int mod=p[0]>>6,rm=p[0]&7,n=1; (void)a16; if(mod==3)return 1; if(rm==4){ n++; if(mod==0&&(p[1]&7)==5)n+=4; } else if(mod==0&&rm==5)n+=4; if(mod==1)n+=1; else if(mod==2)n+=4; return n; }
/* length decoder for ordinary 32-bit code; returns 0 for anything unexpected */
static int jdec(u32 a,Ins *d){ const u8 *p=(const u8*)a,*s=p; int o16=0,m=0,im=0,op; memset(d,0,sizeof *d); d->a=a; d->modrm=-1;
  for(;;p++){ if(*p==0x66)o16=1; else if(*p==0xf2||*p==0xf3||*p==0x2e||*p==0x36||*p==0x3e||*p==0x26||*p==0x64||*p==0x65||*p==0xf0)d->pfx=*p; else break; if(p-s>4)return 0; }
  op=*p++; 
  if(op==0x0f){ d->two=1; op=*p++; if(op>=0x80&&op<=0x8f)im=4; else if((op>=0x90&&op<=0x9f)||(op>=0x40&&op<=0x4f)||op==0xaf||op==0xb6||op==0xb7||op==0xbe||op==0xbf||op==0xa3||op==0xab||op==0xb3||op==0xbb||op==0xa5||op==0xad||op==0xbc||op==0xbd||op==0xb0||op==0xb1||op==0xc0||op==0xc1)m=1; else if(op==0xa4||op==0xac||op==0xba){m=1;im=1;} else if(op>=0xc8&&op<=0xcf); else return 0; }
  else if(op<0x40){ int k=op&7; if(k<4)m=1; else if(k==4)im=1; else if(k==5)im=o16?2:4; else if(k!=6&&k!=7)return 0; }
  else if(op<0x62); else if(op==0x68)im=o16?2:4; else if(op==0x69){m=1;im=o16?2:4;} else if(op==0x6a)im=1; else if(op==0x6b){m=1;im=1;}
  else if(op>=0x70&&op<=0x7f)im=1; else if(op==0x80||op==0x82||op==0x83){m=1;im=1;} else if(op==0x81){m=1;im=o16?2:4;} else if(op>=0x84&&op<=0x8f)m=1;
  else if(op>=0x90&&op<=0x99); else if(op>=0x9b&&op<=0x9f); else if(op>=0xa0&&op<=0xa3)im=4; else if(op>=0xa4&&op<=0xa7); else if(op==0xa8)im=1; else if(op==0xa9)im=o16?2:4; else if(op>=0xaa&&op<=0xaf);
  else if(op>=0xb0&&op<=0xb7)im=1; else if(op>=0xb8&&op<=0xbf)im=o16?2:4; else if(op==0xc0||op==0xc1){m=1;im=1;} else if(op==0xc2)im=2; else if(op==0xc3||op==0xc9||op==0xcc); else if(op==0xc6){m=1;im=1;} else if(op==0xc7){m=1;im=o16?2:4;}
  else if(op>=0xd0&&op<=0xd3)m=1; else if(op>=0xd8&&op<=0xdf)m=1; else if(op==0xe8||op==0xe9)im=4; else if(op==0xeb)im=1; else if(op==0xf6||op==0xf7){ m=1; if(((*p>>3)&7)<2)im=op==0xf6?1:(o16?2:4); } else if(op==0xf5||op==0xf8||op==0xf9||op==0xfc||op==0xfd); else if(op==0xfe||op==0xff)m=1; else return 0;
  d->op=op; if(m){ d->modrm=(int)(p-s); d->mod=*p>>6; d->reg=(*p>>3)&7; d->rm=*p&7; p+=jmrm(p,0); } d->imm=(int)(p-s); p+=im; d->len=(int)(p-s); return d->len<=15?d->len:0; }

static void jb(u8 b){ if(jout<jend)*jout=b; jout++; }
static void jw(u32 v){ jb((u8)v); jb((u8)(v>>8)); jb((u8)(v>>16)); jb((u8)(v>>24)); }
static void js(const char *s,int n){ while(n--)jb((u8)*s++); }
static void jcopy(u32 a,int n){ const u8 *p=(const u8*)a; while(n--)jb(*p++); }
/* SSE op, register form / the instruction's own memory operand / absolute address */
static void rr(int pf,int op,int x,int y){ if(pf)jb((u8)pf); jb(0x0f); jb((u8)op); jb((u8)(0xc0|x<<3|y)); }
static void rm(int pf,int op,int x,const Ins *d){ const u8 *p=(const u8*)d->a; int i; if(d->pfx)jb((u8)d->pfx); if(pf)jb((u8)pf); jb(0x0f); jb((u8)op); jb((u8)((p[d->modrm]&0xc7)|x<<3)); for(i=d->modrm+1;i<d->imm;i++)jb(p[i]); }
static void ra(int pf,int op,int x,u32 abs){ if(pf)jb((u8)pf); jb(0x0f); jb((u8)op); jb((u8)(0x05|x<<3)); jw(abs); }
#define MOV(x,y) do{ if((x)!=(y))rr(0x66,0x28,x,y); }while(0)
/* real x87 for the rare operations: value to and from the hardware stack through the program stack */
static void tofpu(int x){ js("\x8d\x64\x24\xf8",4); jb((u8)PF);jb(0x0f);jb(0x11);jb((u8)(0x04|x<<3));jb(0x24); js(jF?"\xd9\x04\x24":"\xdd\x04\x24",3); js("\x8d\x64\x24\x08",4); }
static void fromfpu(int x){ js("\x8d\x64\x24\xf8",4); js(jF?"\xd9\x1c\x24":"\xdd\x1c\x24",3); jb((u8)PF);jb(0x0f);jb(0x10);jb((u8)(0x04|x<<3));jb(0x24); js("\x8d\x64\x24\x08",4); }
/* rounds a result like the x87 does at 24-bit precision */
static void rnd(int x){ if(jS&&!jF){ rr(0xf2,0x5a,x,x); rr(0xf3,0x5a,x,x); } }
/* can the whole function work in floats without changing a result? */
static int jfloaty(const Ins *d){ int o=d->op,g=d->reg,b=((const u8*)d->a)[d->modrm<0?0:d->modrm]; if(o==0x9b)return 1;
  if(d->mod!=3){ if(o==0xd8)return 1; if(o==0xd9)return 1; if(o==0xdd||o==0xdb||o==0xdf)return g!=0&&g!=5; return 0; }
  if(o==0xd9)return b<0xd1||b==0xe0||b==0xe1||b==0xe4||b==0xe8||b==0xee||b==0xfa||b==0xfc; return 1; }

static int isfpu(const Ins *d){ return !d->two&&((d->op>=0xd8&&d->op<=0xdf)||d->op==0x9b); }
/* need: stack entries read; dd: change of depth; returns 0 if not supported */
static int jfx(const Ins *d,int *need,int *dd){ int o=d->op,g=d->reg,i=d->rm,b=((const u8*)d->a)[d->modrm<0?0:d->modrm]; *need=0; *dd=0; if(o==0x9b)return 1;
  if(d->mod!=3){ switch(o){
    case 0xd8: case 0xdc: case 0xda: case 0xde: *need=1; *dd=g==3?-1:0; return 1;
    case 0xd9: if(g==0){*dd=1;return 1;} if(g==2){*need=1;return 1;} if(g==3){*need=1;*dd=-1;return 1;} return g==5||g==7;
    case 0xdb: if(g==0||g==5){*dd=1;return 1;} if(g==2){*need=1;return 1;} if(g==3||g==7){*need=1;*dd=-1;return 1;} return 0;
    case 0xdd: if(g==0){*dd=1;return 1;} if(g==2){*need=1;return 1;} if(g==3){*need=1;*dd=-1;return 1;} return 0;
    case 0xdf: if(g==0||g==5){*dd=1;return 1;} if(g==2){*need=1;return 1;} if(g==3||g==7){*need=1;*dd=-1;return 1;} return 0; } return 0; }
  switch(o){
    case 0xd8: *need=i+1; *dd=g==3?-1:0; return 1;
    case 0xdc: *need=i+1; if(g==2||g==3)return 0; return 1;
    case 0xd9: if(g==0){*need=i+1;*dd=1;return 1;} if(g==1){*need=i+1;return 1;} if(b==0xe0||b==0xe1||b==0xe4||b==0xfa||b==0xfc||b==0xfe||b==0xff){*need=1;return 1;} if(b>=0xe8&&b<=0xee){*dd=1;return 1;} if(b==0xf1||b==0xf3||b==0xf9){*need=2;*dd=-1;return 1;} if(b==0xf2||b==0xfb){*need=1;*dd=1;return 1;} if(b==0xfd){*need=2;return 1;} return b==0xd0;
    case 0xda: if(b==0xe9){*need=2;*dd=-2;return 1;} return 0;
    case 0xdb: if(g==5||g==6){*need=i+1;return 1;} return b==0xe2;
    case 0xdd: if(g==0){ const u8 *q=(const u8*)d->a+2; *need=i+1; *dd=-1; return i==0||(q[0]==0xdd&&((q[1]&0xf8)==0xc0||q[1]==0xd8)); } if(g==2){*need=i+1;return 1;} if(g==3){*need=i+1;*dd=-1;return 1;} if(g==4){*need=i+1;return 1;} if(g==5){*need=i+1;*dd=-1;return 1;} return 0;
    case 0xde: if(b==0xd9){*need=2;*dd=-2;return 1;} if(g==2||g==3)return 0; *need=i+1; *dd=-1; return 1;
    case 0xdf: if(b==0xe0)return 1; if(g==5||g==6){*need=i+1;*dd=-1;return 1;} return 0; } return 0; }

static void rxor(int x,int y){ rr(0x66,0x57,x,y); }
/* dst = dst op src, operation numbered as in the x87 encoding (0 add 1 mul 4 sub 5 subr 6 div 7 divr) */
static void jar(int g,int dst,int src,int scr){ static const u8 k[8]={0x58,0x59,0,0,0x5c,0x5c,0x5e,0x5e};
  if(g==5&&scr>7){ ra(0x66,0x57,dst,(u32)jk+(jF?80:0)); rr(PF,0x58,dst,src); } else if(g==5||g==7){ if(src!=scr)MOV(scr,src); rr(PF,k[g],scr,dst); MOV(dst,scr); } else rr(PF,k[g],dst,src); rnd(dst); }
static void jemit(const Ins *d,int n){ int o=d->op,g=d->reg,i=d->rm,b=((const u8*)d->a)[d->modrm<0?0:d->modrm],t=n-1,s=n; 
  if(o==0x9b)return;
  if(d->mod!=3){ int m16=o==0xde||o==0xdf;
    if(o==0xd8||o==0xdc||o==0xda||o==0xde){
      if(jF&&g!=2&&g!=3&&g!=5&&g!=7){ rm(0xf3,(int)"\x58\x59\0\0\x5c\0\x5e"[g],t,d); return; }
      if(o==0xd8)rm(0xf3,jF?0x10:0x5a,s,d); else if(o==0xdc)rm(0xf2,0x10,s,d); else if(o==0xda)rm(0xf2,0x2a,s,d); else { Ins e=*d; const u8*p=(const u8*)e.a; int q; if(d->pfx)jb((u8)d->pfx); jb(0xdf); jb((u8)(p[e.modrm]&0xc7)); for(q=e.modrm+1;q<e.imm;q++)jb(p[q]); fromfpu(s); }
      if(g==2||g==3){ MOV(6,t); MOV(7,s); } else jar(g,t,s,s); return; }
    if((o==0xd9&&g==0)){ rm(0xf3,jF?0x10:0x5a,n,d); return; } if(o==0xdd&&g==0){ rm(0xf2,0x10,n,d); return; } if(o==0xdb&&g==0){ rm(0xf2,0x2a,n,d); return; }
    if((o==0xd9&&(g==5||g==7))){ jcopy(d->a,d->len); return; }
    if(g==0||(g==5&&(o==0xdf||o==0xdb))){ jcopy(d->a,d->len); fromfpu(n); return; }
    if(o==0xd9){ int x=g==3?t:s; if(jF)x=t; else rr(0xf2,0x5a,x,t); rm(0xf3,0x11,x,d); return; }
    if(o==0xdd){ int x=t; if(jF){ x=g==3?t:s; rr(0xf3,0x5a,x,t); } rm(0xf2,0x11,x,d); return; }
    { const u8*p=(const u8*)d->a; int q; (void)m16; tofpu(t); if(d->pfx)jb((u8)d->pfx); jb((u8)o); jb((u8)((p[d->modrm]&0xc7)|(g==2?3:g)<<3)); for(q=d->modrm+1;q<d->imm;q++)jb(p[q]); } return; }
  { int x=t-i;
  if(o==0xd8){ if(g==2||g==3){ MOV(6,t); MOV(7,x); } else { if(g==5||g==7){ jar(g,t,x,s); } else { rr(PF,(int)"\x58\x59\0\0\x5c\0\x5e"[g],t,x); rnd(t); } } return; }
  if(o==0xdc||(o==0xde&&b!=0xd9)){ int f=g; if(g==4)f=5; else if(g==5)f=4; else if(g==6)f=7; else if(g==7)f=6; jar(f,x,t,s); return; }
  if(b==0xd9&&o==0xde){ MOV(6,t); MOV(7,t-1); return; } if(o==0xda){ MOV(6,t); MOV(7,t-1); return; }
  if(o==0xdd){ if(g==0)return; if(g==2||g==3){ MOV(x,t); return; } MOV(6,t); MOV(7,x); return; }
  if(o==0xdf&&b==0xe0){ rr(jF?0:0x66,0x2f,6,7); jb(0x9f); return; }
  if(o==0xdb&&b==0xe2)return;
  if(o==0xdb||o==0xdf){ rr(jF?0:0x66,0x2f,t,x); return; }
  if(g==0){ MOV(n,x); return; } if(g==1){ if(i&&s>7){ rxor(t,x); rxor(x,t); rxor(t,x); } else if(i){ MOV(s,t); MOV(t,x); MOV(x,s); } return; }
  if(b==0xd0)return;
  if(b==0xe0){ ra(0x66,0x57,t,(u32)jk+(jF?80:0)); return; } if(b==0xe1){ ra(0x66,0x54,t,(u32)jk+(jF?96:16)); return; } if(b==0xe4){ MOV(6,t); rr(0x66,0x57,7,7); return; }
  if(b==0xee){ rr(0x66,0x57,n,n); return; } if(b==0xe8&&jF){ ra(0xf3,0x10,n,(u32)jk+112); return; } if(b>=0xe8&&b<=0xed){ ra(0xf2,0x10,n,(u32)jk+32+8*(b-0xe8)); return; }
  if(b==0xfa){ rr(PF,0x51,t,t); rnd(t); return; }
  if(b==0xf1||b==0xf3||b==0xf9||b==0xf8||b==0xfd||b==0xf5){ tofpu(t-1); tofpu(t); jb(0xd9); jb((u8)b); if(b==0xf8||b==0xfd||b==0xf5){ fromfpu(t); js("\xdd\xd8",2); } else fromfpu(t-1); return; }
  if(b==0xfb){ tofpu(t); jb(0xd9); jb(0xfb); fromfpu(n); fromfpu(t); return; }
  if(b==0xf2){ tofpu(t); jb(0xd9); jb(0xf2); js("\xdd\xd8",2); fromfpu(t); ra(0xf2,0x10,n,(u32)jk+32); return; }
  tofpu(t); jb(0xd9); jb((u8)b); fromfpu(t); } }

static int jfail(const char *w,u32 a){ jwhy=w; jwhere=a; return 0; }
static u32 jtarget(const Ins *d){ u32 e=d->a+(u32)d->len; if(d->two)return e+*(int*)(e-4); if(d->op==0xe8||d->op==0xe9)return e+*(int*)(e-4); return e+(u32)(int)*(signed char*)(e-1); }
static int isjcc(const Ins *d){ return (d->two&&d->op>=0x80&&d->op<=0x8f)||(!d->two&&d->op>=0x70&&d->op<=0x7f); }
static int jfind(u32 a){ int i; for(i=0;i<jn;i++)if(jf[i].from==a)return i; return -1; }

/* fnstsw becomes a compare that changes the flags: the next instruction that cares must set them, not read them */
static int jflagsok(u32 a){ int i; Ins d; for(i=0;i<12;i++){ if(!jdec(a,&d))return 0; if(d.two){ if(d.op>=0x80&&d.op<=0x9f)return 0; if(d.op>=0x40&&d.op<=0x4f)return 0; return d.op==0xaf; }
    if(d.op<0x40){ int g=d.op>>3; return g!=2&&g!=3; } if(d.op>=0x80&&d.op<=0x83)return d.reg!=2&&d.reg!=3; if(d.op==0x84||d.op==0x85||d.op==0xa8||d.op==0xa9||d.op==0x9e)return 1; if(d.op==0xf6||d.op==0xf7)return d.reg<2; if(d.op==0xc3||d.op==0xc2||d.op==0xe8)return 1;
    if(isfpu(&d)||(d.op>=0x88&&d.op<=0x8b)||d.op==0x8d||(d.op>=0x50&&d.op<=0x5f)||(d.op>=0xb0&&d.op<=0xbf)||d.op==0xc6||d.op==0xc7||(d.op>=0xa0&&d.op<=0xa3)||d.op==0x68||d.op==0x6a){ a+=(u32)d.len; continue; } return 0; } return 0; }
static int istwo(const Ins *d){ u32 t,i; if(d->two||d->op!=0xe8)return 0; t=jtarget(d); for(i=0;i<4;i++)if(jtwo[i]&&jtwo[i]==t)return 1; return 0; }
static int isftol(const Ins *d){ return !d->two&&d->op==0xe8&&jftol&&jtarget(d)==jftol; }

/* a comparison keeps its operands in xmm6/xmm7 until fnstsw, so such functions have six slots, others eight */
static int iscmp(const Ins *d){ int o=d->op,g=d->reg,b=((const u8*)d->a)[d->modrm<0?0:d->modrm]; if(!isfpu(d)||o==0x9b)return 0; if(d->mod!=3)return (o==0xd8||o==0xdc||o==0xda||o==0xde)&&(g==2||g==3); return (o==0xd8&&(g==2||g==3))||(o==0xde&&b==0xd9)||o==0xda||(o==0xdd&&(g==4||g==5))||(o==0xd9&&b==0xe4); }
/* does the instruction write the slot above the top? */
static int jspare(const Ins *d){ int o=d->op,g=d->reg,i=d->rm,b=((const u8*)d->a)[d->modrm<0?0:d->modrm],need,dd; if(o==0x9b||!isfpu(d))return 0; jfx(d,&need,&dd); if(dd>0)return 1;
  if(d->mod!=3){ if(o==0xd8||o==0xdc||o==0xda||o==0xde)return !(jF&&(g==0||g==1||g==4||g==6)); if(o==0xd9)return g==2&&!jF; if(o==0xdd)return g==2&&jF; return 0; }
  (void)i; if(o==0xd8)return g==7; if(o==0xdc||(o==0xde&&b!=0xd9))return g==6; return 0; }
static int jfit(u32 f,u32 end){ u32 q,z; Ins d; for(q=0;q<end-f&&q<JMAX;q++)if(jflag[q]&V){ int k,x,y; jdec(f+q,&d); if(!isfpu(&d))continue; if(jdep[q]>8-jspare(&d))return jfail("stack too deep",f+q); if(!iscmp(&d))continue;
    jfx(&d,&x,&y); if(jdep[q]>7||jdep[q]+y>6)return jfail("stack too deep to compare",f+q);
    for(z=q+(u32)d.len,k=0;;k++){ Ins e; if(z>=JMAX||!(jflag[z]&V)||!jdec(f+z,&e))break; if(isfpu(&e)){ if((e.op==0xdf&&e.mod==3&&e.reg==4)||iscmp(&e))break; if(jdep[z]>6-jspare(&e))return jfail("stack too deep after a comparison",f+z); } if(k>40)return jfail("comparison without a use",f+q); if(isjcc(&e)||(!e.two&&(e.op==0xc3||e.op==0xc2||e.op==0xe8||e.op==0xe9||e.op==0xeb||e.op==0xff))){ if(jdep[z]>6)return jfail("stack too deep after a comparison",f+z); break; } z+=(u32)e.len; } } return 1; }

/* finds every reachable instruction and the stack depth in front of it */
static int jscan(u32 f,u32 end,int *retf){ int w,tries,x87; u32 i;
  for(i=0;i<JMAX;i++)jflag[i]=0;
  for(tries=0;tries<300;tries++){ int again=0; *retf=-1; x87=0; jout_=0;  jF=jS; for(i=0;i<JMAX;i++)jflag[i]&=RF; w=0; jwork[w++]=0; jdep[0]=0; jlast[0]=0; jflag[0]|=V;
    while(w&&!again){ u32 a=f+jwork[--w]; for(;;){ Ins d; int dep=jdep[a-f],need,dd,nd=dep,stop=0; u32 last=jlast[a-f],t[2]; int nt=0,k; if(!jdec(a,&d))return jfail("instruction",a);
        if(a-f<5&&a-f+(u32)d.len<5&&!d.two&&(d.op==0xe8||(d.op==0xff&&d.reg==2)))return jfail("call in the first bytes",a);
        if(isfpu(&d)||isftol(&d)||istwo(&d)){ x87=1; if(isftol(&d)){need=1;dd=-1;} else if(istwo(&d)){need=2;dd=-1;jF=0;} else { if(d.op==0xdd&&d.mod==3&&d.reg==0&&d.rm==0&&dep!=1)return jfail("ffree",a); if(!jfx(&d,&need,&dd))return jfail("x87 instruction",a); if(!jfloaty(&d))jF=0; if(d.op==0xdf&&d.mod==3&&d.reg==4&&!jflagsok(a+(u32)d.len))return jfail("flags read after a comparison",a); } if(need>dep){ if(!last||(jflag[last-f]&RF))return jfail("stack underflow",a); jflag[last-f]|=RF; again=1; break; } nd=dep+dd; if(nd>8)return jfail("stack too deep",a); }
        else if(!d.two&&(d.op==0xe8||(d.op==0xff&&d.reg==2))){ if(dep&&(d.op!=0xe8||jfind(jtarget(&d))<0||dep>6))return jfail("value kept over a call",a); nd=dep+((jflag[a-f]&RF)?1:0); last=a; if(nd>dep){ int c=d.op==0xe8?jfind(jtarget(&d)):-1; if(c<0||!jf[c].flt)jF=0; } }
        else if(isjcc(&d)){ t[nt++]=jtarget(&d); }
        else if(!d.two&&(d.op==0xe9||d.op==0xeb)){ t[nt++]=jtarget(&d); stop=1; }
        else if(!d.two&&d.op==0xff&&d.reg==4){ if(dep)return jfail("value kept over a table jump",a); stop=1; jout_=1; }
        else if(!d.two&&d.op==0xff&&(d.reg==3||d.reg==5))return jfail("far jump",a);
        else if(!d.two&&(d.op==0xc3||d.op==0xc2)){ if(dep>1)return jfail("stack at return",a); if(*retf>=0&&*retf!=dep){ if(last&&!(jflag[last-f]&RF)&&!dep){ jflag[last-f]|=RF; again=1; break; } return jfail("mixed returns",a); } *retf=dep; stop=1; }
        else if(!d.two&&d.op==0xcc)return jfail("int3",a);
        if(!stop)t[nt++]=a+(u32)d.len;
        for(k=0;k<nt;k++){ u32 q=t[k]-f; int br=!(k==nt-1&&!stop); if(t[k]<f||t[k]>=end||q>=JMAX){ if(!br)return jfail("runs past the end",a); if(nd)return jfail("value kept over an outside jump",a); jout_=1; continue; }
          if(br){ if(q>0&&q<5)return jfail("jump into the first bytes",a); jflag[q]|=TG; }
          if(jflag[q]&V){ if(jdep[q]!=nd){ u32 l2=jlast[q]; if(nd<jdep[q]&&last&&!(jflag[last-f]&RF)){jflag[last-f]|=RF;again=1;break;} if(nd>jdep[q]&&l2&&!(jflag[l2-f]&RF)){jflag[l2-f]|=RF;again=1;break;} return jfail("depths differ",t[k]); } }
          else { jflag[q]|=V; jdep[q]=(signed char)nd; jlast[q]=last; if(w>=JMAX-2)return jfail("too big",a); jwork[w++]=(u16)q; } }
        break; } }
    if(!again){ if(!x87)return jfail("no x87",f); if(*retf<0)*retf=0; return jfit(f,end); } }
  return jfail("no fixed point",f); }

/* writes the new code; fast: a float result stays in xmm0 instead of st(0) */
static u8 *jwrite(u32 f,u32 end,int fast){ static struct { u8 *at; u32 to; } fx[6000]; int nf=0,i; u32 q,n=end-f<JMAX?end-f:JMAX; u8 *start; 
  while((u32)jout&15)jb(0xcc); start=jout;
  for(q=0;q<n;q++)if(jflag[q]&V){ Ins d; u32 a=f+q,nx; int dep=jdep[q],stop=0; jdec(a,&d); jadr[q]=jout; nx=q+(u32)d.len; if(jcov){ jb(0xc6); jb(0x05); jw((u32)jcov+a-jlo); jb(1); }
    if(isfpu(&d))jemit(&d,dep);
    else if(istwo(&d)){ int z; for(z=0;z<dep;z++)tofpu(z); jb(0xe8); jw(jtarget(&d)-((u32)jout+4)); for(z=dep-1;z--;)fromfpu(z); }
    else if(isftol(&d)){ int t=dep-1,g; u8 *z; rr(PF,0x2c,0,t); jb(0x3d); jw(0x80000000); z=jout; js("\x75\0",2); tofpu(t); jb(0xe8); jw(jftol-((u32)jout+4)); js("\xeb\x01",2); g=(int)(jout-z)-2; if(jout<jend)z[1]=(u8)g; jb(0x99); }
    else if(isjcc(&d)){ jb(0x0f); jb((u8)(0x80|(d.op&15))); fx[nf].at=jout; fx[nf++].to=jtarget(&d); jw(0); }
    else if(!d.two&&(d.op==0xe9||d.op==0xeb)){ jb(0xe9); fx[nf].at=jout; fx[nf++].to=jtarget(&d); jw(0); stop=1; }
    else if(!d.two&&d.op==0xe8){ u32 t=jtarget(&d); int k=jfind(t),rf=jflag[q]&RF,z; u8 *to=(u8*)t; for(z=0;z<dep;z++)tofpu(z); if(k>=0)to=rf&&jf[k].ret&&jf[k].fast?jf[k].fast:jf[k].norm; jb(0xe8); jw((u32)to-((u32)jout+4)); if(rf){ if(!(k>=0&&jf[k].ret&&jf[k].fast))fromfpu(dep); else if(jf[k].flt&&!jF)rr(0xf3,0x5a,dep,0); else MOV(dep,0); } for(z=dep;z--;)fromfpu(z); }
    else if(!d.two&&d.op==0xff&&d.reg==2){ jcopy(a,d.len); if(jflag[q]&RF)fromfpu(0); }
    else if(!d.two&&(d.op==0xc3||d.op==0xc2)){ if(dep&&!fast)tofpu(0); jcopy(a,d.len); stop=1; }
    else { jcopy(a,d.len); if(!d.two&&d.op==0xff&&d.reg==4)stop=1; }
    if(!stop){ u32 z=q+1; while(z<n&&!(jflag[z]&V))z++; if(z!=nx){ jb(0xe9); fx[nf].at=jout; fx[nf++].to=f+nx; jw(0); } }
    if(nf>5990||jout+96>jend)return NULL; }
  for(i=0;i<nf;i++){ u32 t=fx[i].to; u8 *to=(t>=f&&t<end&&t-f<JMAX&&(jflag[t-f]&V))?jadr[t-f]:(u8*)t; *(u32*)fx[i].at=(u32)to-((u32)fx[i].at+4); }
  return start; }

static int jinit(void *mem,u32 size,u32 lo,u32 hi){ static const double c[6]={1.0,3.32192809488736234787,1.44269504088896340736,3.14159265358979323846,0.30102999566398119521,0.69314718055994530942}; u32 *k; int i; jk=mem; jout=jk+128; jend=jk+size; jlo=lo; jhi=hi; k=(u32*)jk;
  k[0]=0;k[1]=0x80000000;k[2]=k[3]=0;k[4]=0xffffffff;k[5]=0x7fffffff;k[6]=k[7]=0xffffffff; for(i=0;i<6;i++)((double*)(jk+32))[i]=c[i];
  k[20]=0x80000000;k[21]=k[22]=k[23]=0;k[24]=0x7fffffff;k[25]=k[26]=k[27]=0xffffffff;k[28]=0x3f800000;k[29]=k[30]=k[31]=0; return 1; }
/* translates one function; the caller installs the jump with jpatch */
static int jtrans(u32 f,u32 end){ int r; u8 *save=jout; if(jn>=4096||jfind(f)>=0||f<jlo||end>jhi||end<=f+5)return jfail("range",f); if(!jscan(f,end,&r))return 0;
  jf[jn].from=f; jf[jn].ret=r; jf[jn].flt=jF; jf[jn].fast=NULL; if(r&&!jout_){ if(!(jf[jn].fast=jwrite(f,end,1))){jout=save;return jfail("no room",f);} } if(!(jf[jn].norm=jwrite(f,end,0))){jout=save;return jfail("no room",f);} jn++; return 1; }
static int jpatch(int i){ DWORD o; u8 *p=(u8*)jf[i].from; if(!VirtualProtect(p,5,PAGE_EXECUTE_READWRITE,&o))return 0; p[0]=0xe9; *(u32*)(p+1)=(u32)jf[i].norm-(jf[i].from+5); VirtualProtect(p,5,o,&o); return 1; }
