/* offline check: runs functions of E5.exe in this process, original against translated, on random data */
#include <windows.h>
#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include "../src/x87jit.h"
#define LO 0x401000u
#define HI 0x6ed000u
#define DA 0x6ff000u
#define DE 0x919000u
#define BUF 0x30000u
#define STK 0x10000u
#define U __attribute__((used))
static u8 *bufs,*stk; U u32 sesp,rr_[8],vesp; static volatile LONG running; static volatile DWORD t0; static int fault; static u32 faddr; static HANDLE mt; U u16 cw=0x007f;
U u32 regs[8]; U u8 fenv[108];
__attribute__((naked)) static void bail(void){ __asm__("movl _sesp,%esp\n fninit\n popal\n ret"); }
__attribute__((naked)) static void go(void *f){ __asm__("pushal\n movl 36(%esp),%eax\n movl %esp,_sesp\n movl %eax,_vesp\n fninit\n fldcw _cw\n movl _regs+0,%eax\n movl _regs+4,%ecx\n movl _regs+8,%edx\n movl _regs+12,%ebx\n movl _regs+20,%ebp\n movl _regs+24,%esi\n movl _regs+28,%edi\n movl _regs+16,%esp\n call *_vesp\n movl %eax,_rr_+0\n movl %edx,_rr_+4\n movl %ebx,_rr_+8\n movl %esi,_rr_+12\n movl %edi,_rr_+16\n movl %ebp,_rr_+20\n movl %esp,_rr_+24\n fnsave _fenv\n movl _sesp,%esp\n popal\n ret"); }
/* unmapped memory appears on demand with contents that depend only on the address and the run; unknown calls return at once */
static u32 pg[400],rseed; static int np,ncall; static u32 rval(int m);
extern u32 seed; static void fillpg(u32 p){ u32 s=seed,i; seed=(p*2654435761u)^rseed; if(!seed)seed=1; for(i=0;i<1024;i++)((u32*)p)[i]=rval(1); seed=s; }
static LONG CALLBACK veh(EXCEPTION_POINTERS *e){ EXCEPTION_RECORD *r=e->ExceptionRecord; CONTEXT *c=e->ContextRecord; if(!running||GetCurrentThreadId()!=(DWORD)running)return EXCEPTION_CONTINUE_SEARCH;
  if(r->ExceptionCode==0xc0000005&&r->NumberParameters>1){ u32 a=(u32)r->ExceptionInformation[1],p=a&~4095u;
    if((r->ExceptionInformation[0]==8||c->Eip==a)&&ncall<40&&c->Esp>=(u32)stk&&c->Esp<(u32)stk+STK-4){ ncall++; c->Eip=*(u32*)c->Esp; c->Esp+=4; c->Eax=(u32)bufs+0x4000+ncall*64; c->Ecx=ncall; c->Edx=0; return EXCEPTION_CONTINUE_EXECUTION; }
    if(p>=0x10000&&c->Eip!=a&&np<400&&(p<(u32)stk-0x10000||p>(u32)stk+STK+0x10000)){ VirtualAlloc((void*)(p&~0xffffu),0x10000,MEM_RESERVE,PAGE_READWRITE); if(VirtualAlloc((void*)p,4096,MEM_COMMIT,PAGE_READWRITE)==(void*)p){ pg[np++]=p; fillpg(p); return EXCEPTION_CONTINUE_EXECUTION; } } } fault=1; faddr=e->ExceptionRecord->NumberParameters>1?(u32)e->ExceptionRecord->ExceptionInformation[1]:e->ExceptionRecord->ExceptionCode; e->ContextRecord->Eip=(DWORD)bail; e->ContextRecord->EFlags&=~0x400u; return EXCEPTION_CONTINUE_EXECUTION; }
