#define UNICODE
#define _UNICODE
#include <windows.h>
#include <mmsystem.h>
#include <vector>
#include <cstring>
#pragma comment(lib,"winmm.lib")
#include <xinput.h>
#include <string>
#include <cmath>
#include <gdiplus.h>
#pragma comment(lib,"gdiplus.lib")
#pragma comment(lib,"xinput.lib")
static HWND window;
#include <wrl.h>
#include <WebView2.h>
#include <shlobj.h>
#pragma comment(lib,"ole32.lib")
#pragma comment(lib,"shell32.lib")
using Microsoft::WRL::Callback;
using Microsoft::WRL::ComPtr;
static HWND bar=nullptr, controls[5]={};
static bool browsing=false, pending=false;
static ComPtr<ICoreWebView2Controller> controller;
static ComPtr<ICoreWebView2> web;
static void browserLayout(){
 RECT r;GetClientRect(window,&r);
 if(!bar)return;
 MoveWindow(bar,0,0,r.right,42,TRUE);
 for(int i=0;i<4;i++)MoveWindow(controls[i],i*70,4,68,34,TRUE);
 MoveWindow(controls[4],282,4,r.right>360?r.right-360:1,34,TRUE);
 HWND go=GetDlgItem(bar,106);MoveWindow(go,r.right-76,4,72,34,TRUE);
 if(controller){RECT bounds={0,42,r.right,r.bottom};controller->put_Bounds(bounds);}
}
static void navigate(){
 if(!web)return;
 wchar_t value[4096]={};GetWindowTextW(controls[4],value,4096);
 std::wstring url=value;
 if(url.empty())return;
 if(url.find(L"://")==std::wstring::npos)url=L"https://"+url;
 if(url.rfind(L"https://",0)==0||url.rfind(L"http://",0)==0)web->Navigate(url.c_str());
}
static void closeBrowser(){
 browsing=false;ShowWindow(bar,SW_HIDE);
 if(controller)controller->put_IsVisible(FALSE);
 SetFocus(window);InvalidateRect(window,nullptr,FALSE);
}
static LRESULT CALLBACK barProc(HWND h,UINT m,WPARAM w,LPARAM l){
 if(m==WM_COMMAND){switch(LOWORD(w)){
 case 101:closeBrowser();break;
 case 102:if(web)web->GoBack();break;
 case 103:if(web)web->GoForward();break;
 case 104:if(web)web->Reload();break;
 case 106:navigate();break;
 }return 0;}return DefWindowProcW(h,m,w,l);
}
static void openBrowser(){
 browsing=true;
 if(!bar){
 WNDCLASSW cls={};cls.lpfnWndProc=barProc;cls.hInstance=GetModuleHandleW(nullptr);cls.lpszClassName=L"massPS4BrowserBar";cls.hbrBackground=(HBRUSH)(COLOR_BTNFACE+1);RegisterClassW(&cls);
 bar=CreateWindowW(cls.lpszClassName,L"",WS_CHILD|WS_VISIBLE,0,0,0,0,window,nullptr,cls.hInstance,nullptr);
 const wchar_t* names[]={L"Exit",L"Back",L"Forward",L"Reload"};
 for(int i=0;i<4;i++)controls[i]=CreateWindowW(L"BUTTON",names[i],WS_CHILD|WS_VISIBLE,0,0,0,0,bar,(HMENU)(INT_PTR)(101+i),cls.hInstance,nullptr);
 controls[4]=CreateWindowW(L"EDIT",L"https://www.google.com",WS_CHILD|WS_VISIBLE|WS_BORDER|ES_AUTOHSCROLL,0,0,0,0,bar,(HMENU)105,cls.hInstance,nullptr);
 CreateWindowW(L"BUTTON",L"Go",WS_CHILD|WS_VISIBLE,0,0,0,0,bar,(HMENU)106,cls.hInstance,nullptr);
 }
 ShowWindow(bar,SW_SHOW);browserLayout();
 if(controller){controller->put_IsVisible(TRUE);return;}
 if(pending)return;
 pending=true;
 PWSTR local=nullptr;std::wstring folder;
 if(SUCCEEDED(SHGetKnownFolderPath(FOLDERID_LocalAppData,0,nullptr,&local))){folder=std::wstring(local)+L"\\massPS4\\Browser";CoTaskMemFree(local);}
 auto fail=[](){pending=false;closeBrowser();MessageBoxW(window,L"Unable to start WebView2. Install Microsoft Edge WebView2 Runtime.",L"massPS4",MB_OK|MB_ICONERROR);};
 HRESULT hr=CreateCoreWebView2EnvironmentWithOptions(nullptr,folder.empty()?nullptr:folder.c_str(),nullptr,
 Callback<ICoreWebView2CreateCoreWebView2EnvironmentCompletedHandler>([fail](HRESULT result,ICoreWebView2Environment* env)->HRESULT{
 if(FAILED(result)||!env){fail();return S_OK;}
 HRESULT start=env->CreateCoreWebView2Controller(window,Callback<ICoreWebView2CreateCoreWebView2ControllerCompletedHandler>([fail](HRESULT result,ICoreWebView2Controller* value)->HRESULT{
 pending=false;if(FAILED(result)||!value){fail();return S_OK;}
 controller=value;controller->get_CoreWebView2(&web);if(!web){controller.Reset();fail();return S_OK;}
 browserLayout();controller->put_IsVisible(browsing);navigate();return S_OK;
 }).Get());if(FAILED(start))fail();return S_OK;
 }).Get());if(FAILED(hr))fail();
}

