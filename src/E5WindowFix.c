/* E5WindowFix - window, monitor and mouse fix for "Brigade E5: New Jagged Union".
   Loaded by the game as binkw32.dll; every Bink call is forwarded to the game's own
   library, renamed to binkw32_orig.dll. E5.exe is not modified on disk. MIT licence.

   The game treats GetCursorPos() as a position inside its own picture and centres the
   mouse with SetCursorPos(w/2,h/2). That is only right while the window is at 0,0 and
   is exactly as large as the picture. Here both calls are translated, so the window can
   be on any monitor, anywhere, and can be larger than the picture (Direct3D stretches it). */
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <stdarg.h>
#include <tlhelp32.h>
int _fltused=1;
void *memset(void *d,int c,size_t n){unsigned char*p=d;while(n--)*p++=(unsigned char)c;return d;}
void *memcpy(void *d,const void*s,size_t n){unsigned char*p=d;const unsigned char*q=s;while(n--)*p++=*q++;return d;}

typedef BOOL (WINAPI *GetCur_t)(LPPOINT); typedef BOOL (WINAPI *SetCur_t)(int,int);
typedef HWND (WINAPI *Create_t)(DWORD,LPCSTR,LPCSTR,DWORD,int,int,int,int,HWND,HMENU,HINSTANCE,LPVOID);
typedef BOOL (WINAPI *SetPos_t)(HWND,HWND,int,int,int,int,UINT);
typedef void *(WINAPI *D3D_t)(UINT);
typedef HRESULT (WINAPI *CreateDev_t)(void*,UINT,DWORD,HWND,DWORD,DWORD*,void**);
typedef HRESULT (WINAPI *Present_t)(void*,const RECT*,const RECT*,HWND,const void*);

static GetCur_t rGet; static SetCur_t rSet; static Create_t rCreate; static SetPos_t rPos; static D3D_t rD3D;
static CreateDev_t rCreateDev; static Present_t rPresent;
static char dir[MAX_PATH], ini[MAX_PATH]; static HANDLE lf=INVALID_HANDLE_VALUE;
static HWND game; static int gw,gh, wantfull=1, keepaspect=1, confine=-1, fpslog; static RECT place;
static double ax,ay,lx,ly; static LONG rx,ry; static int anchored;

static void lg(const char *f,...){ char b[512]; DWORD n; va_list v; if(lf==INVALID_HANDLE_VALUE)return;
  va_start(v,f); n=(DWORD)wvsprintfA(b,f,v); va_end(v); WriteFile(lf,b,n,&n,NULL); }
static int opt(const char *k,const char *d,char *o,int n){ GetPrivateProfileStringA("E5WindowFix",k,d,o,(DWORD)n,ini); return o[0]!=0; }
static int num(const char *k,int d){ return (int)GetPrivateProfileIntA("E5WindowFix",k,d,ini); }

/* ---- monitors ---- */
static int wantmon, seen; static MONITORINFO chosen; static int found;
static BOOL CALLBACK onmon(HMONITOR m,HDC d,LPRECT r,LPARAM p){ MONITORINFO i; int prim; (void)d;(void)p; memset(&i,0,sizeof i); i.cbSize=sizeof i;
  if(!GetMonitorInfoA(m,&i))return TRUE; prim=(i.dwFlags&MONITORINFOF_PRIMARY)!=0; if(!prim)seen++;
  lg("monitor %d: %d,%d %dx%d%s\r\n",prim?0:seen,r->left,r->top,r->right-r->left,r->bottom-r->top,prim?" main":"");
  if(prim?(!found):(wantmon==seen)){chosen=i;found=1;} return TRUE; }
static void layout(int w,int h){ RECT *a; int aw,ah,ww=w,wh=h; seen=found=0; EnumDisplayMonitors(NULL,NULL,onmon,0);
  if(!found){SetRect(&place,0,0,w,h);return;}
  a=wantfull?&chosen.rcMonitor:&chosen.rcWork; aw=a->right-a->left; ah=a->bottom-a->top;
  if(wantfull){ ww=aw; wh=ah; if(keepaspect){ if((LONGLONG)aw*h>(LONGLONG)ah*w) ww=MulDiv(ah,w,h); else wh=MulDiv(aw,h,w); } }
  place.left=a->left+(aw-ww)/2; place.top=a->top+(ah-wh)/2;
  if(!wantfull){ if(place.left<a->left)place.left=a->left; if(place.top<a->top)place.top=a->top; }
  place.right=place.left+ww; place.bottom=place.top+wh;
  lg("picture %dx%d, window %d,%d %dx%d\r\n",w,h,place.left,place.top,ww,wh); }

/* ---- mouse ---- */
static int area(POINT *o,double *sx,double *sy){ RECT c; o->x=o->y=0; if(!game||!GetClientRect(game,&c)||c.right<=0||c.bottom<=0||!gw)return 0;
  ClientToScreen(game,o); *sx=(double)gw/c.right; *sy=(double)gh/c.bottom; return 1; }
static LONG fl(double v){ LONG i=(LONG)v; return v<i?i-1:i; }
static void clip(const POINT *o){ static int on; RECT c; int want=confine<0?wantfull:confine;
  if(want&&GetForegroundWindow()==game&&!IsIconic(game)){ GetClientRect(game,&c); OffsetRect(&c,o->x,o->y); ClipCursor(&c); on=1; }
  else if(on){ ClipCursor(NULL); on=0; } }
static BOOL WINAPI hGet(LPPOINT p){ POINT o; double sx,sy,fx,fy; BOOL r=rGet(p); if(!r||!area(&o,&sx,&sy))return r;
  clip(&o);
  if(anchored){ fx=ax+(p->x-rx)*sx; fy=ay+(p->y-ry)*sy; } else { fx=(p->x-o.x)*sx; fy=(p->y-o.y)*sy; }
  p->x=fl(fx+1e-6); p->y=fl(fy+1e-6); lx=fx-p->x; ly=fy-p->y;
  if(GetForegroundWindow()==game){ if(p->x<0)p->x=0; if(p->y<0)p->y=0; if(p->x>=gw)p->x=gw-1; if(p->y>=gh)p->y=gh-1; }
  return r; }
static BOOL WINAPI hSet(int x,int y){ POINT o,q; double sx,sy; BOOL r; if(!area(&o,&sx,&sy))return rSet(x,y);
  q.x=o.x-fl(-x/sx); q.y=o.y-fl(-y/sy); r=rSet(q.x,q.y);
  /* keep the fraction lost by the last read, so slow camera turns do not drift */
  if(sx!=1.0||sy!=1.0){ rx=q.x; ry=q.y; ax=x+lx; ay=y+ly; anchored=1; } return r; }

