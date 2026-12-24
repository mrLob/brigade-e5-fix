/* test programs: an error ends the program with a line in its log, never with a Wine error window */
static FILE *nw; static LONG CALLBACK nwh(EXCEPTION_POINTERS *e){ DWORD c=e->ExceptionRecord->ExceptionCode; if(c!=0xc0000005&&c!=0xc00000fd&&c!=0xc000001d&&c!=0xc0000094)return EXCEPTION_CONTINUE_SEARCH;
  if(nw){ fprintf(nw,"CRASHED %lx at %lx\ndone\n",c,e->ContextRecord->Eip); fflush(nw); } TerminateProcess(GetCurrentProcess(),9); return 0; }
static void nowin(FILE *f){ nw=f; SetErrorMode(SEM_NOGPFAULTERRORBOX|SEM_FAILCRITICALERRORS); AddVectoredExceptionHandler(1,nwh); }
