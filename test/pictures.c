#include "../src/E5WindowFix.c"
#include <d3d8.h>
#include <stdio.h>
#include "nowin.h"
#define V(m,i) _Static_assert(offsetof(IDirect3DDevice8Vtbl,m)==(i)*4,#m)
#include <stddef.h>
V(CreateVertexBuffer,23);V(CreateIndexBuffer,24);V(DrawPrimitive,70);V(DrawIndexedPrimitive,71);V(DrawPrimitiveUP,72);V(SetStreamSource,83);V(CreateTexture,20);V(Present,15);
_Static_assert(offsetof(IDirect3DVertexBuffer8Vtbl,Lock)==44&&offsetof(IDirect3DVertexBuffer8Vtbl,Unlock)==48&&offsetof(IDirect3DVertexBuffer8Vtbl,GetDesc)==52&&offsetof(IDirect3DIndexBuffer8Vtbl,Lock)==44&&offsetof(IDirect3DIndexBuffer8Vtbl,GetDesc)==52,"vb");
_Static_assert(offsetof(D3DVERTEXBUFFER_DESC,Usage)==8&&offsetof(D3DVERTEXBUFFER_DESC,Pool)==12&&offsetof(D3DVERTEXBUFFER_DESC,Size)==16&&offsetof(D3DINDEXBUFFER_DESC,Pool)==12&&sizeof(D3DVERTEXBUFFER_DESC)==24&&sizeof(D3DINDEXBUFFER_DESC)<=24,"desc");
_Static_assert(D3DLOCK_DISCARD==0x2000&&D3DLOCK_NOOVERWRITE==0x1000&&D3DLOCK_READONLY==0x10&&D3DUSAGE_DYNAMIC==0x200&&D3DPOOL_SYSTEMMEM==2&&D3DPOOL_MANAGED==1&&D3DPT_TRIANGLEFAN==6,"const");
typedef struct {float x,y,z,w; DWORD c; float u,v;} VT; 
#define FV (D3DFVF_XYZRHW|D3DFVF_DIFFUSE|D3DFVF_TEX1)
static IDirect3DDevice8 *D; static DWORD sd; static DWORD rq(DWORD n){ sd=sd*1664525u+1013904223u; return (sd>>8)%n; }
static void vt(VT *v,int n,int sp){ float x=(float)rq(1850),y=(float)rq(1000); int i; for(i=0;i<n;i++){ v[i].x=x+(float)rq(sp); v[i].y=y+(float)rq(sp); v[i].z=(float)rq(1000)/1000; v[i].w=1; v[i].c=rq(0x1000000)|(64+rq(190))<<24; v[i].u=(float)rq(100)/50; v[i].v=(float)rq(100)/50; } }
#define ND 8
#define NM 60
static const UINT dsz[ND]={112,112,112,8400,20020,40040,576016,2016}; static IDirect3DVertexBuffer8 *dy[ND],*mv[NM]; static IDirect3DIndexBuffer8 *mi[NM],*qi; static IDirect3DTexture8 *tx[4]; static UINT mn[NM];
static void mkmesh(int m){ VT *v; WORD *x; UINT i,n=30+rq(300); if(mv[m]){ IDirect3DVertexBuffer8_Release(mv[m]); IDirect3DIndexBuffer8_Release(mi[m]); } mn[m]=n;
  IDirect3DDevice8_CreateVertexBuffer(D,n*sizeof(VT),0,FV,D3DPOOL_SYSTEMMEM,&mv[m]); IDirect3DDevice8_CreateIndexBuffer(D,n*3*2,0,D3DFMT_INDEX16,D3DPOOL_SYSTEMMEM,&mi[m]);
  IDirect3DVertexBuffer8_Lock(mv[m],0,0,(BYTE**)&v,0); vt(v,n,90); IDirect3DVertexBuffer8_Unlock(mv[m]); IDirect3DIndexBuffer8_Lock(mi[m],0,0,(BYTE**)&x,0); for(i=0;i<n*3;i++)x[i]=(WORD)rq(n); IDirect3DIndexBuffer8_Unlock(mi[m]); }