/* ---- window ---- */
static HWND WINAPI hCreate(DWORD ex,LPCSTR c,LPCSTR t,DWORD st,int x,int y,int w,int h,HWND p,HMENU m,HINSTANCE i,LPVOID l){
  HWND r; int mine=!game&&!p&&st==(WS_POPUP|WS_VISIBLE)&&w>=640&&h>=480;
  if(mine){ gw=w; gh=h; layout(w,h); x=place.left; y=place.top; w=place.right-place.left; h=place.bottom-place.top; }
  r=rCreate(ex,c,t,st,x,y,w,h,p,m,i,l); if(mine&&r){ game=r; lg("game window created\r\n"); } return r; }
static BOOL WINAPI hPos(HWND w,HWND a,int x,int y,int cx,int cy,UINT f){
  if(w&&w==game&&!(f&SWP_NOMOVE)){ x=place.left; y=place.top; cx=place.right-place.left; cy=place.bottom-place.top; }
  return rPos(w,a,x,y,cx,cy,f); }

/* ---- calculations: Rosetta 2 (Apple Silicon Macs) runs x87 code very slowly, see x87jit.h ---- */
#include "x87jit.h"
#include "e5list.h"
#define D3DPT_TRIANGLELIST_ 4
#define D3DPT_TRIANGLESTRIP_ 5
#define NFN (int)(sizeof e5fn/sizeof e5fn[0])
static int fastmath=-1,fastdraw=-1,otherd3d;
/* The game draws every sprite of a list with its own DrawPrimitiveUP. Nothing changes between them, so the
   whole list goes in one call: on a Mac each call makes the game wait for the drawing thread. */
typedef HRESULT (WINAPI *DrawUP_t)(void*,DWORD,UINT,const void*,UINT);
static void WINAPI sprites(const BYTE *q){ static BYTE v[512*144]; static const BYTE k[6]={0,1,2,1,3,2}; void *d=*(void**)(*(DWORD*)0x8ed6d0+0x31904); DrawUP_t draw=(DrawUP_t)(*(void***)d)[72]; int n=0,i; const BYTE *one=q;
  for(;q;q=*(const BYTE*const*)(q+96)){ DWORD *o=(DWORD*)(v+n*144); for(i=0;i<6;i++,o+=6){ const DWORD *s=(const DWORD*)(q+k[i]*24); o[0]=s[0];o[1]=s[1];o[2]=s[2];o[3]=s[3];o[4]=s[4];o[5]=s[5]; } one=q;
    if(++n==512){ draw(d,D3DPT_TRIANGLELIST_,1024,v,24); n=0; } }
  if(n==1)draw(d,D3DPT_TRIANGLESTRIP_,2,one,24); else if(n)draw(d,D3DPT_TRIANGLELIST_,(UINT)n*2,v,24); }
static int rosetta(void){ DWORD r[4]; int i,k; char b[49]; for(i=0;i<3;i++){ __asm__ volatile("cpuid":"=a"(r[0]),"=b"(r[1]),"=c"(r[2]),"=d"(r[3]):"a"(0x80000002u+(DWORD)i),"c"(0)); memcpy(b+16*i,r,16); } b[48]=0;
  for(i=0;b[i];i++){ static const char w[]="VirtualApple"; for(k=0;w[k]&&b[i+k]==w[k];k++); if(!w[k])return 1; } return 0; }
/* a crash leaves its address in the log; for translated code also the function it came from */
static LPTOP_LEVEL_EXCEPTION_FILTER oldfilter;
static LONG WINAPI crashed(EXCEPTION_POINTERS *e){ DWORD a=e->ContextRecord->Eip,f=0,b=0; int k; for(k=0;k<jn;k++){ DWORD n=(DWORD)jf[k].norm,m=(DWORD)jf[k].fast; if(n<=a&&n>b){b=n;f=jf[k].from;} if(m&&m<=a&&m>b){b=m;f=jf[k].from;} }
  if(a<(DWORD)jk||a>=(DWORD)jout)f=0; lg("CRASH: code %x at %x, memory %x, function %x\r\n",e->ExceptionRecord->ExceptionCode,a,e->ExceptionRecord->NumberParameters>1?(DWORD)e->ExceptionRecord->ExceptionInformation[1]:0,f);
  return oldfilter?oldfilter(e):EXCEPTION_CONTINUE_SEARCH; }
