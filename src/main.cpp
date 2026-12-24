#define UNICODE
#define _UNICODE
#include <windows.h>
#include <commdlg.h>
#pragma comment(lib,"comdlg32.lib")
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
static constexpr int bootDuration=8500;
static bool effects=true,music=true;static int theme=0,volume=50;
static void loadSettings(){HKEY k;if(RegOpenKeyExW(HKEY_CURRENT_USER,L"Software\\massPS4",0,KEY_READ,&k)!=ERROR_SUCCESS)return;auto get=[&](const wchar_t* n,DWORD d){DWORD size=4,type=0,v=d;if(RegQueryValueExW(k,n,nullptr,&type,reinterpret_cast<BYTE*>(&v),&size)!=ERROR_SUCCESS||type!=REG_DWORD)return d;return v;};theme=get(L"Theme",0)%5;volume=get(L"Volume",50)%101;music=get(L"Music",1)!=0;effects=get(L"Effects",1)!=0;RegCloseKey(k);}
static void saveSettings(){HKEY k;if(RegCreateKeyExW(HKEY_CURRENT_USER,L"Software\\massPS4",0,nullptr,0,KEY_WRITE,nullptr,&k,nullptr)!=ERROR_SUCCESS)return;auto put=[&](const wchar_t* n,DWORD v){RegSetValueExW(k,n,0,REG_DWORD,reinterpret_cast<const BYTE*>(&v),4);};put(L"Theme",theme);put(L"Volume",volume);put(L"Music",music);put(L"Effects",effects);RegCloseKey(k);}
static HWAVEOUT ambient=nullptr;static WAVEHDR ambientHeader={};static std::vector<short> ambientData;
static void stopMusic(){if(ambient){waveOutReset(ambient);waveOutUnprepareHeader(ambient,&ambientHeader,sizeof(ambientHeader));waveOutClose(ambient);ambient=nullptr;}}
static void startMusic(){if(!music||ambient)return;
 if(ambientData.empty()){const int rate=22050,seconds=16;ambientData.resize(rate*seconds);const double chords[4][4]={{130.75,196,261.5,329.5},{110,164.75,220,261.5},{87.25,130.75,174.5,220},{98,147,196,246.75}};
 for(int i=0;i<rate*seconds;i++){double t=double(i)/rate,u=fmod(t,4.0),v=0;int k=int(t/4);for(int j=0;j<4;j++){double f=chords[k][j];v+=sin(6.2831853*f*t)*.7+sin(6.2831853*f*2*t)*.12;}ambientData[i]=short(v*650*pow(sin(3.14159265*u/4),2));}}
 WAVEFORMATEX f={WAVE_FORMAT_PCM,1,22050,44100,2,16,0};if(waveOutOpen(&ambient,WAVE_MAPPER,&f,0,0,CALLBACK_NULL)!=MMSYSERR_NOERROR){ambient=nullptr;return;}
 ambientHeader={};ambientHeader.lpData=reinterpret_cast<LPSTR>(ambientData.data());ambientHeader.dwBufferLength=DWORD(ambientData.size()*2);ambientHeader.dwFlags=WHDR_BEGINLOOP|WHDR_ENDLOOP;ambientHeader.dwLoops=0xffffffff;waveOutPrepareHeader(ambient,&ambientHeader,sizeof(ambientHeader));waveOutWrite(ambient,&ambientHeader,sizeof(ambientHeader));}