static DWORD WINAPI dog(LPVOID x){ (void)x; for(;;){ Sleep(20); if(running&&GetTickCount()-t0>60){ CONTEXT c; if(SuspendThread(mt)!=(DWORD)-1){ c.ContextFlags=CONTEXT_CONTROL; if(running&&GetTickCount()-t0>60&&GetThreadContext(mt,&c)&&((c.Eip<0x70000000&&c.Eip>0x10000)||(c.Eip>=(DWORD)jk&&c.Eip<(DWORD)jend))){ c.Eip=(DWORD)bail; fault=2; SetThreadContext(mt,&c); } ResumeThread(mt); } } } return 0; }
u32 seed=12345; static u32 rnd32(void){ seed^=seed<<13; seed^=seed>>17; seed^=seed<<5; return seed; }
static u32 rfl(void){ static const float k[8]={0,1,-1,0.5f,2,100,-3,0.001f}; float f; u32 v,r=rnd32()%10; if(r<2)f=k[rnd32()&7]; else if(r<7)f=(float)((int)(rnd32()%20001)-10000)*0.001f; else f=(float)((int)(rnd32()%2000001)-1000000)*0.0007f; memcpy(&v,&f,4); return v; }
static u32 rval(int m){ u32 r=rnd32()%100; if(m==0)return rfl(); if(r<(m==1?70u:40u))return rfl(); if(r<(m==1?92u:80u))return (u32)bufs+0x4000+((rnd32()%(BUF-0x8000))&~3u); return rnd32()%9; }
static void setcall(int m){ int i; u32 *s; for(i=0;i<8;i++)regs[i]=(u32)bufs+0x4000+((rnd32()%(BUF-0x8000))&~15u); regs[4]=(u32)stk+STK-0x800; s=(u32*)regs[4]; for(i=0;i<64;i++){ u32 r=rnd32()%100; s[i]=r<70?(u32)bufs+0x4000+((rnd32()%(BUF-0x8000))&~3u):r<85?rfl():rnd32()%5; } (void)m; }
static void run1(void *f){ int j; ncall=0; for(j=0;j<np;j++)fillpg(pg[j]); fault=0; faddr=0; memset(rr_,0,sizeof rr_); memset(fenv,0,sizeof fenv); t0=GetTickCount(); running=(LONG)GetCurrentThreadId(); go(f); running=0; }
static u32 va_,vb_; static int same(const u8 *a,const u8 *b,u32 n,u32 *at){ u32 i; const u32 *x=(const u32*)a,*y=(const u32*)b; if(!memcmp(a,b,n))return 1; for(i=0;i<n/4;i++)if(x[i]!=y[i]){ u32 p=x[i]&0x7fffffff,q=y[i]&0x7fffffff; if(p>0x7f800000&&q>0x7f800000)continue; *at=i*4; va_=x[i]; vb_=y[i]; return 0; } return 1; }
/* speed: the same call many times, original and translated */
static double timeit(void *f,int m,u8 *sb){ LARGE_INTEGER a,b,q; int n=0,i; double t; QueryPerformanceFrequency(&q); QueryPerformanceCounter(&a); do{ for(i=0;i<20;i++){ run1(f); n++; } QueryPerformanceCounter(&b); t=(double)(b.QuadPart-a.QuadPart)/q.QuadPart; }while(t<0.25); (void)m;(void)sb; return t*1e9/n; }
static u8 pgs[400][4096]; static int npo; typedef struct { u32 a,e; } C; static C cs[9000]; static int nc;
__declspec(dllexport) int run(int ac,char **av){ DWORD op; FILE *f; u8 *img,*sv,*sb,*d1,*b1,*s1,*var[4]; static u8 file[0x500000]; u32 n; int i,k,part=atoi(av[4]),parts=atoi(av[5]),runs=atoi(av[6]),ok=0; char line[100]; IMAGE_NT_HEADERS *h; IMAGE_SECTION_HEADER *sc; void *mem; FILE *o;
  if(ac>7)cw=(u16)strtoul(av[7],0,16); jS=(cw&0x300)==0;
  img=(u8*)0x400000; if(!VirtualProtect(img,0x540000,PAGE_EXECUTE_READWRITE,&op)){printf("no place %lu\n",GetLastError());return 1;} h=(void*)(img+((IMAGE_DOS_HEADER*)img)->e_lfanew); memset(h->OptionalHeader.DataDirectory,0,sizeof h->OptionalHeader.DataDirectory); memset(img+0x1000,0,0x53f000);
  f=fopen(av[1],"rb"); if(!f){printf("no exe\n");return 1;} n=(u32)fread(file,1,sizeof file,f); fclose(f); h=(void*)(file+((IMAGE_DOS_HEADER*)file)->e_lfanew); sc=IMAGE_FIRST_SECTION(h); for(i=0;i<h->FileHeader.NumberOfSections;i++)memcpy(img+sc[i].VirtualAddress,file+sc[i].PointerToRawData,sc[i].SizeOfRawData); (void)n;
  f=fopen(av[2],"r"); while(f&&fgets(line,sizeof line,f)&&nc<9000){ unsigned a,e; if(sscanf(line,"%x %x",&a,&e)==2){cs[nc].a=a;cs[nc++].e=e;} } fclose(f);
  o=fopen(av[3],"w"); mem=VirtualAlloc(0,0x1000000,MEM_RESERVE|MEM_COMMIT,PAGE_EXECUTE_READWRITE); jcov=VirtualAlloc(0,HI-LO,MEM_RESERVE|MEM_COMMIT,PAGE_READWRITE); jinit(mem,0x1000000,LO,HI); jftol=0x6d8e04; jtwo[0]=0x6da30a; jtwo[1]=0x6d9f10;
  bufs=VirtualAlloc((void*)0x20000000,BUF,MEM_RESERVE|MEM_COMMIT,PAGE_READWRITE); stk=VirtualAlloc((void*)0x21000000,STK,MEM_RESERVE|MEM_COMMIT,PAGE_READWRITE); sv=malloc(DE-DA); d1=malloc(DE-DA); sb=malloc(BUF); b1=malloc(BUF); s1=malloc(STK); if(!bufs||!stk)return 2;
  DuplicateHandle(GetCurrentProcess(),GetCurrentThread(),GetCurrentProcess(),&mt,0,FALSE,DUPLICATE_SAME_ACCESS); AddVectoredExceptionHandler(1,veh); CreateThread(0,0,dog,0,0,0);
  for(i=0;i<4;i++){ var[i]=malloc(DE-DA); memcpy(var[i],(void*)DA,DE-DA); seed=777+(u32)i; if(i){ u32 *q=(u32*)var[i]; for(n=0;n<(DE-DA)/4;n++)if(!q[n])q[n]=rval(i==1?1:i==2?2:0); } }
  { static int idx[9000]; int nt=0; 
    for(i=0;i<nc;i++){ jwhy=""; idx[i]=-1; if(jtrans(cs[i].a,cs[i].e)){ u32 q; idx[i]=jn-1; ok++; if(part==0)for(q=0;q<cs[i].e-cs[i].a&&q<JMAX;q++)if(jflag[q]&V){ Ins d; jdec(cs[i].a+q,&d); fprintf(o,"I %x %d\n",cs[i].a+q,d.len); } } else if(part==0)fprintf(o,"N %x %s %x\n",cs[i].a,jwhy,jwhere); }
    if(part==0)printf("candidates %d translated %d code %u KB\n",nc,ok,(u32)(jout-(u8*)mem)/1024);
    for(i=0;i<nc;i++){ int ret=0,flt=0,bad=0,tmo=0,fp=0,cov=0,r,z; u32 q,at=0,bsp=0; double sp=0; static signed char isf[JMAX]; u32 len=cs[i].e-cs[i].a; if(idx[i]<0)continue; if((nt++)%parts!=part)continue; { static int from=-1,ord; char *g; if(from<0){ g=getenv("JTFROM"); from=g?atoi(g):0; } if(ord++<from)continue; fprintf(o,"S %x\n",cs[i].a); fflush(o); } if(len>JMAX)len=JMAX;
      memset(jcov+cs[i].a-LO,0,len); { int rr2; jscan(cs[i].a,cs[i].e,&rr2); for(q=0;q<len;q++){ isf[q]=0; if(jflag[q]&V){ Ins d; jdec(cs[i].a+q,&d); if(isfpu(&d)||isftol(&d)||istwo(&d)){isf[q]=1;fp++;} } } }
      seed=cs[i].a*2654435761u|1; 
      for(r=0;r<runs&&tmo<2&&bad<3;r++){ int m=r%3,v=(r/3)&3; u32 r1[8],fa,save; int f1; double x1,x2; u16 tw1,tw2; u8 e1[108];
        if(r%12==0||r%3==0){ for(q=0;q<BUF/4;q++)((u32*)sb)[q]=rval(m); } memcpy(bufs,sb,BUF); memcpy((void*)DA,var[v],DE-DA); memset(stk,0x3f,STK); setcall(m); memcpy(s1,stk+STK-0x800,0x800); save=seed;
        for(k=0;k<np;k++)VirtualFree((void*)(pg[k]&~0xffffu),0,MEM_RELEASE); np=0; rseed=rnd32(); save=seed; for(z=0;z<14;z++){ int n0=np; memcpy(bufs,sb,BUF); memcpy((void*)DA,var[v],DE-DA); memset(stk,0x3f,STK); memcpy(stk+STK-0x800,s1,0x800); run1((void*)cs[i].a); if(np==n0||fault==2)break; } npo=np; if(z>=14)continue; for(k=0;k<np;k++)memcpy(pgs[k],(void*)pg[k],4096); f1=fault; fa=faddr; memcpy(r1,rr_,sizeof r1); memcpy(e1,fenv,108); if(f1==2){tmo++;continue;} memcpy(b1,bufs,BUF); memcpy(d1,(void*)DA,DE-DA); memcpy(sv,stk+STK-0x800,0x800);
        memcpy(bufs,sb,BUF); memcpy((void*)DA,var[v],DE-DA); memset(stk,0x3f,STK); memcpy(stk+STK-0x800,s1,0x800);
        run1(getenv("JTSELF")?(void*)cs[i].a:(void*)jf[idx[i]].norm); seed=save; k=0; if(fault==2){k=9;}
        else if(fault!=f1)k=1; else if(f1&&fa!=faddr)k=2; else if(!same(b1,bufs,BUF,&at))k=3; else if(!same(d1,(u8*)DA,DE-DA,&at))k=4; else if(!same(sv,stk+STK-0x800,0x800,&at))k=5;
        else if(!f1){ for(z=2;z<7;z++)if(r1[z]!=rr_[z])k=6; tw1=*(u16*)(e1+8); tw2=*(u16*)(fenv+8); if(!k&&tw1!=tw2)k=7; if(!k&&tw1!=0xffff){ __asm__("fldt %1\n fstpl %0":"=m"(x1):"m"(*(char(*)[10])(e1+28))); __asm__("fldt %1\n fstpl %0":"=m"(x2):"m"(*(char(*)[10])(fenv+28))); if(x1!=x2&&(x1==x1||x2==x2))k=8; } }
        if(!k&&np!=npo)k=10; for(z=0;!k&&z<np;z++)if(!same(pgs[z],(u8*)pg[z],4096,&at))k=11;
        if(ac>8&&!k&&!f1&&!npo&&!ncall){ double o1,o2,z0; static u8 nul[1]={0xc3}; DWORD op2; VirtualProtect(nul,1,PAGE_EXECUTE_READWRITE,&op2); z0=timeit(nul,0,0); o1=timeit((void*)cs[i].a,0,0)-z0; o2=timeit((void*)jf[idx[i]].norm,0,0)-z0; fprintf(o,"T %x original %.0f ns, translated %.0f ns, %.1f times faster\n",cs[i].a,o1,o2,o1/o2); r=runs; }
        if(k){ bad++; fprintf(o,"B %x kind %d run %d fault %d/%d at %x/%x off %x was %08x now %08x calls %d\n",cs[i].a,k,r,f1,fault,fa,faddr,at,va_,vb_,ncall); } else if(f1)flt++; else { ret++; bsp=1; } }
      for(q=0;q<len;q++)if(isf[q]){ Ins d; int c=jcov[cs[i].a-LO+q]; jdec(cs[i].a+q,&d); fprintf(o,"K %02x %s%x %s %d\n",d.op,d.mod==3?"r":"m",d.mod==3&&d.op==0xd9?(d.reg<<4|d.rm):d.reg,jf[idx[i]].flt?"float":"double",c); if(c)cov++; }
      fprintf(o,"F %x ret %d fault %d timeout %d bad %d fpu %d covered %d mode %s fast %d\n",cs[i].a,ret,flt,tmo,bad,fp,cov,jf[idx[i]].flt?"float":"double",jf[idx[i]].fast!=NULL); (void)sp;(void)bsp; fflush(o); } }
  fclose(o); printf("part %d done\n",part); ExitProcess(0); }