/* called once by the game's main thread from the first Present, when Direct3D has set the x87 precision */
static void speedup(void){ static HANDLE th[256]; const DWORD *q=(const DWORD*)E5TEXT; DWORD h=0x811c9dc5u,i,o,t0=GetTickCount(),me=GetCurrentThreadId(); WORD cw=0; int k,n,done=0,tries; void *mem; HANDLE s; THREADENTRY32 e;
  if(!fastmath||(fastmath<0&&!rosetta())){ lg("fast calculations: not needed\r\n"); return; }
  for(i=0;i<E5TEXTLEN/4;i++)h=(h^q[i])*16777619u;
  if(h!=E5HASH){ lg("fast calculations: other game code, left alone\r\n"); return; }
  if(!(mem=VirtualAlloc(NULL,0x900000,MEM_RESERVE|MEM_COMMIT,PAGE_EXECUTE_READWRITE)))return;
  __asm__ volatile("fnstcw %0":"=m"(cw)); jS=(cw&0x300)==0; jftol=0x6d8e04; jtwo[0]=0x6da30a; jtwo[1]=0x6d9f10; jinit(mem,0x900000,E5TEXT,E5TEXT+E5TEXTLEN);
  for(k=0;k<NFN;k++)jtrans(e5fn[k].from,e5fn[k].from+e5fn[k].len);
  if(!VirtualProtect(mem,0x900000,PAGE_EXECUTE_READ,&o)||!VirtualProtect((void*)E5TEXT,E5TEXTLEN,PAGE_EXECUTE_READWRITE,&o))return;
  for(tries=0;tries<20&&!done;tries++){ int busy=0; n=0; s=CreateToolhelp32Snapshot(TH32CS_SNAPTHREAD,0); if(s==INVALID_HANDLE_VALUE)break; e.dwSize=sizeof e;
    if(Thread32First(s,&e))do{ if(e.th32OwnerProcessID==GetCurrentProcessId()&&e.th32ThreadID!=me&&n<256&&(th[n]=OpenThread(THREAD_SUSPEND_RESUME|THREAD_GET_CONTEXT,FALSE,e.th32ThreadID))!=NULL)n++; }while(Thread32Next(s,&e)); CloseHandle(s);
    /* nothing between here and ResumeThread may wait for another thread */
    for(k=0;k<n;k++){ CONTEXT c; int z; c.Eip=0; SuspendThread(th[k]); c.ContextFlags=CONTEXT_CONTROL; if(GetThreadContext(th[k],&c)&&c.Eip>=E5TEXT&&c.Eip<E5TEXT+E5TEXTLEN)for(z=0;z<jn;z++)if(c.Eip>jf[z].from&&c.Eip<jf[z].from+5)busy=1; if(c.Eip>0x56b78c&&c.Eip<0x56b7af)busy=1; }
    if(!busy){ for(k=0;k<jn;k++){ BYTE *p=(BYTE*)jf[k].from; p[0]=0xe9; *(DWORD*)(p+1)=(DWORD)jf[k].norm-(jf[k].from+5); }
      if(fastdraw){ BYTE *p=(BYTE*)0x56b78c; p[0]=0x56; p[1]=0xe8; *(DWORD*)(p+2)=(DWORD)sprites-(0x56b78c+6); p[6]=0x33; p[7]=0xf6; p[8]=0xeb; p[9]=0x56b7af-(0x56b78c+10); } /* push esi, call, xor esi,esi, jmp over the old loop */
      done=1; }
    for(k=0;k<n;k++){ ResumeThread(th[k]); CloseHandle(th[k]); } if(!done)Sleep(1); }
  VirtualProtect((void*)E5TEXT,E5TEXTLEN,PAGE_EXECUTE_READ,&o); FlushInstructionCache(GetCurrentProcess(),(void*)E5TEXT,E5TEXTLEN);
  lg("fast calculations: %s, sprites %s, %d of %d functions, %d KB, x87 control %x, %d ms\r\n",done?"on":"NOT installed",fastdraw?"in one call":"as before",jn,NFN,(int)((DWORD)jout-(DWORD)mem)/1024,cw,(int)(GetTickCount()-t0)); }

/* ---- Direct3D: drawing without waiting, settings of the picture and an optional frame counter ---- */
static int hook(void **slot,void *fn,void **old){ DWORD o; if(*slot==fn)return 1; if(!VirtualProtect(slot,4,PAGE_EXECUTE_READWRITE,&o))return 0;
  *old=*slot; *slot=fn; VirtualProtect(slot,4,o,&o); return 1; }
#define VC(o,n,T) ((HRESULT(WINAPI*)T)(*(void***)(o))[n])
/* On a Mac Wine draws with OpenGL 4.1, where it cannot give out memory of a buffer that is still in use. Every Lock, every
   DrawPrimitiveUP and every draw from a D3DPOOL_SYSTEMMEM buffer stops the game until Wine's drawing thread has done all the
   work so far, hundreds of times per frame, so the two threads take turns instead of running together. Three changes:
   - buffers the game asks for in SYSTEMMEM (all models) are created as MANAGED: the data is sent once, not at every draw;
   - a DISCARD lock of a dynamic buffer and DrawPrimitiveUP get the next buffer of a ring. These are SYSTEMMEM buffers whose memory
     address is known, so nothing is locked; Wine copies the data in its own thread when it gets there. Wine lets the game be
     at most 3 frames ahead, a buffer is used again after 4;
   - a READONLY lock of a MANAGED buffer returns the address of the copy in memory, which never moves. */
typedef struct INST_ { void *vb; BYTE *p; DWORD used; struct INST_ *next; } INST;
typedef struct { void *vb; DWORD size,mem; INST *cur; int keep; } DYN; /* keep: DISCARD does not lose the old contents */
typedef HRESULT (WINAPI *Lock_t)(void*,UINT,UINT,BYTE**,DWORD); typedef HRESULT (WINAPI *Unlock_t)(void*); typedef HRESULT (WINAPI *CreateB_t)(void*,UINT,DWORD,DWORD,DWORD,void**);
typedef HRESULT (WINAPI *Stream_t)(void*,UINT,void*,UINT); typedef HRESULT (WINAPI *DrawIdx_t)(void*,DWORD,UINT,UINT,UINT,UINT);
static Lock_t rVLock,rILock; static Unlock_t rVUnlock,rIUnlock,rVRelease; static CreateB_t rCreateVB,rCreateIB; static Stream_t rStream; static DrawIdx_t rDrawIdx; static DrawUP_t rDrawUP;
#define DYNMAX 128
static DYN dyn[DYNMAX],ups[3]={{0,2048,0,0,0},{0,16384,0,0,0},{0,81920,0,0,0}}; static DWORD dynall; static BYTE dynat[4096]; static struct { void *o; int n; } disc[1024]; static int ndyn,smooth; static DWORD frameno; static void *sdev,*bvb; static UINT bstride; /* bvb: the game's own buffer at stream 0 */
static struct { void *o; BYTE *p; int open; } ro[4096];
#define AT(o) (((DWORD)(o)>>4^(DWORD)(o)>>16)&4095)
#define RO(o) (&ro[AT(o)])
#ifndef FRAMELAG
#define FRAMELAG 4 /* Wine lets the game be 3 frames ahead */
#endif
#define DYNMEM 0x1800000u /* at most 24 MB for one buffer of the game, 96 MB for all */
#define DYNALL 0x6000000u
static void cpy(void *d,const void *s,DWORD n){ DWORD k=n>>2; __asm__ volatile("rep movsl":"+D"(d),"+S"(s),"+c"(k)::"memory"); k=n&3; __asm__ volatile("rep movsb":"+D"(d),"+S"(s),"+c"(k)::"memory"); }
static DYN *finddyn(const void *vb){ int i=vb?dynat[AT(vb)]:0; if(!i)return NULL; if(dyn[i-1].vb==vb)return &dyn[i-1]; for(i=0;i<ndyn;i++)if(dyn[i].vb==vb)return &dyn[i]; return NULL; }
static INST *newinst(DWORD size){ INST *k=HeapAlloc(GetProcessHeap(),HEAP_ZERO_MEMORY,sizeof *k); if(!k)return NULL;
  if(SUCCEEDED(rCreateVB(sdev,size,0,0,2,&k->vb))){ if(SUCCEEDED(rVLock(k->vb,0,0,&k->p,0))&&k->p){ rVUnlock(k->vb); return k; } VC(k->vb,2,(void*))(k->vb); } HeapFree(GetProcessHeap(),0,k); return NULL; }