static void mkdyn(int k){ if(dy[k])IDirect3DVertexBuffer8_Release(dy[k]); IDirect3DDevice8_CreateVertexBuffer(D,dsz[k],D3DUSAGE_DYNAMIC|D3DUSAGE_WRITEONLY,FV,D3DPOOL_DEFAULT,&dy[k]); }
static DWORD data; static void mix(const void *p,UINT n){ const DWORD *q=p; for(n/=4;n--;)data=(data^*q++)*16777619u; }
static double ms(void){ LARGE_INTEGER a,f; QueryPerformanceCounter(&a); QueryPerformanceFrequency(&f); return a.QuadPart*1000.0/f.QuadPart; }
static void op(void){ int o=rq(100),k,i,n; VT *v; 
  if(rq(3)==0)IDirect3DDevice8_SetTexture(D,0,(IDirect3DBaseTexture8*)tx[rq(4)]);
  if(o<9){ k=rq(8); IDirect3DVertexBuffer8_Lock(mv[k],0,0,(BYTE**)&v,D3DLOCK_DISCARD|D3DLOCK_NOSYSLOCK); if(rq(3))vt(v,mn[k],90); else { UINT s=rq(mn[k]-10); if(v[s].c)vt(v+s,10,90); } IDirect3DVertexBuffer8_Unlock(mv[k]); /* a moving character: whole or in part */
     IDirect3DDevice8_SetStreamSource(D,0,mv[k],sizeof(VT)); IDirect3DDevice8_SetIndices(D,mi[k],0); n=1+rq(3); for(i=0;i<n;i++)IDirect3DDevice8_DrawIndexedPrimitive(D,D3DPT_TRIANGLELIST,0,mn[k],3*rq(mn[k]/2),mn[k]/2);
     if(rq(4)==0){ IDirect3DVertexBuffer8_Lock(mv[k],0,0,(BYTE**)&v,D3DLOCK_READONLY); mix(v,mn[k]*sizeof(VT)); IDirect3DVertexBuffer8_Unlock(mv[k]); } }
  else if(o<34){ k=rq(NM); IDirect3DDevice8_SetStreamSource(D,0,mv[k],sizeof(VT)); IDirect3DDevice8_SetIndices(D,mi[k],0); IDirect3DDevice8_DrawIndexedPrimitive(D,D3DPT_TRIANGLELIST,0,mn[k],0,mn[k]); }
  else if(o<60){ k=rq(3); IDirect3DVertexBuffer8_Lock(dy[k],0,0,(BYTE**)&v,D3DLOCK_DISCARD); vt(v,4,60); IDirect3DVertexBuffer8_Unlock(dy[k]); IDirect3DDevice8_SetStreamSource(D,0,dy[k],sizeof(VT)); IDirect3DDevice8_DrawPrimitive(D,D3DPT_TRIANGLESTRIP,0,2);
     if(rq(3)==0){ IDirect3DVertexBuffer8_Lock(dy[k],0,0,(BYTE**)&v,D3DLOCK_DISCARD); vt(v,4,60); IDirect3DVertexBuffer8_Unlock(dy[k]); IDirect3DDevice8_DrawPrimitive(D,D3DPT_TRIANGLESTRIP,0,2); } } /* locked again, drawn without SetStreamSource */
  else if(o<70){ UINT at=0,mx; k=3+rq(ND-3); mx=dsz[k]/sizeof(VT); IDirect3DDevice8_SetStreamSource(D,0,dy[k],sizeof(VT)); n=1+rq(5); for(i=0;i<n;i++){ UINT c=3*(1+rq(20)); if(at+c>mx)break; IDirect3DVertexBuffer8_Lock(dy[k],at*sizeof(VT),c*sizeof(VT),(BYTE**)&v,i?D3DLOCK_NOOVERWRITE:D3DLOCK_DISCARD); vt(v,c,80); IDirect3DVertexBuffer8_Unlock(dy[k]); IDirect3DDevice8_DrawPrimitive(D,D3DPT_TRIANGLELIST,at,c/3); at+=c; }
     if(rq(2)&&at){ UINT s=rq(at-2); IDirect3DVertexBuffer8_Lock(dy[k],s*sizeof(VT),3*sizeof(VT),(BYTE**)&v,0); vt(v,3,120); IDirect3DVertexBuffer8_Unlock(dy[k]); IDirect3DDevice8_DrawPrimitive(D,D3DPT_TRIANGLELIST,0,at/3); }
     if(rq(2)&&at>40){ UINT b=rq(at-36); IDirect3DDevice8_SetIndices(D,qi,b); IDirect3DDevice8_DrawIndexedPrimitive(D,D3DPT_TRIANGLELIST,0,36,0,24); } }
  else if(o<82){ static VT u[6000]; static const BYTE ty[4]={D3DPT_TRIANGLESTRIP,D3DPT_TRIANGLELIST,D3DPT_TRIANGLEFAN,D3DPT_LINELIST}; int t=ty[rq(4)],pr=rq(12)?1+rq(20):rq(5)?100+rq(700):1100+rq(300),c=t==D3DPT_TRIANGLELIST?pr*3:t==D3DPT_LINELIST?pr*2:pr+2; vt(u,c,60); IDirect3DDevice8_DrawPrimitiveUP(D,t,pr,u,sizeof(VT)); }
  else if(o<87){ BYTE *p; k=rq(NM); IDirect3DVertexBuffer8_Lock(mv[k],0,0,&p,D3DLOCK_READONLY|D3DLOCK_NOSYSLOCK); mix(p,mn[k]*sizeof(VT)); if(rq(2)){ BYTE *q; IDirect3DIndexBuffer8_Lock(mi[k],6,0,&q,D3DLOCK_READONLY); mix(q,mn[k]*6-6); IDirect3DIndexBuffer8_Unlock(mi[k]); } IDirect3DVertexBuffer8_Unlock(mv[k]); }
  else if(o<92){ k=rq(NM); if(rq(2)){ UINT s=rq(mn[k]-10); IDirect3DVertexBuffer8_Lock(mv[k],s*sizeof(VT),10*sizeof(VT),(BYTE**)&v,0); vt(v,10,90); } else { IDirect3DVertexBuffer8_Lock(mv[k],0,0,(BYTE**)&v,D3DLOCK_DISCARD|D3DLOCK_NOSYSLOCK); vt(v,mn[k],90); } IDirect3DVertexBuffer8_Unlock(mv[k]); }
  else if(o<95){ DWORD sb; IDirect3DDevice8_CreateStateBlock(D,D3DSBT_ALL,&sb); IDirect3DDevice8_SetRenderState(D,D3DRS_SRCBLEND,D3DBLEND_ONE); k=rq(3); IDirect3DVertexBuffer8_Lock(dy[k],0,0,(BYTE**)&v,D3DLOCK_DISCARD); vt(v,4,60); IDirect3DVertexBuffer8_Unlock(dy[k]); IDirect3DDevice8_SetStreamSource(D,0,dy[k],sizeof(VT)); IDirect3DDevice8_DrawPrimitive(D,D3DPT_TRIANGLESTRIP,0,2); IDirect3DDevice8_ApplyStateBlock(D,sb); IDirect3DDevice8_DeleteStateBlock(D,sb); }
  else if(o<97)mkmesh(rq(NM)); else if(o<98)mkdyn(rq(ND)); }
