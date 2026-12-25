#define WIN32_LEAN_AND_MEAN
#define COBJMACROS
#include <windows.h>
#include <shobjidl.h>
#include <shellapi.h>
#include <wchar.h>
#include <stdlib.h>
#include "aspecto.h"
#define N 4096
#ifndef FOFX_RECYCLEONDELETE
#define FOFX_RECYCLEONDELETE 0x00080000
#endif
static int recycled;
static HWND name_label;
static HBRUSH backdrop;
static HFONT big,font;
static int dpi=96;
static int px(int v){return MulDiv(v,dpi,96);}
static COLORREF bgc=RGB(18,25,37),textc=RGB(232,240,254),namec=RGB(75,223,250);
static LPCWSTR disposition;
static int to_bin(const wchar_t *file){
 DWORD attr=GetFileAttributesW(file);
 if(attr==INVALID_FILE_ATTRIBUTES||attr&(FILE_ATTRIBUTE_DIRECTORY|FILE_ATTRIBUTE_REPARSE_POINT))return 0;
 wchar_t volume[N];SHQUERYRBINFO recycle={0};recycle.cbSize=sizeof(recycle);
 if(!GetVolumePathNameW(file,volume,N)||GetDriveTypeW(volume)!=DRIVE_FIXED||FAILED(SHQueryRecycleBinW(volume,&recycle)))return 0;
 HRESULT com=CoInitializeEx(NULL,COINIT_APARTMENTTHREADED);
 if(FAILED(com))return 0;
 IFileOperation *op=NULL;IShellItem *item=NULL;BOOL aborted=TRUE;
 HRESULT hr=CoCreateInstance(&CLSID_FileOperation,NULL,CLSCTX_INPROC_SERVER,&IID_IFileOperation,(void**)&op);
 if(SUCCEEDED(hr))hr=IFileOperation_SetOperationFlags(op,FOFX_RECYCLEONDELETE|FOF_ALLOWUNDO|FOF_WANTNUKEWARNING|FOF_SILENT|FOF_NOERRORUI|FOF_NO_CONNECTED_ELEMENTS);
 if(SUCCEEDED(hr))hr=SHCreateItemFromParsingName(file,NULL,&IID_IShellItem,(void**)&item);
 if(SUCCEEDED(hr))hr=IFileOperation_DeleteItem(op,item,NULL);
 if(SUCCEEDED(hr))hr=IFileOperation_PerformOperations(op);
 if(SUCCEEDED(hr))hr=IFileOperation_GetAnyOperationsAborted(op,&aborted);
 if(item)IShellItem_Release(item);
 if(op)IFileOperation_Release(op);
 CoUninitialize();
 if(FAILED(hr)||aborted)return 0;
 DWORD after=GetFileAttributesW(file);
 return after==INVALID_FILE_ATTRIBUTES&&GetLastError()==ERROR_FILE_NOT_FOUND;
}
static HWND ctl(HWND w,LPCWSTR c,LPCWSTR s,int x,int y,int cx,int cy,int id,DWORD flags){
 HWND k=CreateWindowExW(0,c,s,WS_CHILD|WS_VISIBLE|flags,px(x),px(y),px(cx),px(cy),w,(HMENU)(INT_PTR)id,GetModuleHandleW(NULL),NULL);
 if(k)SendMessageW(k,WM_SETFONT,(WPARAM)font,TRUE);
 return k;
}
static LRESULT CALLBACK panel(HWND w,UINT m,WPARAM p,LPARAM l){
 switch(m){
   case WM_CREATE:
      ctl(w,L"STATIC",tr(L"Conexión guardada. A partir de ahora abrí solo:",L"Connection saved. From now on, open only:"),18,18,308,22,0,0);
      name_label=ctl(w,L"STATIC",L"VolumenSeguro.exe",18,45,308,31,0,0);
      if(name_label&&big)SendMessageW(name_label,WM_SETFONT,(WPARAM)big,TRUE);
      ctl(w,L"STATIC",disposition,18,86,315,31,0,0);
      SetFocus(ctl(w,L"BUTTON",tr(L"Listo",L"Done"),234,120,94,30,1,WS_TABSTOP|BS_DEFPUSHBUTTON));return 0;
   case WM_CTLCOLORSTATIC:
      SetBkColor((HDC)p,bgc);SetTextColor((HDC)p,(HWND)l==name_label?namec:textc);return (LRESULT)backdrop;
   case WM_COMMAND:if(LOWORD(p)==1){DestroyWindow(w);return 0;}break;
   case WM_DESTROY:PostQuitMessage(0);return 0;
 }
 return DefWindowProcW(w,m,p,l);
}
int finish_setup(HINSTANCE h,LPCWSTR arg){
 wchar_t *tail;unsigned long long raw=wcstoull(arg,&tail,10);
 if(!raw||*tail!=' ')return 1;
 unsigned long long ack=wcstoull(tail+1,&tail,10);
 if(!ack||*tail)return 1;
 HANDLE joined=(HANDLE)(UINT_PTR)ack;
 HANDLE parent=(HANDLE)(UINT_PTR)raw;
 wchar_t image[N],own[N];DWORD size=N;
 if(!QueryFullProcessImageNameW(parent,0,image,&size)||!GetModuleFileNameW(NULL,own,N)){CloseHandle(parent);return 1;}
 wchar_t *name=wcsrchr(own,L'\\');
 if(!name||name-own>N-32){CloseHandle(parent);return 1;}
 lstrcpyW(name+1,L"Conectar APO.exe");
 if(_wcsicmp(own,image)){CloseHandle(parent);return 1;}
 SetEvent(joined);CloseHandle(joined);
 if(WaitForSingleObject(parent,8000)==WAIT_OBJECT_0)recycled=to_bin(own);
 CloseHandle(parent);
 disposition=recycled?tr(L"El conector ya está en la papelera.",L"The connector is now in the Recycle Bin."):tr(L"No se pudo reciclar el conector; podés dejarlo donde está.",L"Couldn't recycle the connector; you can leave it where it is.");
 if(vs_day()){bgc=RGB(244,246,249);textc=RGB(22,32,43);namec=RGB(0,98,140);}
 backdrop=CreateSolidBrush(bgc);
 SetProcessDPIAware();
 HDC screen=GetDC(NULL);if(screen){dpi=GetDeviceCaps(screen,LOGPIXELSX);ReleaseDC(NULL,screen);}
 LOGFONTW f;GetObjectW(GetStockObject(DEFAULT_GUI_FONT),sizeof(f),&f);f.lfHeight=-px(11);f.lfWidth=0;font=CreateFontIndirectW(&f);
 big=CreateFontW(-px(24),0,0,0,FW_BOLD,0,0,0,DEFAULT_CHARSET,OUT_DEFAULT_PRECIS,CLIP_DEFAULT_PRECIS,CLEARTYPE_QUALITY,FF_DONTCARE,L"Segoe UI");
 WNDCLASSW wc={0};wc.hInstance=h;wc.lpfnWndProc=panel;wc.hbrBackground=backdrop;wc.hCursor=LoadCursorW(NULL,IDC_ARROW);wc.lpszClassName=L"VSFinConexion";
 if(!RegisterClassW(&wc))return 1;
 HWND w=CreateWindowExW(0,wc.lpszClassName,tr(L"VolumenSeguro · Listo",L"VolumenSeguro · Done"),WS_CAPTION|WS_SYSMENU,CW_USEDEFAULT,CW_USEDEFAULT,px(365),px(202),NULL,NULL,h,NULL);
 if(!w)return 1;
 ShowWindow(w,SW_SHOWNORMAL);MSG m;
 while(GetMessageW(&m,NULL,0,0)>0){if(!IsDialogMessageW(w,&m)){TranslateMessage(&m);DispatchMessageW(&m);}}
 UnregisterClassW(wc.lpszClassName,h);if(big)DeleteObject(big);if(font)DeleteObject(font);if(backdrop)DeleteObject(backdrop);return 0;
}
