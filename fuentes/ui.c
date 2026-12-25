#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <dwmapi.h>
#include <commctrl.h>
#include <wchar.h>
#include "gain.h"
#include "aspecto.h"
extern int finish_setup(HINSTANCE,LPCWSTR);
extern int vs_init(void), vs_set(int), vs_guard(const wchar_t*);
extern const wchar_t *vs_notice(void);
enum {RESET=1,LANGUAGE=2,MODE=3,GAIN=20, UPDATE=100};
static HWND reset,language,mode,label,msg,slider;
static HBRUSH bg;
static HFONT font;
static int dpi=96;
typedef BOOL (WINAPI *CONTEXTFN)(HANDLE);
typedef UINT (WINAPI *DPIFN)(HWND);
typedef BOOL (WINAPI *ADJUSTFN)(LPRECT,DWORD,BOOL,DWORD,UINT);
/* Windows anterior a 10 no tiene estas funciones: ahí escala él, como antes. */
static void *user32(const char *name){return (void*)GetProcAddress(GetModuleHandleW(L"user32.dll"),name);}
static int px(int v){return MulDiv(v,dpi,96);}
static int n,active,ready,pending,failed;
typedef struct {COLORREF back,text,muted,low,mid,high,track,button,pressed,off,offtext;} LOOK;
static const LOOK looks[2]={
 {RGB(16,22,31),RGB(232,238,247),RGB(162,174,194),RGB(95,211,147),RGB(240,199,71),RGB(255,118,124),RGB(57,70,88),RGB(34,45,61),RGB(49,68,96),RGB(27,34,45),RGB(120,133,152)},
 {RGB(244,246,249),RGB(22,32,43),RGB(77,91,108),RGB(23,122,65),RGB(143,84,0),RGB(190,36,52),RGB(190,201,213),RGB(222,229,237),RGB(180,211,243),RGB(233,237,242),RGB(111,125,142)}};
