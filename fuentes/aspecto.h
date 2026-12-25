#ifndef VS_ASPECTO_H
#define VS_ASPECTO_H
/* Idioma y modo, recordados en HKCU\Software\VolumenSeguro. La primera vez: el idioma de Windows y modo noche. */
#include <windows.h>
#ifndef VS_KEY
#define VS_KEY L"Software\\VolumenSeguro"
#endif
static inline int vs_look(const wchar_t *name,int first){
 DWORD v=0,size=sizeof(v);
 return RegGetValueW(HKEY_CURRENT_USER,VS_KEY,name,RRF_RT_REG_DWORD,NULL,&v,&size)==ERROR_SUCCESS&&v<2?(int)v:first;
}
static inline void vs_look_set(const wchar_t *name,int v){
 DWORD d=(DWORD)v;RegSetKeyValueW(HKEY_CURRENT_USER,VS_KEY,name,REG_DWORD,&d,sizeof(d));
}
static inline int vs_english(void){return vs_look(L"English",PRIMARYLANGID(GetUserDefaultUILanguage())!=LANG_SPANISH);}
static inline int vs_day(void){return vs_look(L"Day",0);}
static inline const wchar_t *tr(const wchar_t *es,const wchar_t *en){return vs_english()?en:es;}
#endif
