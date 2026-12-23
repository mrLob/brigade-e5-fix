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
static int fastmath=-1,fastdraw=-1;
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

/* ---- Direct3D: settings of the picture and an optional frame counter ---- */
static int hook(void **slot,void *fn,void **old){ DWORD o; if(*slot==fn)return 1; if(!VirtualProtect(slot,4,PAGE_EXECUTE_READWRITE,&o))return 0;
  *old=*slot; *slot=fn; VirtualProtect(slot,4,o,&o); return 1; }
#ifdef PROFILE
/* test builds only: while the picture is slow, notes every few ms what the game thread is doing */
static HANDLE mainth; static volatile LONG slow; static volatile DWORD lastp; static DWORD inpresent;
static DWORD WINAPI prof(LPVOID x){ static char o[70000]; static DWORD st[256]; char p[MAX_PATH]; HANDLE f; DWORD n,a; int i=0,len=0,k,c; CONTEXT ct; SIZE_T g; MEMORY_BASIC_INFORMATION mb; (void)x;
  lstrcpyA(p,dir); lstrcatA(p,"E5Profile.txt"); f=CreateFileA(p,GENERIC_WRITE,FILE_SHARE_READ,NULL,CREATE_ALWAYS,0,NULL); if(f==INVALID_HANDLE_VALUE)return 0;
  for(a=0x10000;a<0x7fff0000;){ if(!VirtualQuery((void*)a,&mb,sizeof mb))break; if(mb.Type==MEM_IMAGE&&mb.AllocationBase==mb.BaseAddress){ char m[MAX_PATH]; IMAGE_NT_HEADERS *h=(IMAGE_NT_HEADERS*)(a+((IMAGE_DOS_HEADER*)a)->e_lfanew); int q=(int)GetModuleFileNameA((HMODULE)a,m,MAX_PATH); if(q){ while(q&&m[q-1]!='\\')q--; len+=wsprintfA(o+len,"M %08x %08x %s\r\n",a,h->OptionalHeader.SizeOfImage,m+q); } } a=(DWORD)mb.BaseAddress+mb.RegionSize; }
  for(k=0;k<jn;k++){ len+=wsprintfA(o+len,"J %08x %08x\r\n",(DWORD)jf[k].from,(DWORD)(jf[k].fast?jf[k].fast:jf[k].norm)); if(len>60000){ WriteFile(f,o,(DWORD)len,&n,NULL); len=0; } }
  while(i<9000){ Sleep(4); if(slow&&GetTickCount()-lastp<1500){ ct.ContextFlags=CONTEXT_CONTROL; g=0; if(SuspendThread(mainth)==(DWORD)-1)break; k=GetThreadContext(mainth,&ct); if(k)ReadProcessMemory(GetCurrentProcess(),(void*)ct.Esp,st,sizeof st,&g); ResumeThread(mainth);
      if(k){ len+=wsprintfA(o+len,"S %08x",ct.Eip); for(k=c=0;k<(int)(g/4)&&c<6;k++)if(st[k]>=0x401000&&st[k]<0x6ed000){len+=wsprintfA(o+len," %08x",st[k]);c++;} o[len++]='\r'; o[len++]='\n'; i++; } }
    if(len>60000||(len&&i&&i%500==0)){ WriteFile(f,o,(DWORD)len,&n,NULL); len=0; } }
  WriteFile(f,o,(DWORD)len,&n,NULL); CloseHandle(f); return 0; }
#endif
/* ---- ShowFps=1: counter in the corner. Drawn with GDI into a picture twice a second and copied into every frame with one call ---- */
#define OW 370
#define OH 116
typedef struct { DWORD cb,faults; SIZE_T v[8]; } MEMC; /* v[1] = working set */
static int showfps; static void *osd; static HDC odc; static DWORD *obits;
static DWORD WINAPI qpc(void){ LARGE_INTEGER t; QueryPerformanceCounter(&t); return t.LowPart; }
static void osdtext(int y,const char *f,...){ char b[128]; va_list v; int n; va_start(v,f); n=wvsprintfA(b,f,v); va_end(v); TextOutA(odc,10,y,b,n); }
static int osdinit(void *d,void *bb){ DWORD ds[8]; BITMAPINFO bi; HBITMAP bm; void **v=*(void***)bb;
  if(FAILED(((HRESULT(WINAPI*)(void*,DWORD*))v[8])(bb,ds))||(ds[0]!=21&&ds[0]!=22)||ds[6]<OW+16||ds[7]<OH+16)return 0; /* D3DSURFACE_DESC8: 0 format 6 width 7 height */
  if(FAILED(((HRESULT(WINAPI*)(void*,UINT,UINT,DWORD,void**))(*(void***)d)[27])(d,OW,OH,ds[0],&osd)))return 0;
  memset(&bi,0,sizeof bi); bi.bmiHeader.biSize=sizeof bi.bmiHeader; bi.bmiHeader.biWidth=OW; bi.bmiHeader.biHeight=-OH; bi.bmiHeader.biPlanes=1; bi.bmiHeader.biBitCount=32;
  odc=CreateCompatibleDC(NULL); bm=CreateDIBSection(odc,&bi,DIB_RGB_COLORS,(void**)&obits,NULL,0); if(!odc||!bm)return 0; SelectObject(odc,bm);
  SelectObject(odc,CreateFontA(-20,0,0,0,FW_BOLD,0,0,0,DEFAULT_CHARSET,0,0,ANTIALIASED_QUALITY,0,"Tahoma")); SetBkMode(odc,TRANSPARENT); return 1; }
