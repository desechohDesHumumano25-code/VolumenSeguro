#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <stdlib.h>
#include <wchar.h>
#include "gain.h"
#include "aspecto.h"
static wchar_t vs_path[32768];
static HANDLE vs_mutex;
/* El último aviso, en los dos idiomas: así cambia al cambiar de idioma. */
static const wchar_t *notice_es=L"",*notice_en=L"";
const wchar_t *vs_notice(void){return tr(notice_es,notice_en);}
static void msg(const wchar_t *es,const wchar_t *en){notice_es=es;notice_en=en;}
static int read_cfg(void){
    DWORD a=GetFileAttributesW(vs_path);
    if(a==INVALID_FILE_ATTRIBUTES || (a&(FILE_ATTRIBUTE_DIRECTORY|FILE_ATTRIBUTE_REPARSE_POINT))) return -1;
    HANDLE f=CreateFileW(vs_path,GENERIC_READ,FILE_SHARE_READ|FILE_SHARE_WRITE|FILE_SHARE_DELETE,NULL,OPEN_EXISTING,FILE_FLAG_OPEN_REPARSE_POINT,NULL);
    if(f==INVALID_HANDLE_VALUE)return -1;
    char data[128]; DWORD n=0; BOOL ok=ReadFile(f,data,sizeof(data),&n,NULL);
    CloseHandle(f);
    return ok ? vs_decode(data,n) : -1;
}
static int write_gain(int db,int force){
    char data[128]; int n=vs_config(data,db);
    int old=vs_mutex ? read_cfg() : -1;
    if(n<0 || old<0){
       msg(L"No se tocó la configuración: falta el archivo propio o no es válido.",
          L"Settings untouched: the app's own file is missing or not valid."); return 0;
    }
    if(old==db&&!force)return 1;
    wchar_t temp[32768];
    if(wcslen(vs_path)+26>=32768) return 0;
    swprintf(temp,32768,L"%ls.%lu.tmp",vs_path,(unsigned long)GetCurrentProcessId());
    HANDLE f=CreateFileW(temp,GENERIC_WRITE,0,NULL,CREATE_NEW,FILE_ATTRIBUTE_NORMAL,NULL);
    if(f==INVALID_HANDLE_VALUE){msg(L"No se pudo escribir en esta carpeta. Usá una carpeta editable.",
          L"Couldn't write to this folder. Use a writable folder.");return 0;}
    DWORD got=0; BOOL ok=WriteFile(f,data,(DWORD)n,&got,NULL) && got==(DWORD)n && FlushFileBuffers(f);
    CloseHandle(f);
    if(!ok || read_cfg()<0 || !MoveFileExW(temp,vs_path,MOVEFILE_REPLACE_EXISTING|MOVEFILE_WRITE_THROUGH)){
        DeleteFileW(temp); msg(L"No se pudo guardar el refuerzo. El valor anterior puede seguir activo.",
          L"Couldn't save the boost. The previous value may still be active.");return 0;
    }
    if(read_cfg()!=db){msg(L"No se pudo verificar el archivo. Comprobá Equalizer APO.",
          L"Couldn't verify the file. Check Equalizer APO."); return 0;}
    return 1;
}
/* Otra copia de este programa espera, sin gastar nada, a que esta termine.
   Si termina de golpe, devuelve la ganancia a cero. Solo existe mientras hay refuerzo. */
static HANDLE guard;
static void start_guard(void){
    if(guard){
       if(WaitForSingleObject(guard,0)==WAIT_TIMEOUT)return;
       CloseHandle(guard);guard=NULL;
    }
    wchar_t app[32768],cmd[80];HANDLE self=NULL;
    DWORD len=GetModuleFileNameW(NULL,app,32768);
    if(!len||len>=32768)return;
    if(!DuplicateHandle(GetCurrentProcess(),GetCurrentProcess(),GetCurrentProcess(),&self,SYNCHRONIZE,TRUE,0))return;
    swprintf(cmd,80,L"VolumenSeguro.exe --guardia %llu",(unsigned long long)(UINT_PTR)self);
    STARTUPINFOW st={0};PROCESS_INFORMATION child={0};st.cb=sizeof(st);st.dwFlags=STARTF_FORCEOFFFEEDBACK;
    if(CreateProcessW(app,cmd,NULL,NULL,TRUE,0,NULL,NULL,&st,&child)){CloseHandle(child.hThread);guard=child.hProcess;}
    CloseHandle(self);
}
int vs_set(int db){if(db>0&&vs_mutex)start_guard();return write_gain(db,0);}
int vs_apply(int db){return write_gain(db,1);}
int vs_init(void){
    vs_mutex=CreateMutexW(NULL,FALSE,L"Local\\SaxVolumenSeguroPilot_v1");
    DWORD e=GetLastError();
    if(!vs_mutex || e==ERROR_ALREADY_EXISTS){ if(vs_mutex)CloseHandle(vs_mutex);vs_mutex=NULL;msg(L"Ya hay otra instancia de VolumenSeguro.",
          L"VolumenSeguro is already running."); return 0;}
    wchar_t dir[32768]; DWORD bytes=sizeof(dir);
    LSTATUS rc=RegGetValueW(HKEY_LOCAL_MACHINE,L"SOFTWARE\\EqualizerAPO",L"ConfigPath",RRF_RT_REG_SZ|RRF_SUBKEY_WOW6464KEY,NULL,dir,&bytes);
    if(rc!=ERROR_SUCCESS || wcslen(dir)>32600){
       msg(L"No se detectó Equalizer APO. Consultá el README.",
          L"Equalizer APO wasn't found. See the README.");return 0;}
    size_t len=wcslen(dir);if(!len)return 0;
    swprintf(vs_path,32768,L"%ls%lsVolumenSeguro\\VolumenSeguro.gain.txt",dir,dir[len-1]==L'\\'?L"":L"\\");
    if(read_cfg()<0){msg(L"Primero ejecutá Conectar APO.exe.",
          L"Run Conectar APO.exe first.");return 0;}
    return vs_set(0);
}
int vs_guard(const wchar_t *arg){
    wchar_t *tail;unsigned long long raw=wcstoull(arg,&tail,10);
    if(!raw||*tail)return 1;
    HANDLE parent=(HANDLE)(UINT_PTR)raw;
    DWORD w=WaitForSingleObject(parent,INFINITE);CloseHandle(parent);
    if(w!=WAIT_OBJECT_0)return 1;
    /* Si ya se abrió otra copia, ella misma empieza en cero y es la dueña del archivo. */
    for(int i=0;i<10&&!vs_mutex;i++){if(i)Sleep(50);if(vs_init())return 0;}
    for(int i=0;i<10&&vs_mutex;i++){Sleep(100);if(vs_set(0))return 0;}
    return 1;
}