/* the next buffer of the ring that Wine has finished with; the ring grows as needed */
static INST *turn(DYN *y){ INST *n=y->cur?y->cur->next:NULL,*k; if(y->cur)y->cur->used=frameno;
  if(!n||frameno-n->used<FRAMELAG){ k=y->mem<DYNMEM&&dynall<DYNALL?newinst(y->size):NULL; if(k){ y->mem+=y->size; dynall+=y->size; if(n){ k->next=n; y->cur->next=k; } else k->next=k; n=k; }
    else if(n){ BYTE *p; if(SUCCEEDED(rVLock(n->vb,0,0,&p,0)))rVUnlock(n->vb); } } /* no memory left: wait, as without the ring */
  if(n){ n->used=frameno; y->cur=n; } return n; }
static void drop(DYN *y){ INST *k=y->cur,*n; if(k)do{ n=k->next; VC(k->vb,2,(void*))(k->vb); HeapFree(GetProcessHeap(),0,k); k=n; }while(k!=y->cur); y->cur=NULL; dynall-=y->mem; y->mem=0; }
/* Dynamic buffers, and also the meshes of moving characters: those are ordinary buffers that the game fills again and again with
   DISCARD, which has no meaning for them, so the old contents are kept. The third such lock tells them from meshes filled once. */
static DYN *adddyn(void *vb){ DWORD ds[6]; DYN *y=NULL; BYTE *q; int i,keep; if(FAILED(VC(vb,13,(void*,DWORD*))(vb,ds))||!ds[4]||ds[4]>0x100000)return NULL; /* D3DVERTEXBUFFER_DESC: 2 usage 3 pool 4 size */
  keep=ds[3]==1; if(!keep&&(!(ds[2]&0x200)||ds[3]!=0))return NULL;
  if(keep){ i=AT(vb)&1023; if(disc[i].o!=vb){ disc[i].o=vb; disc[i].n=0; } if(++disc[i].n<3||(RO(vb)->o==vb&&RO(vb)->open))return NULL; }
  for(i=0;i<ndyn&&!y;i++)if(!dyn[i].vb&&dyn[i].size==ds[4])y=&dyn[i]; /* the ring of a released buffer of the same size */
  for(i=0;i<ndyn&&!y;i++)if(!dyn[i].vb&&!dyn[i].cur)y=&dyn[i];
  if(!y&&ndyn<DYNMAX)y=&dyn[ndyn++]; for(i=0;i<ndyn&&!y;i++)if(!dyn[i].vb){ y=&dyn[i]; drop(y); } if(!y)return NULL;
  y->size=ds[4]; if(!turn(y))return NULL; if(keep){ if(FAILED(rVLock(vb,0,0,&q,0x10)))return NULL; cpy(y->cur->p,q,y->size); rVUnlock(vb); }
  y->keep=keep; y->vb=vb; dynat[AT(vb)]=(BYTE)(y-dyn+1); return y; }
/* the game released a buffer, or a new one got the address of an old one */
static void forget(void *o){ DYN *y=finddyn(o); if(RO(o)->o==o)RO(o)->o=NULL; if(o==bvb)bvb=NULL; if(disc[AT(o)&1023].o==o)disc[AT(o)&1023].o=NULL;
  if(y){ y->vb=NULL; if(y->keep)drop(y); } }
static int rolock(void *t,UINT o,BYTE **p,int vb){ DWORD ds[6]; BYTE *q; if(RO(t)->o!=t){ if(RO(t)->open||FAILED(VC(t,13,(void*,DWORD*))(t,ds))||ds[3]!=1)return 0;
    if(FAILED((vb?rVLock:rILock)(t,0,0,&q,0x10))||!q)return 0; (vb?rVUnlock:rIUnlock)(t); RO(t)->o=t; RO(t)->p=q; } RO(t)->open++; *p=RO(t)->p+o; return 1; }
static HRESULT WINAPI hVLock(void *t,UINT o,UINT n,BYTE **p,DWORD f){ DYN *y=finddyn(t); INST *k,*a; if(!y&&(f&0x2000))y=adddyn(t);
  if(!y)return p&&(f&0x10)&&rolock(t,o,p,1)?0:rVLock(t,o,n,p,f);
  k=a=y->cur; if((f&0x2000)&&!y->keep)k=turn(y); else if(!(f&(y->keep?0x10:0x1010))){ k=turn(y); if(k!=a)cpy(k->p,a->p,y->size); } /* DISCARD: new buffer. NOOVERWRITE, READONLY: the same one. Otherwise a new one with the old contents */
  if(t==bvb)rStream(sdev,0,k->vb,bstride); *p=k->p+o; return 0; }
static HRESULT WINAPI hVUnlock(void *t){ if(finddyn(t))return 0; if(RO(t)->o==t&&RO(t)->open){ RO(t)->open--; return 0; } return rVUnlock(t); }
static HRESULT WINAPI hVRelease(void *t){ HRESULT r=rVRelease(t); if(!r)forget(t); return r; }
static HRESULT WINAPI hILock(void *t,UINT o,UINT n,BYTE **p,DWORD f){ return p&&(f&0x10)&&rolock(t,o,p,0)?0:rILock(t,o,n,p,f); }
static HRESULT WINAPI hIUnlock(void *t){ if(RO(t)->o==t&&RO(t)->open){ RO(t)->open--; return 0; } return rIUnlock(t); }
static HRESULT WINAPI hCreateVB(void *d,UINT n,DWORD u,DWORD fvf,DWORD pool,void **o){ HRESULT r=rCreateVB(d,n,u,fvf,pool==2?1:pool,o); if(SUCCEEDED(r)&&o)forget(*o); return r; }
static HRESULT WINAPI hCreateIB(void *d,UINT n,DWORD u,DWORD fmt,DWORD pool,void **o){ HRESULT r=rCreateIB(d,n,u,fmt,pool==2?1:pool,o); if(SUCCEEDED(r)&&o)forget(*o); return r; }
static HRESULT WINAPI hStream(void *d,UINT s,void *vb,UINT st){ DYN *y=finddyn(vb); if(!s){ bvb=vb; bstride=st; } return rStream(d,s,y?y->cur->vb:vb,st); }
/* Wine copies the vertices named in the call; the game's figures are not to be trusted, so all of them */
static HRESULT WINAPI hDrawIdx(void *d,DWORD t,UINT min,UINT n,UINT start,UINT cnt){ DYN *y=finddyn(bvb); if(y&&bstride){ min=0; n=y->size/bstride; } return rDrawIdx(d,t,min,n,start,cnt); }
static HRESULT WINAPI hDrawUP(void *d,DWORD t,UINT n,const void *v,UINT st){ static const BYTE m[7]={0,1,2,1,3,1,1},a[7]={0,0,0,1,0,2,2}; DWORD by; int c; INST *k; HRESULT r;
  if(t<1||t>6||!n||!st||!v)return rDrawUP(d,t,n,v,st); by=(n*m[t]+a[t])*st; for(c=0;c<3&&by>ups[c].size;c++); if(c==3||!(k=turn(&ups[c])))return rDrawUP(d,t,n,v,st);
  cpy(k->p,v,by); rStream(d,0,k->vb,st); r=VC(d,70,(void*,DWORD,UINT,UINT))(d,t,0,n); rStream(d,0,NULL,0); bvb=NULL; return r; }