static void osddraw(int fps,int low,int avg,int worst){ static DWORD cpu0,t0; static BOOL (WINAPI *mem)(HANDLE,MEMC*,DWORD); static int asked; FILETIME a,b,k,u; MEMC m; RECT r; DWORD c,t; int load=0,y; DWORD lr[2];
  if(!asked){ asked=1; mem=(void*)GetProcAddress(GetModuleHandleA("kernel32.dll"),"K32GetProcessMemoryInfo"); }
  t=GetTickCount(); if(GetProcessTimes(GetCurrentProcess(),&a,&b,&k,&u)){ c=k.dwLowDateTime+u.dwLowDateTime; if(t0&&t>t0)load=(int)((c-cpu0)/1000/(t-t0)); cpu0=c; t0=t; } /* 100 ns units per ms, /1000 = tenths of a core */
  memset(&m,0,sizeof m); m.cb=sizeof m; if(mem)mem(GetCurrentProcess(),&m,sizeof m);
  SetRect(&r,0,0,OW,OH); FillRect(odc,&r,(HBRUSH)GetStockObject(BLACK_BRUSH));
  SetTextColor(odc,fps>=60?RGB(110,255,110):fps>=30?RGB(255,220,80):RGB(255,100,90)); osdtext(6,"FPS %d    1%% low %d",fps,low);
  SetTextColor(odc,RGB(235,235,235)); osdtext(32,"Frame %d.%d ms    max %d.%d ms",avg/10,avg%10,worst/10,worst%10);
  osdtext(58,"CPU %d.%d cores    RAM %d MB",load/10,load%10,(int)(m.v[1]>>20)); osdtext(84,"%dx%d    FastMath %s",gw,gh,jn?"on":"off"); GdiFlush();
  if(FAILED(((HRESULT(WINAPI*)(void*,DWORD*,const RECT*,DWORD))(*(void***)osd)[9])(osd,lr,NULL,0)))return;
  for(y=0;y<OH;y++)memcpy((BYTE*)lr[1]+y*(int)lr[0],obits+y*OW,OW*4);
  ((HRESULT(WINAPI*)(void*))(*(void***)osd)[10])(osd); }
static void counter(void *d){ static WORD ring[1000]; static int at,cnt,n,failed; static DWORD last,prev,per,worst; static const POINT to={12,12}; static const RECT all={0,0,OW,OH}; void *bb=NULL; DWORD now,ms; LARGE_INTEGER q;
  if(failed)return; if(!per){ QueryPerformanceFrequency(&q); per=q.LowPart/10000; if(!per)per=1; prev=last=qpc(); }
  now=qpc(); ms=(now-prev)/per; prev=now; if(ms>60000)ms=60000; if(ms<5000){ ring[at]=(WORD)ms; at=(at+1)%1000; if(cnt<1000)cnt++; } n++; /* half a second and more is loading or a pause, not a slow frame */ if(ms>worst)worst=ms; /* ms = tenths of a millisecond */
  if(FAILED(((HRESULT(WINAPI*)(void*,UINT,DWORD,void**))(*(void***)d)[16])(d,0,0,&bb))||!bb)return;
  if(!osd&&!osdinit(d,bb)){ failed=1; lg("ShowFps: picture format not supported\r\n"); }
  if(!failed){ DWORD span=(now-last)/per; if(span>=5000){ static WORD top[10]; int i,j,k=cnt/100; DWORD sum=0; if(cnt){ if(k<1)k=1; for(j=0;j<k;j++)top[j]=0; /* the slowest 1% of the last 1000 frames */
      for(i=0;i<cnt;i++)if(ring[i]>top[k-1]){ for(j=k-1;j>0&&top[j-1]<ring[i];j--)top[j]=top[j-1]; top[j]=ring[i]; } for(j=0;j<k;j++)sum+=top[j]; if(!sum)sum=1;
      osddraw((int)((DWORD)n*10000/span),(int)(10000u*(DWORD)k/sum),(int)(span/(DWORD)n),(int)worst); } last=now; n=0; worst=0; }
    ((HRESULT(WINAPI*)(void*,void*,const RECT*,UINT,void*,const POINT*))(*(void***)d)[28])(d,osd,&all,1,bb,&to); }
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
  if(!once){ once=1; speedup(); oldfilter=SetUnhandledExceptionFilter(crashed); } if(showfps)counter(d); if(!fpslog)return rPresent(d,s,t,w,g); now=GetTickCount();
  if(prev&&now-prev>worst)worst=now-prev; prev=now; n++; if(!last)last=now;
#ifdef PROFILE
  { HRESULT r; DWORD t0; if(!mainth){ DuplicateHandle(GetCurrentProcess(),GetCurrentThread(),GetCurrentProcess(),&mainth,0,FALSE,DUPLICATE_SAME_ACCESS); CloseHandle(CreateThread(NULL,0,prof,NULL,0,NULL)); }
  if(now-last>=2000){ int v=(int)(n*1000/(now-last)); slow=v>0&&v<45; lg("fps %d, slowest frame %d ms, waiting in Present %d%%\r\n",v,(int)worst,(int)(inpresent*100/(now-last))); inpresent=0; last=now; n=worst=0; }
  t0=GetTickCount(); lastp=t0; r=rPresent(d,s,t,w,g); inpresent+=GetTickCount()-t0; return r; }
#endif
  if(now-last>=2000){ lg("fps %d, slowest frame %d ms\r\n",(int)(n*1000/(now-last)),(int)worst); last=now; n=worst=0; }
  return rPresent(d,s,t,w,g); }