static const LOOK *look=looks;
static COLORREF gaincolor(void){return !n?look->muted:n<=200?look->low:n<=400?look->mid:look->high;}
static HWND add(HWND w,LPCWSTR cl,LPCWSTR text,DWORD s,int id){
 return CreateWindowExW(0,cl,text,WS_CHILD|WS_VISIBLE|s,0,0,1,1,w,(HMENU)(INT_PTR)id,GetModuleHandleW(NULL),NULL);
}
static void place(HWND c,int x,int y,int width,int height){
 SendMessageW(c,WM_SETFONT,(WPARAM)font,FALSE);
 SetWindowPos(c,NULL,px(x),px(y),px(width),px(height),SWP_NOZORDER|SWP_NOACTIVATE);
}
static void scale(HWND w,int value){
 HFONT old=font;LOGFONTW f;dpi=value;
 GetObjectW(GetStockObject(DEFAULT_GUI_FONT),sizeof(f),&f);
 f.lfHeight=-px(11);f.lfWidth=0;font=CreateFontIndirectW(&f);
 place(label,12,7,226,18);place(slider,12,23,226,24);place(msg,12,87,226,35);
 place(reset,12,49,122,31);place(mode,138,49,56,31);place(language,198,49,40,31);
 if(old)DeleteObject(old);
 InvalidateRect(w,NULL,TRUE);
}
/* Coma decimal en español, punto en inglés. */
static void status(void){
 wchar_t s[48];
 if(!ready||failed){SetWindowTextW(msg,vs_notice());return;}
 swprintf(s,48,tr(L"Archivo guardado: +%d,%02d dB",L"File saved: +%d.%02d dB"),active/100,active%100);SetWindowTextW(msg,s);
}
static void show(void){
 wchar_t t[30];swprintf(t,30,tr(L"+%d,%02d dB",L"+%d.%02d dB"),n/100,n%100);SetWindowTextW(label,t);InvalidateRect(label,NULL,1);
 InvalidateRect(slider,NULL,FALSE);
 EnableWindow(reset,ready&&(active!=0||n!=0));
}
static int store_gain(int db){
 failed=!vs_set(db);
 if(!failed)active=db;
 status();return !failed;
}
/* Pone textos y colores según el idioma y el modo elegidos. */
static void dress(HWND w){
 BOOL dark=!vs_day();HBRUSH old=bg;
 look=&looks[!dark];bg=CreateSolidBrush(look->back);
 SetClassLongPtrW(w,GCLP_HBRBACKGROUND,(LONG_PTR)bg);if(old)DeleteObject(old);
 if(FAILED(DwmSetWindowAttribute(w,20,&dark,sizeof(dark))))DwmSetWindowAttribute(w,19,&dark,sizeof(dark));
 SetWindowTextW(slider,tr(L"Refuerzo en decibelios",L"Boost in decibels"));
 SetWindowTextW(reset,tr(L"Volver a 0 dB",L"Back to 0 dB"));
 SetWindowTextW(mode,dark?tr(L"Día",L"Day"):tr(L"Noche",L"Night"));
 SetWindowTextW(language,tr(L"EN",L"ES"));
 status();show();
 if(IsWindowVisible(w)){ /* Windows 10 no repinta la barra de título hasta que cambia de estado. */
   BOOL on=GetForegroundWindow()==w;SendMessageW(w,WM_NCACTIVATE,!on,0);SendMessageW(w,WM_NCACTIVATE,on,0);
 }
 RedrawWindow(w,NULL,NULL,RDW_ERASE|RDW_INVALIDATE|RDW_ALLCHILDREN);
}
static void cancel(HWND w){
 if(pending) KillTimer(w,UPDATE);
 pending=0;
}
static void flush(HWND w){
 cancel(w);
 if(ready&&n!=active)store_gain(n);
 show();
}
static LRESULT CALLBACK proc(HWND w,UINT m,WPARAM p,LPARAM l){
 switch(m){
 case WM_CREATE:
   label=add(w,L"STATIC",L"",SS_CENTER,0);
   slider=add(w,TRACKBAR_CLASSW,L"",TBS_NOTICKS|TBS_TRANSPARENTBKGND|WS_TABSTOP,GAIN);
   reset=add(w,L"BUTTON",L"",BS_OWNERDRAW|WS_TABSTOP,RESET);
   mode=add(w,L"BUTTON",L"",BS_OWNERDRAW|WS_TABSTOP,MODE);
   language=add(w,L"BUTTON",L"",BS_OWNERDRAW|WS_TABSTOP,LANGUAGE);
   msg=add(w,L"STATIC",L"",SS_LEFT,0);
   if(!label||!msg||!slider||!reset||!mode||!language)return -1;
   {DPIFN get=(DPIFN)user32("GetDpiForWindow");UINT v=get?get(w):96;scale(w,v?(int)v:96);}
   SendMessageW(slider,TBM_SETRANGE,TRUE,MAKELPARAM(0,VS_CAP));
   SendMessageW(slider,TBM_SETPAGESIZE,0,25);
   ready=vs_init();EnableWindow(slider,ready);dress(w);return 0;
 case 0x02E0:{ /* WM_DPICHANGED */
   const RECT *r=(const RECT*)l;scale(w,LOWORD(p));
   SetWindowPos(w,NULL,r->left,r->top,r->right-r->left,r->bottom-r->top,SWP_NOZORDER|SWP_NOACTIVATE);return 0;}
 case WM_CTLCOLORSTATIC:
   SetBkColor((HDC)p,look->back);SetTextColor((HDC)p,(HWND)l==label?gaincolor():look->muted);return (LRESULT)bg;
 case WM_HSCROLL:
   if(ready&&(HWND)l==slider){
      n=(int)SendMessageW(slider,TBM_GETPOS,0,0);
      show();
      if(LOWORD(p)==TB_ENDTRACK){flush(w);}
      else if(!pending&&n!=active){
         pending=SetTimer(w,UPDATE,110,NULL)!=0;
         if(!pending)flush(w);
      }
      return 0;
   }
   break;
 case WM_TIMER:if(p==UPDATE){if(pending)flush(w);return 0;}break;
 case WM_NOTIFY:{
   NMHDR *h=(NMHDR*)l;
   if(h && h->hwndFrom==slider && h->code==NM_CUSTOMDRAW){
      NMCUSTOMDRAW *d=(NMCUSTOMDRAW*)l;
      if(d->dwDrawStage==CDDS_PREPAINT){
         RECT a,t,r;GetClientRect(slider,&r);
         FillRect(d->hdc,&r,bg);
         SendMessageW(slider,TBM_GETCHANNELRECT,0,(LPARAM)&a);
         SendMessageW(slider,TBM_GETTHUMBRECT,0,(LPARAM)&t);
         LONG mid=(t.top+t.bottom)/2, x=(t.left+t.right)/2;
         a.top=mid-px(3); a.bottom=mid+px(3);
         HBRUSH track=CreateSolidBrush(look->track);FillRect(d->hdc,&a,track);DeleteObject(track);
         HBRUSH accent=CreateSolidBrush(ready?gaincolor():look->muted);
         RECT fill=a;fill.right=x;
         if(fill.right>fill.left)FillRect(d->hdc,&fill,accent);
         HGDIOBJ old=SelectObject(d->hdc,accent),pen=SelectObject(d->hdc,GetStockObject(NULL_PEN));
         Ellipse(d->hdc,x-px(6),mid-px(6),x+px(6),mid+px(6));SelectObject(d->hdc,pen);SelectObject(d->hdc,old);DeleteObject(accent);
         if(GetFocus()==slider){InflateRect(&r,-1,-1);DrawFocusRect(d->hdc,&r);}
         return CDRF_SKIPDEFAULT;
      }
   }
   break;}
 case WM_DRAWITEM:{
   const DRAWITEMSTRUCT *i=(const DRAWITEMSTRUCT*)l;
   if(i->CtlType!=ODT_BUTTON)return FALSE;
   int disabled=(i->itemState&ODS_DISABLED)!=0,pressed=(i->itemState&ODS_SELECTED)!=0;
   COLORREF fill=disabled?look->off:pressed?look->pressed:look->button;
   HBRUSH b=CreateSolidBrush(fill);FillRect(i->hDC,&i->rcItem,b);DeleteObject(b);
   RECT rc=i->rcItem;wchar_t t[40];GetWindowTextW(i->hwndItem,t,40);
   SetBkMode(i->hDC,TRANSPARENT);SetTextColor(i->hDC,disabled?look->offtext:look->text);
   HGDIOBJ prev=SelectObject(i->hDC,font);
   DrawTextW(i->hDC,t,-1,&rc,DT_CENTER|DT_VCENTER|DT_SINGLELINE);
   SelectObject(i->hDC,prev);
   if((i->itemState&ODS_FOCUS)&&!disabled){InflateRect(&rc,-3,-3);DrawFocusRect(i->hDC,&rc);}
   return TRUE;}
 case WM_COMMAND:
   if(HIWORD(p)!=BN_CLICKED)break;
   if(LOWORD(p)==LANGUAGE){vs_look_set(L"English",!vs_english());dress(w);return 0;}
   if(LOWORD(p)==MODE){vs_look_set(L"Day",!vs_day());dress(w);return 0;}
   if(!ready)break;
   switch(LOWORD(p)){
   case RESET:cancel(w);if(store_gain(0)){n=0;SendMessageW(slider,TBM_SETPOS,TRUE,0);}break;
   default:break;
   }
   show();return 0;
 case WM_CLOSE:
   cancel(w);
   if(ready) (void)vs_set(0);
   DestroyWindow(w);return 0;
 case WM_ENDSESSION:if(p&&ready){cancel(w);vs_set(0);}return 0;
 case WM_DESTROY:PostQuitMessage(0);return 0;
 }
 return DefWindowProcW(w,m,p,l);
}
int WINAPI wWinMain(HINSTANCE h,HINSTANCE prev,PWSTR args,int cmd){
 (void)prev;
 if(wcsncmp(args,L"--guardia ",10)==0)return vs_guard(args+10);
 if(wcsncmp(args,L"--fin ",6)==0)return finish_setup(h,args+6);
 {CONTEXTFN aware=(CONTEXTFN)user32("SetProcessDpiAwarenessContext");if(aware&&user32("GetDpiForWindow"))aware((HANDLE)(INT_PTR)-4);}
 INITCOMMONCONTROLSEX init={sizeof(init),ICC_BAR_CLASSES};if(!InitCommonControlsEx(&init))return 1;
 WNDCLASSW c={0};c.hInstance=h;c.lpfnWndProc=proc;c.hCursor=LoadCursorW(NULL,IDC_ARROW);c.lpszClassName=L"SaxVolumenSeguroCompacto";
 c.hIcon=LoadIconW(h,MAKEINTRESOURCEW(101));
 if(!RegisterClassW(&c))return 1;
 DWORD s=WS_OVERLAPPED|WS_CAPTION|WS_SYSMENU|WS_MINIMIZEBOX;
 HWND w=CreateWindowExW(WS_EX_CONTROLPARENT,c.lpszClassName,L"VolumenSeguro",s,CW_USEDEFAULT,CW_USEDEFAULT,260,160,NULL,NULL,h,NULL);
 if(!w)return 1;
 RECT r={0,0,px(250),px(126)};ADJUSTFN adjust=(ADJUSTFN)user32("AdjustWindowRectExForDpi");
 if(!adjust||!adjust(&r,s,FALSE,WS_EX_CONTROLPARENT,(UINT)dpi))AdjustWindowRect(&r,s,FALSE);
 SetWindowPos(w,NULL,0,0,r.right-r.left,r.bottom-r.top,SWP_NOMOVE|SWP_NOZORDER|SWP_NOACTIVATE);
 ShowWindow(w,cmd);
 MSG m;int ret;
 while((ret=GetMessageW(&m,NULL,0,0))>0){if(!IsDialogMessageW(w,&m)){TranslateMessage(&m);DispatchMessageW(&m);}}
 UnregisterClassW(c.lpszClassName,h);DeleteObject(bg);DeleteObject(font);
 return ret<0?1:(int)m.wParam;
}