/* After every OpenGL call Wine's Direct3D asks for errors, only to print them: up to 18% of the time of its thread. It asks while the
   message channel "d3d" is on, so the channel is switched off in memory, unless someone is tracing it. */
static void quiet(void){ BYTE *b=(BYTE*)GetModuleHandleA("wined3d.dll"),*p,*e; BYTE (*flags)(void*)=(BYTE(*)(void*))(void*)GetProcAddress(GetModuleHandleA("ntdll.dll"),"__wine_dbg_get_channel_flags"); IMAGE_NT_HEADERS *h; IMAGE_SECTION_HEADER *sc; int i,k,n=0;
  if(b&&flags){ h=(IMAGE_NT_HEADERS*)(b+((IMAGE_DOS_HEADER*)b)->e_lfanew); sc=IMAGE_FIRST_SECTION(h); for(i=0;i<h->FileHeader.NumberOfSections;i++)if(*(DWORD*)sc[i].Name==0x7461642eu) /* ".data" */
    for(p=b+sc[i].VirtualAddress,e=p+sc[i].Misc.VirtualSize;p+16<=e;p+=8)if(p[1]=='d'&&p[2]=='3'&&p[3]=='d'){ for(k=4;k<16&&!p[k];k++); if(k==16&&!(flags(p)&12)){ p[0]=0; n++; } } }
  lg("OpenGL error checks: %s\r\n",n?"off":"left as they are"); }
static void smoothon(void *d){ void *vb=NULL,*ib=NULL,**v=*(void***)d; if(smooth||!fastdraw)return; sdev=d;
  if(SUCCEEDED(VC(d,23,(void*,UINT,DWORD,DWORD,DWORD,void**))(d,64,0,0,1,&vb))&&SUCCEEDED(VC(d,24,(void*,UINT,DWORD,DWORD,DWORD,void**))(d,64,0,101,1,&ib))){ void **a=*(void***)vb,**b=*(void***)ib;
    smooth=hook(&a[2],(void*)hVRelease,(void**)&rVRelease)&hook(&a[11],(void*)hVLock,(void**)&rVLock)&hook(&a[12],(void*)hVUnlock,(void**)&rVUnlock)&hook(&b[11],(void*)hILock,(void**)&rILock)&hook(&b[12],(void*)hIUnlock,(void**)&rIUnlock)
      &hook(&v[83],(void*)hStream,(void**)&rStream)&hook(&v[71],(void*)hDrawIdx,(void**)&rDrawIdx)&hook(&v[72],(void*)hDrawUP,(void**)&rDrawUP)&hook(&v[23],(void*)hCreateVB,(void**)&rCreateVB)&hook(&v[24],(void*)hCreateIB,(void**)&rCreateIB); }
  if(vb)VC(vb,2,(void*))(vb); if(ib)VC(ib,2,(void*))(ib); lg("drawing without waiting: %s\r\n",smooth?"on":"NOT installed"); quiet(); }
/* ---- ShowFps=1: one line at the bottom, between the pockets and the movement panel. Twice a second GDI draws the text into a small
   texture with a transparent background; every frame shows that texture as one rectangle and puts the game's settings back ---- */
#define OW 1024
#define OH 64
#define OPACITY 85 /* percent */
typedef struct { DWORD cb,faults; SIZE_T v[8]; } MEMC; /* v[1] = working set */
static int showfps,ox,oy,ow,oh; static void *osd,*ovb; static HDC odc; static DWORD *obits,ovp[6];
static const char *const owide[]={"FPS 000","  1% low 000","   000.0 ms","  max 000.0","   CPU 0.0","   RAM 0000 MB"}; static int ocol[7];
static DWORD WINAPI qpc(void){ LARGE_INTEGER t; QueryPerformanceCounter(&t); return t.LowPart; }
static void osdtext(int c,const char *f,...){ char b[128]; va_list v; int n; va_start(v,f); n=wvsprintfA(b,f,v); va_end(v); TextOutA(odc,ocol[c],1,b,n); }
static int osdinit(void *d,void *bb){ DWORD ds[8]; BITMAPINFO bi; HBITMAP bm; SIZE z; int k,px,w,h;
  if(FAILED(VC(bb,8,(void*,DWORD*))(bb,ds)))return 0; w=(int)ds[6]; h=(int)ds[7]; /* D3DSURFACE_DESC8: 0 format 6 width 7 height */
  if(!odc){ memset(&bi,0,sizeof bi); bi.bmiHeader.biSize=sizeof bi.bmiHeader; bi.bmiHeader.biWidth=OW; bi.bmiHeader.biHeight=-OH; bi.bmiHeader.biPlanes=1; bi.bmiHeader.biBitCount=32;
    odc=CreateCompatibleDC(NULL); bm=CreateDIBSection(odc,&bi,DIB_RGB_COLORS,(void**)&obits,NULL,0); if(!odc||!bm)return 0; SelectObject(odc,bm);
    px=h*13/1080; if(px<12)px=12; if(px>28)px=28; SelectObject(odc,CreateFontA(-px,0,0,0,FW_BOLD,0,0,0,DEFAULT_CHARSET,0,0,ANTIALIASED_QUALITY,0,"Tahoma")); SetBkMode(odc,TRANSPARENT); SetTextColor(odc,RGB(255,255,255));
    for(ocol[0]=2,k=0;k<6;k++){ z.cx=z.cy=0; GetTextExtentPoint32A(odc,owide[k],lstrlenA(owide[k]),&z); ocol[k+1]=ocol[k]+z.cx; } /* fixed columns, the line does not jump when a number changes */
    ow=ocol[6]+2; oh=z.cy+2; if(ow>OW)ow=OW; if(oh>OH)oh=OH; }
  ox=w-h*312/1080-ow; if(ox<0)ox=0; oy=h-oh; ovp[0]=ovp[1]=ovp[4]=0; ovp[2]=(DWORD)w; ovp[3]=(DWORD)h; ovp[5]=0x3f800000;
  { float *q; if(FAILED(VC(d,23,(void*,UINT,DWORD,DWORD,DWORD,void**))(d,96,0,0x104,1,&ovb))||FAILED(VC(ovb,11,(void*,UINT,UINT,void**,DWORD))(ovb,0,0,(void**)&q,0)))return 0; /* managed */
    for(k=0;k<4;k++,q+=6){ int r=k&1,b=k>>1; q[0]=(float)(ox+r*ow)-0.5f; q[1]=(float)(oy+b*oh)-0.5f; q[2]=0; q[3]=1; q[4]=(float)(r*ow)/OW; q[5]=(float)(b*oh)/OH; } VC(ovb,12,(void*))(ovb); }
  return SUCCEEDED(VC(d,20,(void*,UINT,UINT,UINT,DWORD,DWORD,DWORD,void**))(d,OW,OH,1,0,21,1,&osd)); } /* A8R8G8B8, managed */
