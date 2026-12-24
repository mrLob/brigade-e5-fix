/* ray against triangle, function 564200: original x87 code against the translation, on game-like numbers */
#include <windows.h>
#include <stdio.h>
#include <math.h>
#include <stdlib.h>
#define LIM 500000
#define jn jn_x87
#include "../src/x87jit.h"
static u32 sd=1; static double r01(void){ sd=sd*1664525u+1013904223u; return (sd>>4)/268435456.0; } static float rf(double a,double b){ return (float)(a+(b-a)*r01()); }
/* thiscall: ecx=triangle, args origin, direction, float *t, flag; which argument is which is read from the code: esi=[arg2], edx=[arg1] */
__attribute__((noinline)) static int call(void *f,void *tri,float *a,float *b,float *t,int fl){ int r; __asm__ volatile("pushl %[fl]\n pushl %[t]\n pushl %[b]\n pushl %[a]\n movl %%edx,%%ecx\n call *%%eax\n movzbl %%al,%%eax":"=a"(r),"+d"(tri):"a"(f),[a]"S"(a),[b]"D"(b),[t]"b"(t),[fl]"m"(fl):"ecx","memory","cc","xmm0","xmm1","xmm2","xmm3","xmm4","xmm5","xmm6","xmm7","st","st(1)","st(2)","st(3)","st(4)","st(5)","st(6)","st(7)"); return r; }
static FILE *vo; static LONG CALLBACK veh(EXCEPTION_POINTERS *e){ fprintf(vo,"exception %lx at %lx addr %lx base %p\ndone\n",e->ExceptionRecord->ExceptionCode,e->ContextRecord->Eip,e->ExceptionRecord->NumberParameters>1?e->ExceptionRecord->ExceptionInformation[1]:0,GetModuleHandleA("jt.dll")); fflush(vo); TerminateProcess(GetCurrentProcess(),9); return 0; }
__declspec(dllexport) int run(int c,char **v){ char p[MAX_PATH]; int n=GetModuleFileNameA(GetModuleHandleA("jt.dll"),p,MAX_PATH),i,k,hit=0,tm=0,bad=0,bt=0,nr=0; FILE *f,*o; static u8 file[0x500000]; IMAGE_NT_HEADERS *h; IMAGE_SECTION_HEADER *sc; u8 *img,*mem; void *fast; WORD cw=0x7f; LARGE_INTEGER q0,q1,qf; double t0,t1; while(n&&p[n-1]!='\\')n--; p[n]=0; SetCurrentDirectoryA(p); { char nm[40]; if(c>1)sd=atoi(v[1]); sprintf(nm,"ray-%u.txt",(unsigned)sd); o=fopen(nm,"w"); vo=o; sd=sd*7919u+1; } AddVectoredExceptionHandler(1,veh);
  { DWORD op; img=(u8*)0x400000; if(!VirtualProtect(img,0x540000,PAGE_EXECUTE_READWRITE,&op))img=0; } if(!img){ fprintf(o,"no place\n"); fclose(o); return 1; } f=fopen("E5.exe","rb"); fread(file,1,sizeof file,f); fclose(f);
  h=(void*)(file+((IMAGE_DOS_HEADER*)file)->e_lfanew); sc=IMAGE_FIRST_SECTION(h); for(i=0;i<h->FileHeader.NumberOfSections;i++)if(sc[i].VirtualAddress+sc[i].SizeOfRawData<0x540000)memcpy(img+sc[i].VirtualAddress,file+sc[i].PointerToRawData,sc[i].SizeOfRawData);
  mem=VirtualAlloc(0,0x900000,MEM_RESERVE|MEM_COMMIT,PAGE_EXECUTE_READWRITE); jS=1; jftol=0x6d8e04; jtwo[0]=0x6da30a; jtwo[1]=0x6d9f10; jinit(mem,0x900000,0x401000,0x6ecd9c); jtrans(0x564200,0x564418); k=jfind(0x564200); if(k<0){ fprintf(o,"not translated: %s at %x\n",jwhy?jwhy:"?",jwhere); fclose(o); return 1; } fast=jf[k].norm;
  for(i=0;i<LIM;i++){ static float V[3],N[3],A[3],B[3]; float P[3][3],e1[3],e2[3],l,ta=9,tb=9; static u8 tri[0x60]; int ax,u,w,ra,rb; double sc2=i%3==0?1:i%3==1?20:300;
    for(k=0;k<3;k++)P[0][k]=rf(-1000,1000); for(k=0;k<3;k++){ P[1][k]=P[0][k]+rf(-sc2,sc2); P[2][k]=P[0][k]+rf(-sc2,sc2); } if(i%5==0){ int z=(int)(r01()*3); P[1][z]=P[2][z]=P[0][z]; } if(i%7==0)for(k=0;k<9;k++)((float*)P)[k]=floorf(((float*)P)[k]);
    for(k=0;k<3;k++){ e1[k]=P[1][k]-P[0][k]; e2[k]=P[2][k]-P[0][k]; V[k]=P[0][k]; } N[0]=e1[1]*e2[2]-e1[2]*e2[1]; N[1]=e1[2]*e2[0]-e1[0]*e2[2]; N[2]=e1[0]*e2[1]-e1[1]*e2[0]; l=sqrtf(N[0]*N[0]+N[1]*N[1]+N[2]*N[2]); if(l==0)continue; for(k=0;k<3;k++)N[k]/=l;
    ax=fabsf(N[0])>fabsf(N[1])?(fabsf(N[0])>fabsf(N[2])?0:2):(fabsf(N[1])>fabsf(N[2])?1:2); u=ax==0?1:0; w=ax==2?1:2;
    { float u1=e1[u],v1=e1[w],u2=e2[u],v2=e2[w]; *(void**)(tri+0xc)=V; *(void**)(tri+0x30)=N; *(float*)(tri+0x38)=-(N[0]*V[0]+N[1]*V[1]+N[2]*V[2]); tri[0x3c]=(u8)u; tri[0x3d]=(u8)w; *(float*)(tri+0x44)=u1; *(float*)(tri+0x4c)=v1; *(float*)(tri+0x48)=u2; *(float*)(tri+0x40)=v2;
      if(u1==0){ tri[0x58]=1; if(u2==0||v1==0)continue; *(float*)(tri+0x44)=1/u2; *(float*)(tri+0x4c)=v2; *(float*)(tri+0x48)=1/v1; } else { float dt=v2*u1-u2*v1; if(dt==0)continue; tri[0x58]=0; *(float*)(tri+0x40)=u1; *(float*)(tri+0x48)=v1; *(float*)(tri+0x50)=1/dt; *(float*)(tri+0x44)=u2; *(float*)(tri+0x54)=1/u1; } }
    /* aim near the triangle, some exactly at an edge or a corner */
    { float s=rf(-0.3,1.2),t=rf(-0.3,1.2),q[3]; if(i%11==0)s=0; if(i%13==0)t=0; if(i%17==0)t=1-s; for(k=0;k<3;k++){ A[k]=rf(-1000,1000); q[k]=P[0][k]+s*e1[k]+t*e2[k]; B[k]=(q[k]-A[k])*(i%4==0?1.0f:rf(0.5,3)); } }
    __asm__ volatile("fninit\n fldcw %0"::"m"(cw)); ra=call((void*)0x564200,tri,A,B,&ta,0); rb=call(fast,tri,A,B,&tb,0); __asm__ volatile("fninit"); nr++; hit+=ra; if(ra!=rb){ if(bad++<5)fprintf(o,"answer %d %d run %d t %g %g\n",ra,rb,i,ta,tb); } if(*(u32*)&ta!=*(u32*)&tb&&bt++<5)fprintf(o,"t %.9g %.9g run %d\n",ta,tb,i);
    if(i>=LIM-20&&!tm++){ int m; __asm__ volatile("fninit\n fldcw %0"::"m"(cw)); QueryPerformanceFrequency(&qf); for(m=0;m<2;m++){ void *ff=m?fast:(void*)0x564200; int z; QueryPerformanceCounter(&q0); for(z=0;z<300000;z++)call(ff,tri,A,B,&ta,0); QueryPerformanceCounter(&q1); fprintf(o,"%s %.0f ns per call\n",m?"translated":"original",(q1.QuadPart-q0.QuadPart)*1e9/qf.QuadPart/300000); } __asm__ volatile("fninit"); } }
  fprintf(o,"rays %d, hits %d, different answers %d, different distance %d\ndone\n",nr,hit,bad,bt); fclose(o); TerminateProcess(GetCurrentProcess(),0); return 0; }