static void sound(int type){if(!effects)return;
 
 static std::vector<unsigned char> waves[5];
 {
 int n=type==4?55125:type==0?44100: type==2?7500:4000;
 auto &v=waves[type];v.resize(44+n*2);
 auto put=[&](int p,unsigned x,int bytes){for(int i=0;i<bytes;i++)v[p+i]=(unsigned char)(x>>(8*i));};
 memcpy(v.data(),"RIFF",4);put(4,36+n*2,4);memcpy(v.data()+8,"WAVEfmt ",8);put(16,16,4);put(20,1,2);put(22,1,2);put(24,44100,4);put(28,88200,4);put(32,2,2);put(34,16,2);memcpy(v.data()+36,"data",4);put(40,n*2,4);
 for(int i=0;i<n;i++){double t=i/44100.0,u=double(i)/n;double f=type==0?220:type==1?880:type==2?660:330;double a=sin(3.14159265*u)*exp(-2*u);double s=sin(6.2831853*f*t)+.35*sin(6.2831853*f*1.5*t);if(type==4){s=0;const double notes[]={440,554.365,659.255,880};for(int j=0;j<4;j++){double d=t-j*.12;if(d>=0)s+=sin(6.2831853*notes[j]*d)* (1-exp(-d*35))*exp(-d*4)*.65;}a=1-u;}put(44+i*2,(unsigned short)(short)(10000*volume/100.0*a*s),2);}
 }
 PlaySoundW(reinterpret_cast<LPCWSTR>(waves[type].data()),nullptr,SND_MEMORY|SND_ASYNC|SND_NODEFAULT);
}
static bool quick=false;static int quickItem=0;static bool full=false, login=true, upper=false, detail=false;
static int selected=0, functionIndex=0, item=0;
static double tileFocus[5]={1,0,0,0,0};
static ULONGLONG transitionStart=0, signInStart=0;
static WINDOWPLACEMENT placement={sizeof(WINDOWPLACEMENT)};
static const wchar_t* tiles[]={L"What's New",L"Library",L"Internet Browser",L"Settings",L"Power"};
static const wchar_t* functions[]={L"Notifications",L"Friends",L"Messages",L"Profile",L"Trophies",L"Settings",L"Power"};
void toggle(){
 if(!full){GetWindowPlacement(window,&placement); MONITORINFO m={sizeof(m)};GetMonitorInfo(MonitorFromWindow(window,MONITOR_DEFAULTTONEAREST),&m);SetWindowLongPtr(window,GWL_STYLE,WS_POPUP|WS_VISIBLE|WS_CLIPCHILDREN);SetWindowPos(window,HWND_TOP,m.rcMonitor.left,m.rcMonitor.top,m.rcMonitor.right-m.rcMonitor.left,m.rcMonitor.bottom-m.rcMonitor.top,SWP_FRAMECHANGED);}
 else{SetWindowLongPtr(window,GWL_STYLE,WS_OVERLAPPEDWINDOW|WS_VISIBLE|WS_CLIPCHILDREN);SetWindowPlacement(window,&placement);SetWindowPos(window,nullptr,0,0,0,0,SWP_NOMOVE|SWP_NOSIZE|SWP_NOZORDER|SWP_FRAMECHANGED);}full=!full;
}
static std::vector<std::wstring> games;
static std::wstring emulator;
static HANDLE gameProcess=nullptr;
static std::wstring pickFile(const wchar_t* filter){wchar_t p[32768]={};OPENFILENAMEW o={};o.lStructSize=sizeof(o);o.hwndOwner=window;o.lpstrFilter=filter;o.lpstrFile=p;o.nMaxFile=32768;o.Flags=OFN_FILEMUSTEXIST|OFN_PATHMUSTEXIST|OFN_NOCHANGEDIR;return GetOpenFileNameW(&o)?p:L"";}
static void librarySave(){HKEY k;if(RegCreateKeyExW(HKEY_CURRENT_USER,L"Software\\massPS4",0,nullptr,0,KEY_WRITE,nullptr,&k,nullptr)!=ERROR_SUCCESS)return;std::wstring list;for(auto& g:games){list+=g;list+=L'\n';}RegSetValueExW(k,L"Games",0,REG_SZ,reinterpret_cast<const BYTE*>(list.c_str()),DWORD((list.size()+1)*2));RegSetValueExW(k,L"Emulator",0,REG_SZ,reinterpret_cast<const BYTE*>(emulator.c_str()),DWORD((emulator.size()+1)*2));RegCloseKey(k);}
static void libraryLoad(){HKEY k;if(RegOpenKeyExW(HKEY_CURRENT_USER,L"Software\\massPS4",0,KEY_READ,&k)!=ERROR_SUCCESS)return;auto get=[&](const wchar_t* n){DWORD bytes=0,type=0;if(RegQueryValueExW(k,n,nullptr,&type,nullptr,&bytes)!=ERROR_SUCCESS||type!=REG_SZ||bytes>1048576)return std::wstring();std::vector<wchar_t> b(bytes/2+1,0);if(RegQueryValueExW(k,n,nullptr,&type,reinterpret_cast<BYTE*>(b.data()),&bytes)!=ERROR_SUCCESS)return std::wstring();return std::wstring(b.data());};emulator=get(L"Emulator");auto s=get(L"Games");size_t a=0,b;while((b=s.find(L'\n',a))!=std::wstring::npos){if(b>a)games.push_back(s.substr(a,b-a));a=b+1;}RegCloseKey(k);}
static void launchGame(const std::wstring& g){if(gameProcess)return;bool pc=g.size()>4&&_wcsicmp(g.c_str()+g.size()-4,L".exe")==0;if(!pc&&emulator.empty()){MessageBoxW(window,L"Select shadPS4 in Library first.",L"massPS4",MB_OK);return;}auto exe=pc?g:emulator;std::wstring cmd=L"\""+exe+L"\"";if(!pc)cmd+=L" \""+g+L"\"";auto dir=exe.substr(0,exe.find_last_of(L"\\/"));STARTUPINFOW si={sizeof(si)};PROCESS_INFORMATION pi={};if(CreateProcessW(exe.c_str(),cmd.data(),nullptr,nullptr,FALSE,0,nullptr,dir.c_str(),&si,&pi)){CloseHandle(pi.hThread);gameProcess=pi.hProcess;stopMusic();ShowWindow(window,SW_MINIMIZE);}else MessageBoxW(window,L"Unable to launch selected game.",L"massPS4",MB_OK|MB_ICONERROR);}
static int page(){return upper?functionIndex:(selected==3?5:selected==4?6:selected==1?8:7);}
static const wchar_t* settings[]={L"Theme",L"System Music",L"Key Tone",L"Sound Volume",L"Fullscreen",L"System Information"};
static const wchar_t* themes[]={L"Original Blue",L"Midnight",L"Emerald",L"Violet",L"Sunset"};
void key(WPARAM k){
 if(k==VK_F11){toggle();return;}
 if(GetTickCount64()-boot<bootDuration)return;
 if(k==VK_LEFT||k==VK_RIGHT||k==VK_UP||k==VK_DOWN)sound(1);else if(k==VK_RETURN)sound(2);else if(k==VK_ESCAPE)sound(3);
 if(browsing){if(k==VK_ESCAPE)closeBrowser();return;}
 if(!login&&k==VK_F2){quick=!quick;quickItem=0;transitionStart=GetTickCount64();return;}
 if(quick){if(k==VK_ESCAPE){quick=false;return;}if(k==VK_UP)quickItem=(quickItem+4)%5;if(k==VK_DOWN)quickItem=(quickItem+1)%5;if(k==VK_RETURN){switch(quickItem){case 0:music=!music;if(music)startMusic();else stopMusic();break;case 1:effects=!effects;break;case 2:toggle();break;case 3:quick=false;detail=false;login=true;stopMusic();break;case 4:DestroyWindow(window);break;}saveSettings();}return;}
 if(login){if(k==VK_RETURN&&!signInStart){signInStart=GetTickCount64();sound(4);}return;}
 if(k==VK_ESCAPE){if(detail)detail=false;else {login=true;stopMusic();}transitionStart=GetTickCount64();return;}
 if(detail){int p=page(),n=p==5?6:p==6?3:p==8?int(games.size())+2:1;if(k==VK_UP)item=(item+n-1)%n;if(k==VK_DOWN)item=(item+1)%n;
 if(k==VK_RETURN||k==VK_LEFT||k==VK_RIGHT){int d=k==VK_LEFT?-1:1;if(p==5){switch(item){case 0:theme=(theme+5+d)%5;break;case 1:music=!music;if(music)startMusic();else stopMusic();break;case 2:effects=!effects;break;case 3:volume=(volume+110+d*10)%110;break;case 4:toggle();break;case 5:MessageBoxW(window,L"massPS4 - Windows native shell. Offline profile.",L"System Information",MB_OK);break;}saveSettings();}else if(p==8&&k==VK_RETURN){if(item==0){auto g=pickFile(L"Games (*.exe;*.bin;*.elf)\0*.exe;*.bin;*.elf\0\0");if(!g.empty()){games.push_back(g);librarySave();}}else if(item==1){auto e=pickFile(L"shadPS4 executable\0*.exe\0\0");if(!e.empty()){emulator=e;librarySave();}}else launchGame(games[item-2]);}else if(p==6&&k==VK_RETURN){if(item==2)DestroyWindow(window);else{login=true;detail=false;stopMusic();transitionStart=GetTickCount64();}}}return;}
 if(k==VK_UP)upper=true;
 if(k==VK_DOWN)upper=false;
 if(k==VK_LEFT){if(upper)functionIndex=(functionIndex+6)%7;else selected=(selected+4)%5;}
 if(k==VK_RIGHT){if(upper)functionIndex=(functionIndex+1)%7;else selected=(selected+1)%5;}
 if(k==VK_RETURN){if(!upper&&selected==2){openBrowser();return;}detail=true;item=0;transitionStart=GetTickCount64();}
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
 case WM_CREATE:loadSettings();libraryLoad();boot=GetTickCount64();sound(0);SetTimer(h,1,16,nullptr);return 0;
 case WM_KEYDOWN:key(w);InvalidateRect(h,nullptr,FALSE);return 0;
 case WM_TIMER:{if(gameProcess&&WaitForSingleObject(gameProcess,0)==WAIT_OBJECT_0){CloseHandle(gameProcess);gameProcess=nullptr;ShowWindow(h,SW_RESTORE);if(!login)startMusic();}if(signInStart&&GetTickCount64()-signInStart>=1250){login=false;signInStart=0;startMusic();transitionStart=GetTickCount64();}static WORD last=0;XINPUT_STATE s={};WORD b=XInputGetState(0,&s)==ERROR_SUCCESS?s.Gamepad.wButtons:0;WORD p=b&~last;last=b;const WORD masks[]={XINPUT_GAMEPAD_DPAD_LEFT,XINPUT_GAMEPAD_DPAD_RIGHT,XINPUT_GAMEPAD_DPAD_UP,XINPUT_GAMEPAD_DPAD_DOWN,XINPUT_GAMEPAD_A,XINPUT_GAMEPAD_B,XINPUT_GAMEPAD_START};const WPARAM keys[]={VK_LEFT,VK_RIGHT,VK_UP,VK_DOWN,VK_RETURN,VK_ESCAPE,VK_F2};for(int i=0;i<7;i++)if(p&masks[i])key(keys[i]);for(int i=0;i<5;i++)tileFocus[i]+=((!upper&&selected==i?1.0:0.0)-tileFocus[i])*.17;InvalidateRect(h,nullptr,FALSE);return 0;}
 case WM_ERASEBKGND:return 1;
 case WM_PAINT:{PAINTSTRUCT ps;HDC out=BeginPaint(h,&ps);RECT r;GetClientRect(h,&r);int W=r.right,H=r.bottom;if(W<1||H<1){EndPaint(h,&ps);return 0;}HDC dc=CreateCompatibleDC(out);HBITMAP bmp=CreateCompatibleBitmap(out,W,H);auto old=SelectObject(dc,bmp);{
 using namespace Gdiplus;
 Graphics g(dc);g.SetSmoothingMode(SmoothingModeAntiAlias);
 LinearGradientBrush bg(Point(0,0),Point(0,H),login?Color(255,6,87,155):theme==0?Color(255,6,54,112):theme==1?Color(255,5,16,32):theme==2?Color(255,5,90,65):theme==3?Color(255,70,24,110):Color(255,130,45,30),login?Color(255,1,7,47):Color(255,0,0,0));g.FillRectangle(&bg,0,0,W,H);
 float drift=float(sin(GetTickCount64()*.00025)*W*.025);
 GraphicsPath ribbon;ribbon.StartFigure();ribbon.AddBezier(-W*.1f,H*.15f,W*.25f,H*.52f,W*.65f,H*.49f,W*.83f,H*1.12f);ribbon.AddBezier(W*.83f,H*1.12f,W*.55f,H*.58f,W*.17f,H*.52f,-W*.1f,H*.25f);ribbon.CloseFigure();
 g.TranslateTransform(drift,0);SolidBrush glow(login?Color(35,28,130,255):Color(80,8,63,130));g.FillPath(&glow,&ribbon);
 }int offset=0;if(transitionStart){double t=double(GetTickCount64()-transitionStart)/320.0;if(t<1)offset=int(35*(1-t)*(1-t));}SetViewportOrgEx(dc,0,offset,nullptr);SetBkMode(dc,TRANSPARENT);SetTextColor(dc,RGB(245,249,255));if(GetTickCount64()-boot<bootDuration){
 RECT all={0,0,W,H};FillRect(dc,&all,(HBRUSH)GetStockObject(BLACK_BRUSH));
 double t=(GetTickCount64()-boot)/1000.0;
 auto fade=[](double v){return v<0?0.0:v>1?1.0:v*v*(3-2*v);};
 if(t<3.5){
 using namespace Gdiplus;
 Graphics g(dc);g.SetSmoothingMode(SmoothingModeAntiAlias);
 double alpha=fade(t/.8)*fade((3.5-t)/.7);
 float scale=float(W*.19/240.0*(.94+.06*fade(t/2)));
 g.TranslateTransform(W/2.f-120*scale,H/2.f-36*scale);g.ScaleTransform(scale,scale);
 SolidBrush ink(Color(BYTE(255*alpha),255,255,255));
 GraphicsPath emblem;
 PointF p[]={PointF(22,4),PointF(22,65),PointF(34,70),PointF(34,19),PointF(42,23),PointF(42,45),PointF(53,40),PointF(53,23),PointF(47,13)};
 emblem.AddPolygon(p,9);g.FillPath(&ink,&emblem);
 GraphicsPath base;PointF q[]={PointF(18,40),PointF(3,47),PointF(0,53),PointF(7,58),PointF(19,61),PointF(19,54),PointF(10,51),PointF(19,47)};base.AddPolygon(q,8);
 PointF z[]={PointF(38,54),PointF(58,46),PointF(72,49),PointF(76,55),PointF(69,60),PointF(38,72),PointF(38,65),PointF(65,54),PointF(59,53),PointF(38,61)};base.AddPolygon(z,10);g.FillPath(&ink,&base);
 Pen pen(Color(BYTE(255*alpha),255,255,255),5);pen.SetLineJoin(LineJoinRound);
 GraphicsPath letters;letters.StartFigure();letters.AddLine(91,21,126,21);letters.AddBezier(126,21,140,21,140,39,126,39);letters.AddLine(126,39,97,39);letters.AddLine(97,39,97,58);
 letters.StartFigure();letters.AddLine(185,21,161,21);letters.AddBezier(161,21,149,21,151,39,151,44);letters.AddBezier(151,44,151,58,143,58,133,58);
 letters.StartFigure();letters.AddLine(224,21,190,46);letters.AddLine(190,46,240,46);letters.StartFigure();letters.AddLine(224,21,224,58);g.DrawPath(&pen,&letters);
 }else{
 double u=t-3.5;int shade=int(190*fade(u/.8)*fade((5.0-u)/.9));SetTextColor(dc,RGB(shade,shade,shade));
 centered(dc,W,H/2-W/96,W/48,L"See important health and safety warnings in the Settings menu.");
 }
  }else if(login&&signInStart){
 double t=double(GetTickCount64()-signInStart)/1250.0;if(t>1)t=1;
 double ease=t*t*(3-2*t);int size=int(W*.14*(1+.18*ease));int x=(W-size)/2,y=int(H*.39+(H*.30-H*.39)*ease);
 artwork(dc,x+size/6,y+size/10,size*2/3,10);
 centered(dc,W,y+size*3/4,W/43,L"massPS4");
 centered(dc,W,y+size*3/4+H/15,W/60,L"Signing in...");
 using namespace Gdiplus;Graphics g(dc);g.SetSmoothingMode(SmoothingModeAntiAlias);
 for(int i=0;i<8;i++){double a=i*6.2831853/8+t*12;int opacity=45+i*25;SolidBrush dot(Color(opacity,255,255,255));float radius=W*.018f;g.FillEllipse(&dot,float(W/2+cos(a)*radius-3),float(H*.76+sin(a)*radius-3),6.f,6.f);}
 }else if(login){
 label(dc,W/18,H/22,W/15,L"PS4");
 centered(dc,W,H/5,W/43,L"Welcome Back to PlayStation");
 XINPUT_STATE state={};bool connected=XInputGetState(0,&state)==ERROR_SUCCESS;
 centered(dc,W,H/5+H/16,W/55,connected?L"Wireless controller connected.":L"Keyboard connected.");
 centered(dc,W,H/5+H/10,W/55,L"Who is using this controller?");
 int x=W*43/100,y=H*39/100,s=W*14/100;RECT tile={x,y,x+s,y+H*36/100};HBRUSH blue=CreateSolidBrush(RGB(24,75,160));FillRect(dc,&tile,blue);DeleteObject(blue);FrameRect(dc,&tile,(HBRUSH)GetStockObject(WHITE_BRUSH));
 artwork(dc,x+s/6,y+s/10,s*2/3,10);label(dc,x+12,y+H*25/100,W/55,L"massPS4");RECT line={0,H*87/100,W,H*87/100+1};FillRect(dc,&line,(HBRUSH)GetStockObject(GRAY_BRUSH));
 label(dc,W/18,H-55,20,L"Enter / A   Enter     Esc / B   Cancel");
 }else if(detail){label(dc,W/10,H/6,40,upper?functions[functionIndex]:tiles[selected]);int p=page();if(p==5||p==6){const wchar_t* power[]={L"Log Out",L"Return to Login",L"Exit massPS4"};int n=p==5?6:3;for(int i=0;i<n;i++){int y=H/3+i*H/13;RECT a={W/10,y-5,W*9/10,y+H/14};if(i==item)FrameRect(dc,&a,(HBRUSH)GetStockObject(WHITE_BRUSH));label(dc,W/8,y,W/48,p==5?settings[i]:power[i]);if(p==5){std::wstring value=i==0?themes[theme]:i==1?(music?L"On":L"Off"):i==2?(effects?L"On":L"Off"):i==3?std::to_wstring(volume)+L"%":i==4?(full?L"On":L"Off"):L"View";label(dc,W*65/100,y,W/48,value.c_str());}}}else if(p==8){int n=int(games.size())+2,first=item>5?item-5:0;for(int i=first;i<n&&i<first+6;i++){int y=H/3+(i-first)*H/13;RECT a={W/10,y-4,W*9/10,y+H/14};if(i==item)FrameRect(dc,&a,(HBRUSH)GetStockObject(WHITE_BRUSH));std::wstring name=i==0?L"+ Add game":i==1?L"Select shadPS4 executable":games[i-2].substr(games[i-2].find_last_of(L"\\/")+1);label(dc,W/8,y,W/48,name.c_str());}}else{const wchar_t* status=p==0?L"No new notifications":p==1?L"Friends unavailable offline":p==2?L"No messages - offline":p==3?L"massPS4 | Local profile":p==4?L"No trophies earned":p==8?L"Internet Browser is available on the home screen":L"Welcome to massPS4";label(dc,W/10,H/3,W/48,status);}label(dc,W/10,H-65,20,L"Esc / B   Back");}else{label(dc,W/2,H/18,22,L"massPS4");SYSTEMTIME now;GetLocalTime(&now);wchar_t clock[16];wsprintfW(clock,L"%02u:%02u",now.wHour,now.wMinute);label(dc,W-W/9,H/18,22,clock);for(int i=0;i<7;i++){int x=W/12+i*(W*5/6)/7;artwork(dc,x+12,H/9-20,38,i);if(upper&&i==functionIndex)label(dc,x,H/6,16,functions[i]);if(upper&&i==functionIndex){RECT a={x,H/5+25,x+90,H/5+28};FillRect(dc,&a,(HBRUSH)GetStockObject(WHITE_BRUSH));}}for(int i=0;i<5;i++){int base=W*11/100;int grow=int(base*.62*tileFocus[i]);int size=base+grow,x=W/28+i*(base+4),y=H*19/100;for(int j=0;j<i;j++)x+=int(base*.62*tileFocus[j]);RECT a={x,y,x+size,y+size};HBRUSH br=CreateSolidBrush(RGB(5,12,23));FillRect(dc,&a,br);DeleteObject(br);FrameRect(dc,&a,(HBRUSH)GetStockObject(GRAY_BRUSH));if(!upper&&i==selected){FrameRect(dc,&a,(HBRUSH)GetStockObject(WHITE_BRUSH));InflateRect(&a,-3,-3);FrameRect(dc,&a,(HBRUSH)GetStockObject(WHITE_BRUSH));}artwork(dc,x+size/4,y+size/5,size/2,i==0?7:i==1?8:i==2?9:i==3?5:6);if(!upper&&i==selected)label(dc,x+size+8,y+size-8,W/32,tiles[i]);}if(!upper&&selected==0)centered(dc,W,H*72/100,W/53,L"Offline mode - massPS4");label(dc,W/12,H-65,20,L"Enter / A   Select     Esc / B   Back     F11   Fullscreen     F2 / Start   Quick Menu");}SetViewportOrgEx(dc,0,0,nullptr);
 if(quick&&!login){using namespace Gdiplus;Graphics g(dc);SolidBrush shade(Color(155,0,0,0));g.FillRectangle(&shade,0,0,W,H);SolidBrush panel(Color(248,8,28,55));g.FillRectangle(&panel,0,0,W*42/100,H);label(dc,W/25,H/12,W/30,L"Quick Menu");const wchar_t* q[]={L"System Music",L"Key Tone",L"Fullscreen",L"Log Out",L"Exit massPS4"};for(int i=0;i<5;i++){int y=H/4+i*H/10;RECT a={W/40,y-6,W*40/100,y+H/12};if(i==quickItem)FrameRect(dc,&a,(HBRUSH)GetStockObject(WHITE_BRUSH));label(dc,W/20,y,W/48,q[i]);if(i<3)label(dc,W*32/100,y,W/55,(i==0?music:i==1?effects:full)?L"On":L"Off");}}
 if(signInStart){double t=double(GetTickCount64()-signInStart)/1250.0;if(t>.72){using namespace Gdiplus;Graphics g(dc);int a=int(255*(t-.72)/.28);if(a>255)a=255;SolidBrush veil(Color(a,0,0,0));g.FillRectangle(&veil,0,0,W,H);}}
 else if(!login&&transitionStart&&GetTickCount64()-transitionStart<320){using namespace Gdiplus;Graphics g(dc);int a=int(255*(1-double(GetTickCount64()-transitionStart)/320));SolidBrush veil(Color(a,0,0,0));g.FillRectangle(&veil,0,0,W,H);}
 BitBlt(out,0,0,W,H,dc,0,0,SRCCOPY);SelectObject(dc,old);DeleteObject(bmp);DeleteDC(dc);EndPaint(h,&ps);return 0;}
 case WM_DESTROY:if(gameProcess)CloseHandle(gameProcess);saveSettings();stopMusic();if(controller)controller->Close();web.Reset();controller.Reset();PostQuitMessage(0);return 0;
 }return DefWindowProcW(h,m,w,l);
}
int WINAPI wWinMain(HINSTANCE instance,HINSTANCE,PWSTR,int show){CoInitializeEx(nullptr,COINIT_APARTMENTTHREADED);Gdiplus::GdiplusStartupInput gdInput; ULONG_PTR gdToken=0; if(Gdiplus::GdiplusStartup(&gdToken,&gdInput,nullptr)!=Gdiplus::Ok)return 1; WNDCLASSW c={};c.hInstance=instance;c.lpfnWndProc=proc;c.lpszClassName=L"massPS4Host";c.hCursor=LoadCursor(nullptr,IDC_ARROW);c.hIcon=LoadIconW(instance,MAKEINTRESOURCEW(101));RegisterClassW(&c);window=CreateWindowW(c.lpszClassName,L"massPS4",WS_OVERLAPPEDWINDOW|WS_CLIPCHILDREN,CW_USEDEFAULT,CW_USEDEFAULT,1280,720,nullptr,nullptr,instance,nullptr);if(!window)return 1;ShowWindow(window,show);MSG msg;while(GetMessageW(&msg,nullptr,0,0)>0){TranslateMessage(&msg);DispatchMessageW(&msg);}Gdiplus::GdiplusShutdown(gdToken);CoUninitialize();return 0;}