static ULONGLONG boot=0;
static bool bootSound=false;
static void sound(int type){
 static std::vector<short> samples[4];
 static std::vector<unsigned char> waves[4];
 if(waves[type].empty()){
 int n=type==0?44100: type==2?7500:4000;
 auto &v=waves[type];v.resize(44+n*2);
 auto put=[&](int p,unsigned x,int bytes){for(int i=0;i<bytes;i++)v[p+i]=(unsigned char)(x>>(8*i));};
 memcpy(v.data(),"RIFF",4);put(4,36+n*2,4);memcpy(v.data()+8,"WAVEfmt ",8);put(16,16,4);put(20,1,2);put(22,1,2);put(24,44100,4);put(28,88200,4);put(32,2,2);put(34,16,2);memcpy(v.data()+36,"data",4);put(40,n*2,4);
 for(int i=0;i<n;i++){double t=i/44100.0,u=double(i)/n;double f=type==0?220:type==1?880:type==2?660:330;double a=sin(3.14159265*u)*exp(-2*u);double s=sin(6.2831853*f*t)+.35*sin(6.2831853*f*1.5*t);put(44+i*2,(unsigned short)(short)(5000*a*s),2);}
 }
 PlaySoundW(reinterpret_cast<LPCWSTR>(waves[type].data()),nullptr,SND_MEMORY|SND_ASYNC|SND_NODEFAULT);
}
static bool full=false, login=true, upper=false, detail=false;
static int selected=0, functionIndex=0;
static double tileFocus[5]={1,0,0,0,0};
static ULONGLONG transitionStart=0;
static WINDOWPLACEMENT placement={sizeof(WINDOWPLACEMENT)};
static const wchar_t* tiles[]={L"What's New",L"Library",L"Internet Browser",L"Settings",L"Power"};
static const wchar_t* functions[]={L"Notifications",L"Friends",L"Messages",L"Profile",L"Trophies",L"Settings",L"Power"};
void toggle(){
 if(!full){GetWindowPlacement(window,&placement); MONITORINFO m={sizeof(m)};GetMonitorInfo(MonitorFromWindow(window,MONITOR_DEFAULTTONEAREST),&m);SetWindowLongPtr(window,GWL_STYLE,WS_POPUP|WS_VISIBLE|WS_CLIPCHILDREN);SetWindowPos(window,HWND_TOP,m.rcMonitor.left,m.rcMonitor.top,m.rcMonitor.right-m.rcMonitor.left,m.rcMonitor.bottom-m.rcMonitor.top,SWP_FRAMECHANGED);}
 else{SetWindowLongPtr(window,GWL_STYLE,WS_OVERLAPPEDWINDOW|WS_VISIBLE|WS_CLIPCHILDREN);SetWindowPlacement(window,&placement);SetWindowPos(window,nullptr,0,0,0,0,SWP_NOMOVE|SWP_NOSIZE|SWP_NOZORDER|SWP_FRAMECHANGED);}full=!full;
}
void key(WPARAM k){
 if(k==VK_F11){toggle();return;}
 if(GetTickCount64()-boot<6500)return;
 if(k==VK_LEFT||k==VK_RIGHT||k==VK_UP||k==VK_DOWN)sound(1);else if(k==VK_RETURN)sound(2);else if(k==VK_ESCAPE)sound(3);
 if(browsing){if(k==VK_ESCAPE)closeBrowser();return;}
 if(login){if(k==VK_RETURN){login=false;transitionStart=GetTickCount64();}return;}
 if(k==VK_ESCAPE){if(detail)detail=false;else login=true;transitionStart=GetTickCount64();return;}
 if(detail)return;
 if(k==VK_UP)upper=true;
 if(k==VK_DOWN)upper=false;
 if(k==VK_LEFT){if(upper)functionIndex=(functionIndex+6)%7;else selected=(selected+4)%5;}
 if(k==VK_RIGHT){if(upper)functionIndex=(functionIndex+1)%7;else selected=(selected+1)%5;}
 if(k==VK_RETURN){if(!upper&&selected==2){openBrowser();return;}detail=true;transitionStart=GetTickCount64();}
}
void label(HDC dc,int x,int y,int size,const wchar_t* s){HFONT f=CreateFontW(-size,0,0,0,FW_LIGHT,0,0,0,DEFAULT_CHARSET,0,0,CLEARTYPE_QUALITY,0,L"Segoe UI");auto old=SelectObject(dc,f);TextOutW(dc,x,y,s,lstrlenW(s));SelectObject(dc,old);DeleteObject(f);}
void centered(HDC dc,int W,int y,int size,const wchar_t* s){HFONT f=CreateFontW(-size,0,0,0,FW_LIGHT,0,0,0,DEFAULT_CHARSET,0,0,CLEARTYPE_QUALITY,0,L"Segoe UI");auto old=SelectObject(dc,f);SIZE z;GetTextExtentPoint32W(dc,s,lstrlenW(s),&z);TextOutW(dc,(W-z.cx)/2,y,s,lstrlenW(s));SelectObject(dc,old);DeleteObject(f);}
void artwork(HDC dc,int x,int y,int s,int kind){
 using namespace Gdiplus;
 POINT origin={0,0};GetViewportOrgEx(dc,&origin);
 Graphics g(dc);g.SetSmoothingMode(SmoothingModeAntiAlias);g.SetPixelOffsetMode(PixelOffsetModeHighQuality);
 g.TranslateTransform(float(x+origin.x),float(y+origin.y));g.ScaleTransform(s/100.f,s/100.f);
 Pen p(Color(255,245,250,255),3.f);p.SetStartCap(LineCapRound);p.SetEndCap(LineCapRound);p.SetLineJoin(LineJoinRound);
 auto line=[&](int a,int b,int c,int d){g.DrawLine(&p,a,b,c,d);};
 auto rect=[&](int a,int b,int c,int d){g.DrawRectangle(&p,a,b,c-a,d-b);};
 auto oval=[&](int a,int b,int c,int d){g.DrawEllipse(&p,a,b,c-a,d-b);};
 switch(kind){
 case 0:oval(15,15,85,85);line(50,43,50,72);oval(48,29,52,33);break;
 case 1:oval(12,12,46,46);oval(54,12,88,46);g.DrawArc(&p,4,48,50,48,180,180);g.DrawArc(&p,46,48,50,48,180,180);break;
 case 2:rect(8,22,92,78);line(8,22,50,55);line(50,55,92,22);break;
 case 3:{oval(33,9,67,43);GraphicsPath path;path.AddArc(17,49,24,24,180,90);path.AddArc(59,49,24,24,270,90);path.AddArc(59,66,24,24,0,90);path.AddArc(17,66,24,24,90,90);path.CloseFigure();g.DrawPath(&p,&path);break;}
 case 4:g.DrawArc(&p,29,10,42,50,0,180);line(29,10,71,10);line(29,10,29,35);line(71,10,71,35);g.DrawArc(&p,9,15,31,38,0,180);g.DrawArc(&p,60,15,31,38,0,180);line(50,60,50,83);line(28,84,72,84);break;
 case 5:rect(9,30,91,83);rect(34,15,66,30);line(9,48,91,48);rect(44,44,56,56);break;
 case 6:g.DrawArc(&p,13,13,74,74,-55,290);line(50,5,50,49);break;
 case 7:rect(10,10,43,43);line(58,43,75,10);line(75,10,92,43);line(92,43,58,43);line(10,58,43,91);line(43,58,10,91);oval(58,58,92,92);break;
 case 10:{SolidBrush white(Color(255,250,250,250));SolidBrush blue(Color(255,15,48,100));GraphicsPath face;face.AddArc(8,8,30,30,180,90);face.AddArc(62,8,30,30,270,90);face.AddArc(62,62,30,30,0,90);face.AddArc(8,62,30,30,90,90);face.CloseFigure();g.FillPath(&white,&face);g.FillEllipse(&blue,25,30,13,13);g.FillEllipse(&blue,62,30,13,13);Pen smile(Color(255,15,48,100),8);smile.SetStartCap(LineCapRound);smile.SetEndCap(LineCapRound);g.DrawArc(&smile,29,43,42,25,15,150);break;}
 case 9:oval(10,10,90,90);oval(32,10,68,90);line(10,50,90,50);break;
 case 8:for(int i=0;i<3;i++)rect(12+i*26,13,30+i*26,87);break;
 }
}
LRESULT CALLBACK proc(HWND h,UINT m,WPARAM w,LPARAM l){
 switch(m){
 case WM_SIZE:browserLayout();return 0;
 case WM_CREATE:boot=GetTickCount64();sound(0);SetTimer(h,1,16,nullptr);return 0;
 case WM_KEYDOWN:key(w);InvalidateRect(h,nullptr,FALSE);return 0;
 case WM_TIMER:{static WORD last=0;XINPUT_STATE s={};WORD b=XInputGetState(0,&s)==ERROR_SUCCESS?s.Gamepad.wButtons:0;WORD p=b&~last;last=b;const WORD masks[]={XINPUT_GAMEPAD_DPAD_LEFT,XINPUT_GAMEPAD_DPAD_RIGHT,XINPUT_GAMEPAD_DPAD_UP,XINPUT_GAMEPAD_DPAD_DOWN,XINPUT_GAMEPAD_A,XINPUT_GAMEPAD_B};const WPARAM keys[]={VK_LEFT,VK_RIGHT,VK_UP,VK_DOWN,VK_RETURN,VK_ESCAPE};for(int i=0;i<6;i++)if(p&masks[i])key(keys[i]);for(int i=0;i<5;i++)tileFocus[i]+=((!upper&&selected==i?1.0:0.0)-tileFocus[i])*.17;InvalidateRect(h,nullptr,FALSE);return 0;}
 case WM_ERASEBKGND:return 1;
 case WM_PAINT:{PAINTSTRUCT ps;HDC out=BeginPaint(h,&ps);RECT r;GetClientRect(h,&r);int W=r.right,H=r.bottom;if(W<1||H<1){EndPaint(h,&ps);return 0;}HDC dc=CreateCompatibleDC(out);HBITMAP bmp=CreateCompatibleBitmap(out,W,H);auto old=SelectObject(dc,bmp);for(int y=0;y<H;y+=4){HBRUSH br=CreateSolidBrush(login?RGB(4,80-65*y/H,165-120*y/H):RGB(3,15-12*y/H,34-28*y/H));RECT a={0,y,W,y+4};FillRect(dc,&a,br);DeleteObject(br);}for(int j=0;j<16;j++){HPEN wave=CreatePen(PS_SOLID,1,login?RGB(12+j,50+j*2,130+j*3):RGB(4+j,15+j*2,35+j*3));auto prev=SelectObject(dc,wave);for(int x=0;x<W;x+=5){int y=int(H*(.62+j*.006)+H*.13*sin(x*5.0/W+GetTickCount64()*.00045+j*.08));if(x==0)MoveToEx(dc,x,y,nullptr);else LineTo(dc,x,y);}SelectObject(dc,prev);DeleteObject(wave);}int offset=0;if(transitionStart){double t=double(GetTickCount64()-transitionStart)/320.0;if(t<1)offset=int(35*(1-t)*(1-t));}SetViewportOrgEx(dc,0,offset,nullptr);SetBkMode(dc,TRANSPARENT);SetTextColor(dc,RGB(245,249,255));if(GetTickCount64()-boot<6500){
 RECT all={0,0,W,H};FillRect(dc,&all,(HBRUSH)GetStockObject(BLACK_BRUSH));
 double t=(GetTickCount64()-boot)/1000.0;double phase=t<2.5?t/2.5:(t-2.5)/4.0;
 int shade=int(245*sin(3.14159265*phase));SetTextColor(dc,RGB(shade,shade,shade));
 if(t<2.5)centered(dc,W,H/2-50,90,L"PS4");
 else centered(dc,W,H/2-15,W/48,L"See important health and safety warnings in the Settings menu.");
 }else if(login){
 label(dc,W/18,H/20,70,L"PS4");
 centered(dc,W,H/5,30,L"Welcome Back to PlayStation");
 XINPUT_STATE state={};bool connected=XInputGetState(0,&state)==ERROR_SUCCESS;
 centered(dc,W,H/5+42,22,connected?L"Wireless controller connected.":L"Keyboard connected.");
 centered(dc,W,H/5+72,22,L"Who is using this controller?");
 int x=W/2-W/14,y=H*2/5,s=W/7;RECT tile={x,y,x+s,y+s+55};HBRUSH blue=CreateSolidBrush(RGB(24,75,160));FillRect(dc,&tile,blue);DeleteObject(blue);FrameRect(dc,&tile,(HBRUSH)GetStockObject(WHITE_BRUSH));
 artwork(dc,x+s/6,y+s/10,s*2/3,10);label(dc,x+12,y+s+10,24,L"massPS4");
 label(dc,W/18,H-55,20,L"Enter / A   Enter     Esc / B   Cancel");
 }else if(detail){label(dc,W/10,H/6,40,upper?functions[functionIndex]:tiles[selected]);label(dc,W/10,H/3,24,L"No content available");label(dc,W/10,H-65,20,L"Esc / B   Back");}else{label(dc,W/2,H/18,22,L"massPS4");SYSTEMTIME now;GetLocalTime(&now);wchar_t clock[16];wsprintfW(clock,L"%02u:%02u",now.wHour,now.wMinute);label(dc,W-W/9,H/18,22,clock);for(int i=0;i<7;i++){int x=W/12+i*(W*5/6)/7;artwork(dc,x+12,H/9-20,38,i);if(upper&&i==functionIndex)label(dc,x,H/6,16,functions[i]);if(upper&&i==functionIndex){RECT a={x,H/5+25,x+90,H/5+28};FillRect(dc,&a,(HBRUSH)GetStockObject(WHITE_BRUSH));}}for(int i=0;i<5;i++){int base=W/8;int grow=int(base*.09*tileFocus[i]);int size=base+grow,x=W/12+i*(base+15)-grow/2,y=H/4-grow/2;RECT a={x,y,x+size,y+size};HBRUSH br=CreateSolidBrush(RGB(12,24,45));FillRect(dc,&a,br);DeleteObject(br);if(!upper&&i==selected)FrameRect(dc,&a,(HBRUSH)GetStockObject(WHITE_BRUSH));artwork(dc,x+size/4,y+size/5,size/2,i==0?7:i==1?8:i==2?9:i==3?5:6);if(!upper&&i==selected)label(dc,x,y+size+18,30,tiles[i]);}if(!upper&&selected==0)centered(dc,W,H*3/4,22,L"Offline mode - massPS4");label(dc,W/12,H-65,20,L"Enter / A   Select     Esc / B   Back     F11   Fullscreen");}SetViewportOrgEx(dc,0,0,nullptr);BitBlt(out,0,0,W,H,dc,0,0,SRCCOPY);SelectObject(dc,old);DeleteObject(bmp);DeleteDC(dc);EndPaint(h,&ps);return 0;}
 case WM_DESTROY:if(controller)controller->Close();web.Reset();controller.Reset();PostQuitMessage(0);return 0;
 }return DefWindowProcW(h,m,w,l);
}
int WINAPI wWinMain(HINSTANCE instance,HINSTANCE,PWSTR,int show){CoInitializeEx(nullptr,COINIT_APARTMENTTHREADED);Gdiplus::GdiplusStartupInput gdInput; ULONG_PTR gdToken=0; if(Gdiplus::GdiplusStartup(&gdToken,&gdInput,nullptr)!=Gdiplus::Ok)return 1; WNDCLASSW c={};c.hInstance=instance;c.lpfnWndProc=proc;c.lpszClassName=L"massPS4Host";c.hCursor=LoadCursor(nullptr,IDC_ARROW);c.hIcon=LoadIconW(instance,MAKEINTRESOURCEW(101));RegisterClassW(&c);window=CreateWindowW(c.lpszClassName,L"massPS4",WS_OVERLAPPEDWINDOW|WS_CLIPCHILDREN,CW_USEDEFAULT,CW_USEDEFAULT,1280,720,nullptr,nullptr,instance,nullptr);if(!window)return 1;ShowWindow(window,show);MSG msg;while(GetMessageW(&msg,nullptr,0,0)>0){TranslateMessage(&msg);DispatchMessageW(&msg);}Gdiplus::GdiplusShutdown(gdToken);CoUninitialize();return 0;}