static void osddraw(int fps,int low,int avg,int worst){ static DWORD cpu0,t0; static BOOL (WINAPI *mem)(HANDLE,MEMC*,DWORD); static int asked; FILETIME a,b,k,u; MEMC m; RECT r; DWORD c,t,lr[2],col; int load=0,x,y,i,j;
  if(!asked){ asked=1; mem=(void*)GetProcAddress(GetModuleHandleA("kernel32.dll"),"K32GetProcessMemoryInfo"); }
  t=GetTickCount(); if(GetProcessTimes(GetCurrentProcess(),&a,&b,&k,&u)){ c=k.dwLowDateTime+u.dwLowDateTime; if(t0&&t>t0)load=(int)((c-cpu0)/1000/(t-t0)); cpu0=c; t0=t; } /* 100 ns units per ms, /1000 = tenths of a core */
  memset(&m,0,sizeof m); m.cb=sizeof m; if(mem)mem(GetCurrentProcess(),&m,sizeof m);
  SetRect(&r,0,0,ow,oh); FillRect(odc,&r,(HBRUSH)GetStockObject(BLACK_BRUSH));
  osdtext(0,"FPS %d",fps); osdtext(1,"  1%% low %d",low); osdtext(2,"   %d.%d ms",avg/10,avg%10); osdtext(3,"  max %d.%d",worst/10,worst%10); osdtext(4,"   CPU %d.%d",load/10,load%10); osdtext(5,"   RAM %d MB",(int)(m.v[1]>>20)); GdiFlush();
  if(FAILED(VC(osd,16,(void*,UINT,DWORD*,const RECT*,DWORD))(osd,0,lr,&r,0)))return;
  col=fps>=60?0x6eff6e:fps>=30?0xffdc50:0xff7060; /* colour of the first two columns, the rest is white */
  for(y=0;y<oh;y++)for(x=0;x<ow;x++){ DWORD v=obits[y*OW+x]&255,e=v,q=x<ocol[2]?col:0xf0f0f0; /* v = how much of the pixel is text, e = the same with a thin dark edge around it */
    for(j=y-1;j<=y+1;j++)for(i=x-1;i<=x+1;i++)if(i>=0&&j>=0&&i<ow&&j<oh){ DWORD g=(obits[j*OW+i]&255)*3/4; if(g>e)e=g; }
    v=v*OPACITY/100; e=e*OPACITY/100; ((DWORD*)(lr[1]+(DWORD)y*lr[0]))[x]=e<<24|((q>>16)*v/255)<<16|((q>>8&255)*v/255)<<8|(q&255)*v/255; }
  VC(osd,17,(void*,UINT))(osd,0); }
static void osdshow(void *d,void *bb){ static const WORD rs[][2]={{7,0},{8,3},{14,0},{15,0},{19,2},{20,6},{22,1},{27,1},{28,0},{29,0},{52,0},{136,1},{137,0},{151,0},{152,0},{168,15},{171,1}},
  /* depth, fill, depth write, alpha test, blend ONE and INVSRCALPHA, no culling, blending on, fog, specular, stencil, clipping, lighting, vertex blend, clip planes, colour write, blend add */
    ts[][2]={{1,2},{2,2},{4,2},{5,2},{11,0},{13,3},{14,3},{16,1},{17,1},{18,0},{24,0},{28,1}}; /* colour and alpha from the texture, no filter */
  DWORD sb=0; void *rt=NULL,*z=NULL,*vb=bvb; int k,in; UINT st=bstride;
  if(FAILED(VC(d,57,(void*,DWORD,DWORD*))(d,1,&sb)))return;
  VC(d,32,(void*,void**))(d,&rt); if(rt!=bb){ VC(d,33,(void*,void**))(d,&z); VC(d,31,(void*,void*,void*))(d,bb,NULL); }
  VC(d,40,(void*,DWORD*))(d,ovp); for(k=0;k<(int)(sizeof rs/sizeof rs[0]);k++)VC(d,50,(void*,DWORD,DWORD))(d,rs[k][0],rs[k][1]);
  for(k=0;k<(int)(sizeof ts/sizeof ts[0]);k++)VC(d,63,(void*,DWORD,DWORD,DWORD))(d,0,ts[k][0],ts[k][1]); VC(d,63,(void*,DWORD,DWORD,DWORD))(d,1,1,1); VC(d,63,(void*,DWORD,DWORD,DWORD))(d,1,4,1);
  VC(d,61,(void*,DWORD,void*))(d,0,osd); VC(d,88,(void*,DWORD))(d,0); VC(d,76,(void*,DWORD))(d,0x104); /* no pixel shader, ready-made screen positions with one texture */
  in=SUCCEEDED(VC(d,34,(void*))(d)); VC(d,83,(void*,UINT,void*,UINT))(d,0,ovb,24); VC(d,70,(void*,DWORD,UINT,UINT))(d,D3DPT_TRIANGLESTRIP_,0,2); if(in)VC(d,35,(void*))(d);
  if(rt!=bb)VC(d,31,(void*,void*,void*))(d,rt,z); VC(d,54,(void*,DWORD))(d,sb); VC(d,56,(void*,DWORD))(d,sb); if(rt)VC(rt,2,(void*))(rt); if(z)VC(z,2,(void*))(z); bvb=vb; bstride=st; }
