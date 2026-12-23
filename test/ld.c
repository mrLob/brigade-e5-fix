#include <windows.h>
#include <stdio.h>
char room[0x560000];
int main(int c,char**v){ HMODULE h=LoadLibraryA("jt.dll"); int(*r)(int,char**)=(void*)GetProcAddress(h,"run"); if(!r){printf("no dll %lu\n",GetLastError());return 3;} room[0]=1; return r(c,v); }