static HRESULT WINAPI hCreateDev(void *d,UINT a,DWORD t,HWND w,DWORD f,DWORD *pp,void **out){ HRESULT r;
  /* D3DPRESENT_PARAMETERS8: 0 width 1 height 2 format 3 count 4 multisample 5 swap 6 hwnd 7 windowed 8 depth 9 depthfmt 10 flags 11 refresh 12 interval */
  if(pp&&pp[7]&&game){ if(gw){pp[0]=(DWORD)gw;pp[1]=(DWORD)gh;} }
  lg("device: type %d flags 0x%x, %dx%d format %d buffers %d msaa %d swap %d windowed %d depth %d interval 0x%x\r\n",t,f,pp[0],pp[1],pp[2],pp[3],pp[4],pp[5],pp[7],pp[9],pp[12]);
  r=rCreateDev(d,a,t,w,f,pp,out); lg("device result 0x%x\r\n",r);
  if(SUCCEEDED(r)&&out&&*out)hook(&(*(void***)*out)[15],(void*)hPresent,(void**)&rPresent);
  return r; }
/* Direct3D8=file.dll in the ini uses another Direct3D 8 library, such as dgVoodoo2, from the game folder */
static void *WINAPI hD3D(UINT v){ void *d; char n[MAX_PATH],p[MAX_PATH]; HMODULE l; FARPROC f;
  if(opt("Direct3D8","",n,sizeof n)&&lstrlenA(n)+lstrlenA(dir)<MAX_PATH){ lstrcpyA(p,dir); lstrcatA(p,n);
    l=LoadLibraryA(p); f=l?GetProcAddress(l,"Direct3DCreate8"):NULL; if(f)rD3D=(D3D_t)(void*)f; lg("Direct3D 8 library %s: %s\r\n",n,f?"used":"NOT loaded"); }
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
  lg("E5WindowFix 1.0\r\n");
  m=GetModuleHandleA(NULL); if(!known(m)){ lg("this E5.exe version is not supported, nothing changed\r\n"); return TRUE; }
  opt("Mode","fullscreen",t,sizeof t); if(!lstrcmpiA(t,"off")){ lg("switched off in the ini\r\n"); return TRUE; }
  wantfull=lstrcmpiA(t,"window")!=0; wantmon=num("Monitor",0); keepaspect=num("KeepAspect",1); confine=num("ConfineMouse",-1); fpslog=num("LogFps",0); showfps=num("ShowFps",0); fastmath=num("FastMath",-1); fastdraw=num("FastDraw",-1);
  { FARPROC a=GetProcAddress(GetModuleHandleA("user32.dll"),"SetProcessDPIAware"); if(a)((BOOL(WINAPI*)(void))(void*)a)(); }
  config(num("Width",0),num("Height",0));
  if(iat(m,"USER32.dll","GetCursorPos",(void*)hGet,(void**)&rGet)&iat(m,"USER32.dll","SetCursorPos",(void*)hSet,(void**)&rSet)
    &iat(m,"USER32.dll","CreateWindowExA",(void*)hCreate,(void**)&rCreate)&iat(m,"USER32.dll","SetWindowPos",(void*)hPos,(void**)&rPos)
    &iat(m,"d3d8.dll","Direct3DCreate8",(void*)hD3D,(void**)&rD3D)) lg("ready\r\n");
  return TRUE; }