static void counter(void *d){ static WORD ring[1000]; static int at,cnt,n,failed; static DWORD last,prev,per,worst; static void *dev; void *bb=NULL; DWORD now,ms; LARGE_INTEGER q;
  if(failed)return; if(!per){ QueryPerformanceFrequency(&q); per=q.LowPart/10000; if(!per)per=1; prev=last=qpc(); }
  now=qpc(); ms=(now-prev)/per; prev=now; if(ms>60000)ms=60000; if(ms<5000){ ring[at]=(WORD)ms; at=(at+1)%1000; if(cnt<1000)cnt++; } n++; /* half a second and more is loading or a pause, not a slow frame */ if(ms>worst)worst=ms; /* ms = tenths of a millisecond */
  if(FAILED(((HRESULT(WINAPI*)(void*,UINT,DWORD,void**))(*(void***)d)[16])(d,0,0,&bb))||!bb)return;
  if(dev!=d){ dev=d; osd=NULL; } if(!osd&&!osdinit(d,bb)){ failed=1; lg("ShowFps: cannot draw the counter\r\n"); }
  if(!failed){ DWORD span=(now-last)/per; if(span>=5000){ static WORD top[10]; int i,j,k=cnt/100; DWORD sum=0; if(cnt){ if(k<1)k=1; for(j=0;j<k;j++)top[j]=0; /* the slowest 1% of the last 1000 frames */
      for(i=0;i<cnt;i++)if(ring[i]>top[k-1]){ for(j=k-1;j>0&&top[j-1]<ring[i];j--)top[j]=top[j-1]; top[j]=ring[i]; } for(j=0;j<k;j++)sum+=top[j]; if(!sum)sum=1;
      osddraw((int)((DWORD)n*10000/span),(int)(10000u*(DWORD)k/sum),(int)(span/(DWORD)n),(int)worst); } last=now; n=0; worst=0; }
    osdshow(d,bb); }
#ifdef SHOT
  /* test builds only: saves one frame as E5Shot.bmp */
  { static int f; if(++f==SHOT){ void *sf=NULL; DWORD ds[8],lr[2],w,h,y; char p[MAX_PATH]; HANDLE o; BITMAPFILEHEADER fh; BITMAPINFOHEADER ih; ((HRESULT(WINAPI*)(void*,DWORD*))(*(void***)bb)[8])(bb,ds); w=ds[6]; h=ds[7];
      ((HRESULT(WINAPI*)(void*,UINT,UINT,DWORD,void**))(*(void***)d)[27])(d,w,h,ds[0],&sf);
      if(sf&&SUCCEEDED(((HRESULT(WINAPI*)(void*,void*,const RECT*,UINT,void*,const POINT*))(*(void***)d)[28])(d,bb,NULL,0,sf,NULL))&&SUCCEEDED(((HRESULT(WINAPI*)(void*,DWORD*,const RECT*,DWORD))(*(void***)sf)[9])(sf,lr,NULL,0x10))){
        memset(&fh,0,sizeof fh); memset(&ih,0,sizeof ih); fh.bfType=0x4d42; fh.bfOffBits=sizeof fh+sizeof ih; fh.bfSize=fh.bfOffBits+w*h*4; ih.biSize=sizeof ih; ih.biWidth=(LONG)w; ih.biHeight=-(LONG)h; ih.biPlanes=1; ih.biBitCount=32;
        lstrcpyA(p,dir); lstrcatA(p,"E5Shot.bmp"); o=CreateFileA(p,GENERIC_WRITE,0,NULL,CREATE_ALWAYS,0,NULL); WriteFile(o,&fh,sizeof fh,&y,NULL); WriteFile(o,&ih,sizeof ih,&y,NULL);
        for(f=0;f<(int)h;f++)WriteFile(o,(BYTE*)lr[1]+f*(int)lr[0],w*4,&y,NULL); CloseHandle(o); f=SHOT; lg("shot saved\r\n"); } if(sf)((ULONG(WINAPI*)(void*))(*(void***)sf)[2])(sf); } }
#endif
  ((ULONG(WINAPI*)(void*))(*(void***)bb)[2])(bb); }
static HRESULT WINAPI hPresent(void *d,const RECT *s,const RECT *t,HWND w,const void *g){ static DWORD last,n,worst,prev; static int once; DWORD now;
  if(!once){ once=1; speedup(); oldfilter=SetUnhandledExceptionFilter(crashed); } if(showfps)counter(d); frameno++; if(!fpslog)return rPresent(d,s,t,w,g); now=GetTickCount();
  if(prev&&now-prev>worst)worst=now-prev; prev=now; n++; if(!last)last=now;
  if(now-last>=2000){ lg("fps %d, slowest frame %d ms\r\n",(int)(n*1000/(now-last)),(int)worst); last=now; n=worst=0; }
  return rPresent(d,s,t,w,g); }
static HRESULT WINAPI hCreateDev(void *d,UINT a,DWORD t,HWND w,DWORD f,DWORD *pp,void **out){ HRESULT r;
  /* D3DPRESENT_PARAMETERS8: 0 width 1 height 2 format 3 count 4 multisample 5 swap 6 hwnd 7 windowed 8 depth 9 depthfmt 10 flags 11 refresh 12 interval */
  if(pp&&pp[7]&&game){ if(gw){pp[0]=(DWORD)gw;pp[1]=(DWORD)gh;} }
  lg("device: type %d flags 0x%x, %dx%d format %d buffers %d msaa %d swap %d windowed %d depth %d interval 0x%x\r\n",t,f,pp[0],pp[1],pp[2],pp[3],pp[4],pp[5],pp[7],pp[9],pp[12]);
  r=rCreateDev(d,a,t,w,f,pp,out); lg("device result 0x%x\r\n",r);
  if(SUCCEEDED(r)&&out&&*out){ hook(&(*(void***)*out)[15],(void*)hPresent,(void**)&rPresent);
    if(!otherd3d&&(fastmath>0||(fastmath&&rosetta()))&&GetProcAddress(GetModuleHandleA("ntdll.dll"),"wine_get_version"))smoothon(*out); }
  return r; }