int main(int c,char **v){ int pass,seed=c>1?atoi(v[1]):1,fr=c>2?atoi(v[2]):60,i,k,bad=0; char p[MAX_PATH],fn[40]; int n=GetModuleFileNameA(0,p,MAX_PATH); FILE *f; static DWORD hs[2][64],dt[2]; D3DPRESENT_PARAMETERS pp; HWND w; IDirect3D8 *d3; IDirect3DSurface8 *bb,*fs; D3DLOCKED_RECT l;
  while(n&&p[n-1]!='\\')n--; p[n]=0; SetCurrentDirectoryA(p); sprintf(fn,"eq-%d.txt",seed); f=fopen(fn,"w"); nowin(f); fastmath=0; fastdraw=1; showfps=1; gw=1920; gh=1080;
  w=CreateWindowA("STATIC","t",WS_POPUP,0,0,64,64,0,0,0,0); d3=Direct3DCreate8(D3D_SDK_VERSION); memset(&pp,0,sizeof pp); pp.BackBufferWidth=1920; pp.BackBufferHeight=1080; pp.BackBufferFormat=D3DFMT_X8R8G8B8; pp.BackBufferCount=1; pp.SwapEffect=D3DSWAPEFFECT_COPY; pp.Windowed=1; pp.EnableAutoDepthStencil=1; pp.AutoDepthStencilFormat=77; pp.hDeviceWindow=w;
  for(pass=0;pass<2;pass++){ double t0; if(FAILED(IDirect3D8_CreateDevice(d3,0,D3DDEVTYPE_HAL,w,0x50,&pp,&D))){ fprintf(f,"no device\n"); return 1; } if(!pass)hook(&(*(void***)D)[15],(void*)hPresent,(void**)&rPresent); else { smoothon(D); if(!smooth){ fprintf(f,"not installed\n"); return 1; } }
    sd=seed*7919; data=2166136261u; memset(dy,0,sizeof dy); memset(mv,0,sizeof mv); IDirect3DDevice8_Clear(D,0,NULL,3,0xff404040,1,0);
    for(i=0;i<4;i++){ IDirect3DDevice8_CreateTexture(D,16,16,1,0,D3DFMT_A8R8G8B8,D3DPOOL_MANAGED,&tx[i]); IDirect3DTexture8_LockRect(tx[i],0,&l,NULL,0); for(k=0;k<16*16;k++)((DWORD*)((BYTE*)l.pBits+(k/16)*l.Pitch))[k%16]=rq(0x1000000)|0xc0000000; IDirect3DTexture8_UnlockRect(tx[i],0); }
    { WORD *x; IDirect3DDevice8_CreateIndexBuffer(D,144,0,D3DFMT_INDEX16,D3DPOOL_MANAGED,&qi); IDirect3DIndexBuffer8_Lock(qi,0,0,(BYTE**)&x,0); for(i=0;i<72;i++)x[i]=(WORD)(i%36); IDirect3DIndexBuffer8_Unlock(qi); }
    for(i=0;i<NM;i++)mkmesh(i); for(i=0;i<ND;i++)mkdyn(i);
    IDirect3DDevice8_SetVertexShader(D,FV); IDirect3DDevice8_SetRenderState(D,D3DRS_LIGHTING,0); IDirect3DDevice8_SetRenderState(D,D3DRS_CULLMODE,1); IDirect3DDevice8_SetRenderState(D,D3DRS_ZENABLE,0); IDirect3DDevice8_SetRenderState(D,D3DRS_ALPHABLENDENABLE,1); IDirect3DDevice8_SetRenderState(D,D3DRS_SRCBLEND,D3DBLEND_SRCALPHA); IDirect3DDevice8_SetRenderState(D,D3DRS_DESTBLEND,D3DBLEND_INVSRCALPHA);
    IDirect3DDevice8_GetBackBuffer(D,0,0,&bb); IDirect3DDevice8_CreateImageSurface(D,1920,1080,D3DFMT_X8R8G8B8,&fs); t0=ms();
    for(i=0;i<fr;i++){ IDirect3DDevice8_BeginScene(D); for(k=0;k<250;k++)op(); IDirect3DDevice8_EndScene(D);
      if(i%15==14||i==fr-1){ DWORD h=2166136261u; int y,x; IDirect3DDevice8_CopyRects(D,bb,NULL,0,fs,NULL); IDirect3DSurface8_LockRect(fs,&l,NULL,D3DLOCK_READONLY); for(y=0;y<1040;y++){ DWORD *q=(DWORD*)((BYTE*)l.pBits+y*l.Pitch); for(x=0;x<1920;x++)h=(h^(q[x]&0xffffff))*16777619u; } IDirect3DSurface8_UnlockRect(fs); hs[pass][i/15]=h; }
      IDirect3DDevice8_Present(D,NULL,NULL,NULL,NULL); }
    dt[pass]=data; fprintf(f,"%s: %.0f ms, data read back %08x, dynamic %d, characters %d\n",pass?"without waiting":"as before",ms()-t0,(unsigned)data,ndyn,({ int q,z=0; for(q=0;q<ndyn;q++)z+=dyn[q].keep&&dyn[q].vb; z; })); fflush(f); }
  for(i=0;i<=(fr-1)/15;i++){ fprintf(f," %08x/%08x",(unsigned)hs[0][i],(unsigned)hs[1][i]); if(hs[0][i]!=hs[1][i])bad++; } { DWORD m=0; for(i=0;i<ndyn;i++)m+=dyn[i].mem; for(i=0;i<3;i++)m+=ups[i].mem; fprintf(f,"\nring memory %d KB\n",(int)(m>>10)); } fprintf(f,"%s\n",bad||dt[0]!=dt[1]?"DIFFERENT":"SAME"); fclose(f); return 0; }
