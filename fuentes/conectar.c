#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <aclapi.h>
#include <sddl.h>
#include <shellapi.h>
#include <stdio.h>
#include <wchar.h>
#include <string.h>
#include "gain.h"
#include "aspecto.h"
#define N 4096
static const char block[]="\r\n# BEGIN VOLUMENSEGURO\r\nDevice: all\r\nStage: post-mix\r\nChannel: all\r\nInclude: VolumenSeguro\\VolumenSeguro.gain.txt\r\n# END VOLUMENSEGURO\r\n";
static int done(const wchar_t *s,int code){
 MessageBoxW(NULL,s,tr(L"Conectar Equalizer APO · VolumenSeguro",L"Connect Equalizer APO · VolumenSeguro"),MB_OK|(code?MB_ICONWARNING:MB_ICONINFORMATION));
 return code;
}
static int reg(const wchar_t *key,const wchar_t *name,wchar_t buf[N]){
 DWORD bytes=N*sizeof(*buf);
 return RegGetValueW(HKEY_LOCAL_MACHINE,key,name,RRF_RT_REG_SZ|RRF_SUBKEY_WOW6464KEY,NULL,buf,&bytes)==ERROR_SUCCESS;
}
static int plain(const wchar_t *p,int directory){
 DWORD a=GetFileAttributesW(p);
 return a!=INVALID_FILE_ATTRIBUTES && !(a&FILE_ATTRIBUTE_REPARSE_POINT) && !!(a&FILE_ATTRIBUTE_DIRECTORY)==directory;
}
static int save(const wchar_t *path,const char *data,DWORD size){
 HANDLE h=CreateFileW(path,GENERIC_WRITE,0,NULL,CREATE_NEW,FILE_ATTRIBUTE_NORMAL,NULL);
 if(h==INVALID_HANDLE_VALUE)return 0;
 DWORD n=0;BOOL ok=WriteFile(h,data,size,&n,NULL)&&n==size&&FlushFileBuffers(h);
 CloseHandle(h);if(!ok)DeleteFileW(path);return ok;
}
static int grant(const wchar_t *folder,PSID sid){
 PACL old=NULL,updated=NULL;PSECURITY_DESCRIPTOR d=NULL;
 DWORD r=GetNamedSecurityInfoW(folder,SE_FILE_OBJECT,DACL_SECURITY_INFORMATION,NULL,NULL,&old,NULL,&d);
 if(r==ERROR_SUCCESS && !old)r=ERROR_INVALID_ACL;
 if(r==ERROR_SUCCESS){
   EXPLICIT_ACCESSW e={0};
   e.grfAccessPermissions=FILE_GENERIC_READ|FILE_GENERIC_WRITE|FILE_GENERIC_EXECUTE|DELETE|FILE_DELETE_CHILD;
   e.grfAccessMode=GRANT_ACCESS;e.grfInheritance=SUB_CONTAINERS_AND_OBJECTS_INHERIT;
   BuildTrusteeWithSidW(&e.Trustee,sid);
   r=SetEntriesInAclW(1,&e,old,&updated);
   if(r==ERROR_SUCCESS)r=SetNamedSecurityInfoW((LPWSTR)folder,SE_FILE_OBJECT,DACL_SECURITY_INFORMATION,NULL,NULL,updated,NULL);
 }
 if(d)LocalFree(d);
 if(updated)LocalFree(updated);
 return r==ERROR_SUCCESS;
}
static int elevated(void){
 HANDLE tok;TOKEN_ELEVATION e;DWORD size=0;
 if(!OpenProcessToken(GetCurrentProcess(),TOKEN_QUERY,&tok))return 0;
 BOOL r=GetTokenInformation(tok,TokenElevation,&e,sizeof(e),&size);CloseHandle(tok);
 return r&&e.TokenIsElevated;
}
static int finish(void){
 wchar_t app[N];if(!GetModuleFileNameW(NULL,app,N))return done(tr(L"Conexión lista. Abrí VolumenSeguro.exe.",L"Connection ready. Open VolumenSeguro.exe."),0);
 wchar_t *name=wcsrchr(app,L'\\');
 if(!name || name-app>N-30)return done(tr(L"Conexión lista. Abrí VolumenSeguro.exe.",L"Connection ready. Open VolumenSeguro.exe."),0);
 lstrcpyW(name+1,L"VolumenSeguro.exe");
 HANDLE process;
 if(!DuplicateHandle(GetCurrentProcess(),GetCurrentProcess(),GetCurrentProcess(),&process,SYNCHRONIZE|PROCESS_QUERY_LIMITED_INFORMATION,TRUE,0))
    return done(tr(L"Conexión lista. Abrí VolumenSeguro.exe.",L"Connection ready. Open VolumenSeguro.exe."),0);
 SECURITY_ATTRIBUTES sa={sizeof(sa),NULL,TRUE};HANDLE handshake=CreateEventW(&sa,TRUE,FALSE,NULL);
 if(!handshake){CloseHandle(process);return done(tr(L"Conexión lista. Abrí VolumenSeguro.exe.",L"Connection ready. Open VolumenSeguro.exe."),0);}
 wchar_t command[N+80];swprintf(command,N+80,L"\"%ls\" --fin %llu %llu",app,(unsigned long long)(UINT_PTR)process,(unsigned long long)(UINT_PTR)handshake);
 STARTUPINFOW st={0};st.cb=sizeof(st);PROCESS_INFORMATION child;
 BOOL created=CreateProcessW(app,command,NULL,NULL,TRUE,0,NULL,NULL,&st,&child);CloseHandle(process);
 if(!created){CloseHandle(handshake);return done(tr(L"Conexión lista. Abrí VolumenSeguro.exe. El conector se conservó.",L"Connection ready. Open VolumenSeguro.exe. The connector was kept."),0);}
 HANDLE waiting[]={handshake,child.hProcess};
 DWORD signal=WaitForMultipleObjects(2,waiting,FALSE,4000);
 CloseHandle(handshake);CloseHandle(child.hThread);CloseHandle(child.hProcess);
 if(signal!=WAIT_OBJECT_0)return done(tr(L"Conexión lista. Abrí VolumenSeguro.exe. El conector se conservó.",L"Connection ready. Open VolumenSeguro.exe. The connector was kept."),0);
 return 0;
}
static int config_path(wchar_t base[N]){
 if(!reg(L"SOFTWARE\\EqualizerAPO",L"ConfigPath",base))return 0;
 for(wchar_t *p=base;*p;p++)if(*p==L'/')*p=L'\\';
 size_t n=wcslen(base);
 while(n>3&&base[n-1]==L'\\')base[--n]=0;
 if(n<=3||n>N-100||base[1]!=L':'||base[2]!=L'\\'||
     !((base[0]>=L'A'&&base[0]<=L'Z')||(base[0]>=L'a'&&base[0]<=L'z')))return 0;
 wchar_t root[]={base[0],L':',L'\\',0};
 if(GetDriveTypeW(root)!=DRIVE_FIXED)return 0;
 wchar_t full[N];DWORD k=GetFullPathNameW(base,N,full,NULL);
 if(k==0||k>=N||wcscmp(base,full))return 0;
 for(wchar_t *p=base+3;*p;p++)if(*p==L'\\'){
    *p=0;int ok=plain(base,1);*p=L'\\';if(!ok)return 0;
 }
 return plain(base,1);
}
static int default_path(const wchar_t *base){
 wchar_t pf[N], expected[N];
 if(!reg(L"SOFTWARE\\Microsoft\\Windows\\CurrentVersion",L"ProgramFilesDir",pf)||wcslen(pf)>N-100)return 0;
 swprintf(expected,N,L"%ls\\EqualizerAPO\\config",pf);
 return _wcsicmp(base,expected)==0;
}
static int link_ap(PSID sid);
static int start(const wchar_t *self){
 wchar_t base[N];
 if(!config_path(base))return done(tr(L"No se pudo verificar la carpeta activa de Equalizer APO. No se cambió nada. Revisá la conexión manual del README.",L"Couldn't verify the active Equalizer APO folder. Nothing was changed. See the manual connection in the README."),1);
 if(!default_path(base)){
   if(elevated())return done(tr(L"Para una carpeta personalizada, abrí Conectar APO normalmente, sin Ejecutar como administrador.",L"For a custom folder, open Conectar APO normally, without Run as administrator."),1);
   return link_ap(NULL)?1:finish();
 }
 HANDLE tok; wchar_t *sid=NULL; DWORD size=0;
 if(!OpenProcessToken(GetCurrentProcess(),TOKEN_QUERY,&tok))return done(tr(L"No se pudo identificar tu cuenta.",L"Couldn't identify your account."),1);
 GetTokenInformation(tok,TokenUser,NULL,0,&size);
 TOKEN_USER *u=LocalAlloc(LPTR,size);
 BOOL have=u&&GetTokenInformation(tok,TokenUser,u,size,&size)&&ConvertSidToStringSidW(u->User.Sid,&sid);
 CloseHandle(tok);if(u)LocalFree(u);
 if(!have)return done(tr(L"No se pudo identificar tu cuenta.",L"Couldn't identify your account."),1);
 wchar_t args[256];swprintf(args,256,L"--link %ls",sid);LocalFree(sid);
 SHELLEXECUTEINFOW si={0};si.cbSize=sizeof(si);si.fMask=SEE_MASK_NOCLOSEPROCESS;
 si.lpVerb=L"runas";si.lpFile=self;si.lpParameters=args;si.nShow=SW_SHOWNORMAL;
 if(!ShellExecuteExW(&si)||!si.hProcess)return done(tr(L"No se autorizó la conexión. No se cambió la configuración.",L"The connection wasn't authorized. Settings weren't changed."),1);
 DWORD code=1;
 WaitForSingleObject(si.hProcess,INFINITE);
 GetExitCodeProcess(si.hProcess,&code);CloseHandle(si.hProcess);
 if(code)return 1;
 return finish();
}
static int link_ap(PSID sid){
 wchar_t base[N],cfg[N],sub[N],gain[N],tmp[N],backup[N];
 if(!config_path(base))return done(tr(L"No se pudo verificar la carpeta activa de Equalizer APO. No se cambió nada.",L"Couldn't verify the active Equalizer APO folder. Nothing was changed."),1);
 if((sid&&!default_path(base))||(!sid&&(default_path(base)||elevated())))
   return done(tr(L"Cambió la ubicación o el permiso de APO. No se cambió nada.",L"APO's location or permission changed. Nothing was changed."),1);
 if(!sid){
   HANDLE d=CreateFileW(base,FILE_ADD_FILE|FILE_ADD_SUBDIRECTORY|FILE_DELETE_CHILD,
      FILE_SHARE_READ|FILE_SHARE_WRITE|FILE_SHARE_DELETE,NULL,OPEN_EXISTING,
      FILE_FLAG_BACKUP_SEMANTICS|FILE_FLAG_OPEN_REPARSE_POINT,NULL);
   if(d==INVALID_HANDLE_VALUE)return done(tr(L"La carpeta personalizada de APO no permite escribir con tu cuenta. No se cambió nada. Usá la conexión manual del README.",L"Your account can't write to APO's custom folder. Nothing was changed. Use the manual connection in the README."),1);
   CloseHandle(d);
 }
 swprintf(cfg,N,L"%ls\\config.txt",base);swprintf(sub,N,L"%ls\\VolumenSeguro",base);
 swprintf(gain,N,L"%ls\\VolumenSeguro.gain.txt",sub);
 if(!plain(cfg,0))return done(tr(L"No hay un config.txt normal. No se cambió nada.",L"There is no regular config.txt. Nothing was changed."),1);
 HANDLE h=CreateFileW(cfg,GENERIC_READ,FILE_SHARE_READ,NULL,OPEN_EXISTING,FILE_ATTRIBUTE_NORMAL,NULL);
 if(h==INVALID_HANDLE_VALUE)return done(tr(L"Cerrá el editor de Equalizer APO y reintentá.",L"Close the Equalizer APO editor and try again."),1);
 DWORD len=GetFileSize(h,NULL),got=0,cap=1024*1024;
 char *old=len<=cap?LocalAlloc(LPTR,len+sizeof(block)+1):NULL;
 BOOL ok=old&&ReadFile(h,old,len,&got,NULL)&&got==len;
 if(!ok||memchr(old,0,len)||(len&&!MultiByteToWideChar(CP_UTF8,MB_ERR_INVALID_CHARS,old,(int)len,NULL,0))){
   CloseHandle(h);if(old)LocalFree(old);
   return done(tr(L"El formato del perfil no se reconoce. Usá el procedimiento manual.",L"The profile format isn't recognized. Use the manual steps."),1);
 }
 char *tag=strstr(old,"# BEGIN VOLUMENSEGURO");
 int present=tag&&strstr(old,block+2)==tag;
 if((tag&&!present)||(!tag&&strstr(old,"Include: VolumenSeguro\\VolumenSeguro.gain.txt"))){
   CloseHandle(h);LocalFree(old);return done(tr(L"Ya hay una conexión distinta. Revisá el perfil en el editor de APO.",L"A different connection already exists. Check the profile in the APO editor."),1);
 }
 DWORD a=GetFileAttributesW(sub);
 if(a==INVALID_FILE_ATTRIBUTES){
   char data[128];int count=vs_config(data,0);
   if(!CreateDirectoryW(sub,NULL)||!save(gain,data,(DWORD)count)){
      CloseHandle(h);LocalFree(old);return done(tr(L"No pude crear la carpeta de VolumenSeguro.",L"Couldn't create the VolumenSeguro folder."),1);}
 }else{
   DWORD k=0;char data[128];
   HANDLE g=plain(sub,1)&&plain(gain,0)?CreateFileW(gain,GENERIC_READ,FILE_SHARE_READ,NULL,OPEN_EXISTING,FILE_ATTRIBUTE_NORMAL,NULL):INVALID_HANDLE_VALUE;
   int owned=g!=INVALID_HANDLE_VALUE&&ReadFile(g,data,sizeof(data),&k,NULL)&&vs_decode(data,k)>=0;
   if(g!=INVALID_HANDLE_VALUE)CloseHandle(g);
   if(!owned){CloseHandle(h);LocalFree(old);return done(tr(L"La carpeta existente no parece de VolumenSeguro; no la modifiqué.",L"The existing folder doesn't look like VolumenSeguro's; I didn't change it."),1);}
 }
 if(!sid){
   HANDLE g=CreateFileW(gain,GENERIC_READ|DELETE,FILE_SHARE_READ|FILE_SHARE_WRITE|FILE_SHARE_DELETE,
        NULL,OPEN_EXISTING,FILE_FLAG_OPEN_REPARSE_POINT,NULL);
   HANDLE d=CreateFileW(sub,FILE_ADD_FILE,FILE_SHARE_READ|FILE_SHARE_WRITE|FILE_SHARE_DELETE,
        NULL,OPEN_EXISTING,FILE_FLAG_BACKUP_SEMANTICS|FILE_FLAG_OPEN_REPARSE_POINT,NULL);
   if(g!=INVALID_HANDLE_VALUE)CloseHandle(g);
   if(d!=INVALID_HANDLE_VALUE)CloseHandle(d);
   if(g==INVALID_HANDLE_VALUE||d==INVALID_HANDLE_VALUE)
      {CloseHandle(h);LocalFree(old);return done(tr(L"Tu cuenta no puede modificar el archivo de refuerzo. El conector se conservó. Revisá el README.",L"Your account can't change the boost file. The connector was kept. See the README."),1);}
 }
 if(!present){
   DWORD pid=GetCurrentProcessId();unsigned long long ts=GetTickCount64();
   swprintf(tmp,N,L"%ls\\VS-%lu-%llu.tmp",base,(unsigned long)pid,ts);
   swprintf(backup,N,L"%ls\\config.antes-volumenseguro-%lu-%llu.bak",base,(unsigned long)pid,ts);
   memcpy(old+len,block,sizeof(block)-1);
   ok=save(tmp,old,len+(DWORD)sizeof(block)-1);
   CloseHandle(h);LocalFree(old);
   if(!ok||!ReplaceFileW(cfg,tmp,backup,0,NULL,NULL)){
      if(ok)DeleteFileW(tmp);
      return done(tr(L"No se guardó el perfil. Cerrá el editor de APO y reintentá.",L"The profile wasn't saved. Close the APO editor and try again."),1);
   }
 }else{CloseHandle(h);LocalFree(old);}
 if(sid&&!grant(sub,sid))return done(tr(L"El enlace está en el perfil, pero falta el permiso de escritura de tu cuenta. Reintentá Conectar.",L"The link is in the profile, but your account still lacks write permission. Run Conectar APO again."),1);
 return 0;
}
int WINAPI wWinMain(HINSTANCE h,HINSTANCE prev,PWSTR cmd,int show){
 (void)h;(void)prev;(void)show;
 int argc=0;wchar_t **argv=CommandLineToArgvW(GetCommandLineW(),&argc);
 if(!argv)return 1;
 if(!cmd[0]||argc==1){int r=start(argv[0]);LocalFree(argv);return r;}
 PSID sid=NULL;
 if(argc!=3||wcscmp(argv[1],L"--link")||!elevated()||wcslen(argv[2])>185||wcsncmp(argv[2],L"S-1-5-21-",9)||
   !ConvertStringSidToSidW(argv[2],&sid)){
   LocalFree(argv);return done(tr(L"Conexión sin autorización o cuenta no compatible. Usá el README.",L"Connection not authorized, or unsupported account. See the README."),1);
 }
 int r=link_ap(sid);LocalFree(sid);LocalFree(argv);return r;
}