/* Direct3D8=file.dll in the ini uses another Direct3D 8 library, such as dgVoodoo2, from the game folder */
static void *WINAPI hD3D(UINT v){ void *d; char n[MAX_PATH],p[MAX_PATH]; HMODULE l; FARPROC f;
  if(opt("Direct3D8","",n,sizeof n)&&lstrlenA(n)+lstrlenA(dir)<MAX_PATH){ lstrcpyA(p,dir); lstrcatA(p,n);
    l=LoadLibraryA(p); f=l?GetProcAddress(l,"Direct3DCreate8"):NULL; if(f){ rD3D=(D3D_t)(void*)f; otherd3d=1; } lg("Direct3D 8 library %s: %s\r\n",n,f?"used":"NOT loaded"); }
  d=rD3D(v); lg("Direct3DCreate8 %s\r\n",d?"ok":"failed"); if(d)hook(&(*(void***)d)[15],(void*)hCreateDev,(void**)&rCreateDev); return d; }

/* ---- set-up ---- */
static int iat(HMODULE m,const char *dll,const char *fn,void *to,void **old){ BYTE *b=(BYTE*)m; IMAGE_NT_HEADERS *n=(IMAGE_NT_HEADERS*)(b+((IMAGE_DOS_HEADER*)b)->e_lfanew);
  IMAGE_IMPORT_DESCRIPTOR *d=(IMAGE_IMPORT_DESCRIPTOR*)(b+n->OptionalHeader.DataDirectory[1].VirtualAddress); int k;
  for(;d->Name;d++){ if(lstrcmpiA((char*)b+d->Name,dll))continue;
    { DWORD *o=(DWORD*)(b+(d->OriginalFirstThunk?d->OriginalFirstThunk:d->FirstThunk)); void **f=(void**)(b+d->FirstThunk);
      for(k=0;o[k];k++)if(!(o[k]>>31)&&!lstrcmpA((char*)b+o[k]+2,fn))return hook(&f[k],to,old); } }
  lg("import %s not found\r\n",fn); return 0; }
static int known(HMODULE m){ static const BYTE g[6]={0xff,0x15,0x54,0xd3,0x6e,0}; const BYTE *p=(BYTE*)0x41d631; int i;
  if((DWORD)m!=0x400000||IsBadReadPtr(p,6))return 0; for(i=0;i<6;i++)if(p[i]!=g[i])return 0; return 1; }
/* writes FullScreen / ScreenSizeX / ScreenSizeY into the game's Config.e5c before the game reads it */
static char *line(char *b,const char *k){ int n=lstrlenA(k),i; for(;*b;b++){ for(i=0;i<n&&b[i]==k[i];i++); if(i==n&&(b[n]==' '||b[n]=='\t'))return b; while(*b&&*b!='\n')b++; if(!*b)break; } return NULL; }
static void setcfg(char *b,const char *k,int v){ static char rest[8192]; char t[64],*s=line(b,k),*e; if(!s||v<0)return; for(e=s;*e&&*e!='\r'&&*e!='\n';e++); lstrcpynA(rest,e,sizeof rest); wsprintfA(t,"%s  %d ",k,v); lstrcpyA(s,t); lstrcatA(s,rest); }
static void config(int w,int h){ static char b[8192],o[8192]; char p[MAX_PATH]; HANDLE f; DWORD n=0; lstrcpyA(p,dir); lstrcatA(p,"Config.e5c");
  f=CreateFileA(p,GENERIC_READ,FILE_SHARE_READ,NULL,OPEN_EXISTING,0,NULL); if(f==INVALID_HANDLE_VALUE)return; if(GetFileSize(f,NULL)>6000||!ReadFile(f,b,6000,&n,NULL)){CloseHandle(f);return;} CloseHandle(f); b[n]=0; lstrcpyA(o,b);
  setcfg(b,"FullScreen",0); if(w>0&&h>0){setcfg(b,"ScreenSizeX",w);setcfg(b,"ScreenSizeY",h);}
  if(!lstrcmpA(o,b))return; f=CreateFileA(p,GENERIC_WRITE,0,NULL,TRUNCATE_EXISTING,0,NULL); if(f==INVALID_HANDLE_VALUE)return; WriteFile(f,b,(DWORD)lstrlenA(b),&n,NULL); CloseHandle(f); lg("Config.e5c updated\r\n"); }
BOOL WINAPI DllMain(HINSTANCE self,DWORD why,LPVOID x){ char t[64]; int n; HMODULE m; (void)x;
  if(why==DLL_PROCESS_DETACH){ SYSTEMTIME st; GetLocalTime(&st); lg("game closed at %02d:%02d:%02d\r\n",st.wHour,st.wMinute,st.wSecond); return TRUE; }
  if(why!=DLL_PROCESS_ATTACH)return TRUE;
  DisableThreadLibraryCalls(self); n=(int)GetModuleFileNameA(self,dir,MAX_PATH); while(n&&dir[n-1]!='\\')n--; dir[n]=0;
  lstrcpyA(ini,dir); lstrcatA(ini,"E5WindowFix.ini"); lstrcpyA(t,"E5WindowFix.log");
  { char p[MAX_PATH]; lstrcpyA(p,dir); lstrcatA(p,t); lf=CreateFileA(p,GENERIC_WRITE,FILE_SHARE_READ,NULL,CREATE_ALWAYS,0,NULL); }
  lg("E5WindowFix 1.1\r\n");
  m=GetModuleHandleA(NULL); if(!known(m)){ lg("this E5.exe version is not supported, nothing changed\r\n"); return TRUE; }
  opt("Mode","fullscreen",t,sizeof t); if(!lstrcmpiA(t,"off")){ lg("switched off in the ini\r\n"); return TRUE; }
  wantfull=lstrcmpiA(t,"window")!=0; wantmon=num("Monitor",0); keepaspect=num("KeepAspect",1); confine=num("ConfineMouse",-1); fpslog=num("LogFps",0); showfps=num("ShowFps",0); fastmath=num("FastMath",-1); fastdraw=num("FastDraw",-1);
  { FARPROC a=GetProcAddress(GetModuleHandleA("user32.dll"),"SetProcessDPIAware"); if(a)((BOOL(WINAPI*)(void))(void*)a)(); }
  config(num("Width",0),num("Height",0));
  if(iat(m,"USER32.dll","GetCursorPos",(void*)hGet,(void**)&rGet)&iat(m,"USER32.dll","SetCursorPos",(void*)hSet,(void**)&rSet)
    &iat(m,"USER32.dll","CreateWindowExA",(void*)hCreate,(void**)&rCreate)&iat(m,"USER32.dll","SetWindowPos",(void*)hPos,(void**)&rPos)
    &iat(m,"d3d8.dll","Direct3DCreate8",(void*)hD3D,(void**)&rD3D)) lg("ready\r\n");
  return TRUE; }
