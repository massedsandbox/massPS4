#define UNICODE
#define _UNICODE
#include <windows.h>
#include <commctrl.h>
#pragma comment(lib,"comctl32.lib")
#include <mmsystem.h>
#include <vector>
#include <cstring>
#pragma comment(lib,"winmm.lib")
#include <xinput.h>
#include <string>
#include <cmath>
#include <commdlg.h>
#ifndef MASSPS4_XP
#include <filesystem>
#endif
#include "core/boot.h"
#include "core/platformer.h"
static bool sonicActive=false;static masscore::Platformer sonic;static ULONGLONG sonicTick=0;
#pragma comment(lib,"comdlg32.lib")
#include <gdiplus.h>
#pragma comment(lib,"gdiplus.lib")
#ifdef MASSPS4_XP
static ULONGLONG retroTick(){static DWORD last=0;static ULONGLONG high=0;DWORD now=GetTickCount();if(now<last)high+=0x100000000ULL;last=now;return high+now;}
#define GetTickCount64 retroTick
static DWORD WINAPI retroGetState(DWORD,XINPUT_STATE*){return ERROR_DEVICE_NOT_CONNECTED;}
static DWORD WINAPI retroSetState(DWORD,XINPUT_VIBRATION*){return ERROR_DEVICE_NOT_CONNECTED;}
#define XInputGetState retroGetState
#define XInputSetState retroSetState
#elif defined(MASSPS4_LEGACY)
#pragma comment(lib,"xinput9_1_0.lib")
#else
#pragma comment(lib,"xinput.lib")
#endif
static HWND window;
#ifndef MASSPS4_LEGACY
#include <wrl.h>
#endif
#ifndef MASSPS4_LEGACY
#include <WebView2.h>
#endif
#include <shlobj.h>
#pragma comment(lib,"ole32.lib")
#pragma comment(lib,"shell32.lib")
#ifndef MASSPS4_LEGACY
using Microsoft::WRL::Callback;
using Microsoft::WRL::ComPtr;
#endif
static HWND bar=nullptr, controls[5]={};static HFONT browserFont=nullptr;static HBRUSH browserBrush=nullptr;
static bool browsing=false, pending=false;static std::wstring notice;static std::vector<std::wstring> history;static std::wstring toast;static ULONGLONG toastStart=0;static void notify(const wchar_t* s){toast=s;toastStart=GetTickCount64();history.insert(history.begin(),s);if(history.size()>20)history.pop_back();}
static void openGuest(){
 wchar_t filename[32768]={};OPENFILENAMEW dialog={};dialog.lStructSize=sizeof(dialog);dialog.hwndOwner=window;dialog.lpstrFilter=L"Experimental ELF programs\0*.elf;*.bin\0All files\0*.*\0";dialog.lpstrFile=filename;dialog.nMaxFile=32768;dialog.Flags=OFN_FILEMUSTEXIST|OFN_PATHMUSTEXIST|OFN_NOCHANGEDIR;dialog.lpstrTitle=L"massPS4 Core - Open experimental ELF";
 if(!GetOpenFileNameW(&dialog))return;
 try{
#ifdef MASSPS4_XP
 char narrow[32768]={}; BOOL substituted=FALSE; if(!WideCharToMultiByte(CP_ACP,WC_NO_BEST_FIT_CHARS,filename,-1,narrow,sizeof(narrow),nullptr,&substituted)||substituted){notice=L"XP: file path must use local code page characters.";return;} std::ifstream f(narrow,std::ios::binary);
#else
 std::ifstream f(std::filesystem::path(filename),std::ios::binary);
#endif
if(!f){notice=L"Cannot open file";return;}masscore::GuestMemory memory;auto boot=masscore::loadElf(f,memory);if(!boot.ok){notice=L"Core: "+std::wstring(boot.error.begin(),boot.error.end());return;}auto cpu=masscore::runTestCpu(memory,boot.entry);if(cpu.halted&&cpu.rax==0x4d534f4e){sonic=masscore::Platformer{};sonicActive=true;sonicTick=GetTickCount64();}else if(cpu.halted)notice=L"Test program halted. RAX = "+std::to_wstring(cpu.rax);else notice=L"Core: "+std::wstring(cpu.error.begin(),cpu.error.end());}catch(const std::exception&){notice=L"Core: unable to allocate or load guest";}
}
#ifdef MASSPS4_LEGACY
static void browserLayout(){}
static void closeBrowser(){browsing=false;}
static void openBrowser(){notice=L"Internet Browser unavailable in offline Retro / Lite edition.";}
#else
static ComPtr<ICoreWebView2Controller> controller;
static ComPtr<ICoreWebView2> web;
static void browserLayout(){
 RECT r;GetClientRect(window,&r);
 if(!bar)return;
 MoveWindow(bar,0,0,r.right,64,TRUE);
 for(int i=0;i<4;i++)MoveWindow(controls[i],12+i*76,12,70,40,TRUE);
 MoveWindow(controls[4],320,12,r.right>420?r.right-420:1,40,TRUE);
 HWND go=GetDlgItem(bar,106);MoveWindow(go,r.right-88,12,76,40,TRUE);
 if(controller){RECT bounds={0,64,r.right,r.bottom};controller->put_Bounds(bounds);}
}
static void navigate(){
 if(!web)return;
 wchar_t value[4096]={};GetWindowTextW(controls[4],value,4096);
 std::wstring url=value;
 if(url.empty())return;
 if(url.find(L"://")==std::wstring::npos){if(url.find(L' ')!=std::wstring::npos||url.find(L'.')==std::wstring::npos){std::wstring q;for(wchar_t ch:url){if(ch==L' ')q+=L"+";else if(ch==L'&')q+=L"%26";else if(ch==L'#')q+=L"%23";else if(ch==L'%')q+=L"%25";else q+=ch;}url=L"https://www.google.com/search?q="+q;}else url=L"https://"+url;}
 if(url.rfind(L"https://",0)==0||url.rfind(L"http://",0)==0)web->Navigate(url.c_str());
}
static void closeBrowser(){
 browsing=false;ShowWindow(bar,SW_HIDE);
 if(controller)controller->put_IsVisible(FALSE);
 SetFocus(window);InvalidateRect(window,nullptr,FALSE);
}
static LRESULT CALLBACK addressProc(HWND h,UINT m,WPARAM w,LPARAM l,UINT_PTR,DWORD_PTR){if(m==WM_KEYDOWN&&w==VK_RETURN){navigate();return 0;}return DefSubclassProc(h,m,w,l);}
static LRESULT CALLBACK barProc(HWND h,UINT m,WPARAM w,LPARAM l){
 if(m==WM_CTLCOLOREDIT){SetTextColor((HDC)w,RGB(240,248,255));SetBkColor((HDC)w,RGB(17,38,69));return (LRESULT)browserBrush;}
 if(m==WM_DRAWITEM){auto d=(DRAWITEMSTRUCT*)l;HBRUSH b=CreateSolidBrush((d->itemState&ODS_SELECTED)?RGB(38,104,180):RGB(20,48,88));FillRect(d->hDC,&d->rcItem,b);DeleteObject(b);SetBkMode(d->hDC,TRANSPARENT);SetTextColor(d->hDC,RGB(245,250,255));SelectObject(d->hDC,browserFont);wchar_t t[64];GetWindowTextW(d->hwndItem,t,64);DrawTextW(d->hDC,t,-1,&d->rcItem,DT_CENTER|DT_VCENTER|DT_SINGLELINE);return TRUE;}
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
 WNDCLASSW cls={};cls.lpfnWndProc=barProc;cls.hInstance=GetModuleHandleW(nullptr);cls.lpszClassName=L"massPS4BrowserBar";browserBrush=CreateSolidBrush(RGB(17,38,69));browserFont=CreateFontW(-18,0,0,0,FW_NORMAL,0,0,0,DEFAULT_CHARSET,0,0,CLEARTYPE_QUALITY,0,L"Segoe UI");cls.hbrBackground=browserBrush;RegisterClassW(&cls);
 bar=CreateWindowW(cls.lpszClassName,L"",WS_CHILD|WS_VISIBLE,0,0,0,0,window,nullptr,cls.hInstance,nullptr);
 const wchar_t* names[]={L"Close",L"\u2190",L"\u2192",L"\u21bb"};
 for(int i=0;i<4;i++)controls[i]=CreateWindowW(L"BUTTON",names[i],WS_CHILD|WS_VISIBLE|BS_OWNERDRAW,0,0,0,0,bar,(HMENU)(INT_PTR)(101+i),cls.hInstance,nullptr);
 controls[4]=CreateWindowW(L"EDIT",L"https://www.google.com",WS_CHILD|WS_VISIBLE|WS_BORDER|ES_AUTOHSCROLL,0,0,0,0,bar,(HMENU)105,cls.hInstance,nullptr);
 CreateWindowW(L"BUTTON",L"Go",WS_CHILD|WS_VISIBLE|BS_OWNERDRAW,0,0,0,0,bar,(HMENU)106,cls.hInstance,nullptr);
 SendMessageW(controls[4],WM_SETFONT,(WPARAM)browserFont,TRUE);SetWindowSubclass(controls[4],addressProc,1,0);
 }
 ShowWindow(bar,SW_SHOW);browserLayout();
 if(controller){controller->put_IsVisible(TRUE);return;}
 if(pending)return;
 pending=true;
 PWSTR local=nullptr;std::wstring folder;
 if(SUCCEEDED(SHGetKnownFolderPath(FOLDERID_LocalAppData,0,nullptr,&local))){folder=std::wstring(local)+L"\\massPS4\\Browser";CoTaskMemFree(local);}
 auto fail=[](){pending=false;closeBrowser();notice=L"Unable to start Internet Browser. WebView2 Runtime is required.";InvalidateRect(window,nullptr,FALSE);};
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

#endif
static ULONGLONG boot=0;
static constexpr int bootDuration=8500;
static int idleMinutes=5;static bool vibration=false;static DWORD trophies=0;static DWORD records[13]={};static bool effects=true,music=true;static int theme=0,volume=50;
static void loadSettings(){HKEY k;if(RegOpenKeyExW(HKEY_CURRENT_USER,L"Software\\massPS4",0,KEY_READ,&k)!=ERROR_SUCCESS)return;auto get=[&](const wchar_t* n,DWORD d){DWORD size=4,type=0,v=d;if(RegQueryValueExW(k,n,nullptr,&type,reinterpret_cast<BYTE*>(&v),&size)!=ERROR_SUCCESS||type!=REG_DWORD)return d;return v;};theme=get(L"Theme",0)%5;volume=get(L"Volume",50)%101;music=get(L"Music",1)!=0;effects=get(L"Effects",1)!=0;idleMinutes=get(L"IdleMinutes",5)%11;vibration=get(L"Vibration",0)!=0;trophies=get(L"Trophies",0);for(int i=0;i<13;i++){auto n=L"Record"+std::to_wstring(i);records[i]=get(n.c_str(),0);}RegCloseKey(k);}
static void saveSettings(){HKEY k;if(RegCreateKeyExW(HKEY_CURRENT_USER,L"Software\\massPS4",0,nullptr,0,KEY_WRITE,nullptr,&k,nullptr)!=ERROR_SUCCESS)return;auto put=[&](const wchar_t* n,DWORD v){RegSetValueExW(k,n,0,REG_DWORD,reinterpret_cast<const BYTE*>(&v),4);};put(L"Theme",theme);put(L"Volume",volume);put(L"Music",music);put(L"Effects",effects);put(L"IdleMinutes",idleMinutes);put(L"Vibration",vibration);put(L"Trophies",trophies);for(int i=0;i<13;i++){auto n=L"Record"+std::to_wstring(i);put(n.c_str(),records[i]);}RegCloseKey(k);}
static void award(DWORD bit,const wchar_t* name){if(!(trophies&bit)){trophies|=bit;saveSettings();notify(name);}}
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
static bool locked=false;static ULONGLONG lastInput=0;static bool quick=false;static int quickItem=0;static bool full=false, login=true, upper=false, detail=false;
static int game=0,score=0,gx=10,gy=7,dx=1,dy=0,fx=15,fy=7,paddle=7,ballx=10,bally=7,bvx=1,bvy=1;static const wchar_t* gameNames[]={L"Snake",L"Pong - Solo",L"Breakout",L"Dodge",L"Catch",L"Racer",L"Space Shooter",L"Target Hunt",L"Memory",L"Tic Tac Toe",L"2048",L"Maze",L"Reaction"};
static int gridGame[16],cursor=0,turn=0,target=0;static double ax=10,ay=7,elapsed=0;static unsigned seed=12345;static unsigned rnd(unsigned n){seed=seed*1664525u+1013904223u;return (seed>>8)%n;}
static double px=7,bx=10,by=7,vx=10,vy=7;static bool bricks[40];static ULONGLONG motionTick=0;static std::vector<POINT> previousSnake;static bool gamePaused=false;static bool gameOver=false;static ULONGLONG gameTick=0;static std::vector<POINT> snake;static void startGame(int g){game=g;gamePaused=false;score=0;gameOver=false;gx=10;gy=7;dx=1;dy=0;fx=15;fy=7;paddle=7;ballx=10;bally=7;bvx=1;bvy=1;snake={{10,7},{9,7},{8,7}};previousSnake=snake;for(auto &v:gridGame)v=0;cursor=turn=0;target=rnd(9);ax=10;ay=7;elapsed=0;if(g==11){gridGame[0]=2;gridGame[5]=2;}px=7;bx=10;by=7;vx=10;vy=7;for(auto &b:bricks)b=true;motionTick=gameTick=GetTickCount64();}
static const wchar_t* storeNames[]={L"Neon Runner",L"Bubble Pop",L"Brick Master",L"Color Switch",L"Space Defender",L"Fruit Catch",L"Flappy Bird",L"Stack Tower",L"Geometry Runner",L"Pinball",L"Sudoku",L"Minesweeper",L"Match 3",L"Block Puzzle",L"Nonogram",L"Word Search",L"Mahjong",L"Connect Four",L"Lights Out",L"Sliding Puzzle",L"Drift Racing",L"Highway Racer",L"Rally",L"Kart Racing",L"Traffic Racer",L"massSonic",L"Pixel Adventure",L"Ninja Run",L"Jungle Escape",L"Ice World",L"Football",L"Basketball",L"Bowling",L"Golf",L"Air Hockey",L"Chess",L"Checkers",L"Solitaire",L"Reversi",L"Dominoes",L"Tank Battle",L"Asteroid Attack",L"Zombie Survival",L"Alien Defense",L"Boss Arena",L"Fishing",L"Mini Farm",L"City Builder",L"Cookie Factory",L"Virtual Pet"}; static int storeFilter=0; static int newGame=-1,newCursor=0,newMoves=0,newWinner=0; static unsigned lights=0; static int connectBoard[42]={}; static bool newPaused=false; static void resetNew(int id){newGame=id;newCursor=0;newMoves=0;newWinner=0;newPaused=false;lights=0;for(int &v:connectBoard)v=0;if(id==18){for(int i=0;i<12;i++){int q=(i*7+3)%25;lights^=1u<<q;if(q%5)lights^=1u<<(q-1);if(q%5<4)lights^=1u<<(q+1);if(q>=5)lights^=1u<<(q-5);if(q<20)lights^=1u<<(q+5);}}} static bool readyGame(int id){return id==17||id==18;} static bool connectWin(int p){for(int y=0;y<6;y++)for(int x=0;x<7;x++)for(int d=0;d<4;d++){int dx=d==0?0:1,dy=d==0?1:d==1?0:d==2?1:-1;int xx=x+3*dx,yy=y+3*dy;if(xx<0||xx>=7||yy<0||yy>=6)continue;bool ok=true;for(int j=0;j<4;j++)if(connectBoard[(y+j*dy)*7+x+j*dx]!=p)ok=false;if(ok)return true;}return false;} static bool storeInfo=false; static int storeFirst(){return storeFilter==0?0:storeFilter==1?0:storeFilter==2?10:storeFilter==3?20:storeFilter==4?30:40;} static int storeCount(){return storeFilter==0?50:10;} static const wchar_t* storeCategories[]={L"All games",L"Arcade",L"Puzzle",L"Racing / Platform",L"Sports / Board",L"Action / Casual"}; static int selected=0, functionIndex=0, item=0; static int profile=0,folder=0; static std::vector<std::wstring> profiles={L"massPS4"};static bool editingProfile=false,creatingProfile=false;static std::wstring profileDraft;static void saveProfiles(){HKEY h;if(RegCreateKeyExW(HKEY_CURRENT_USER,L"Software\\massPS4",0,nullptr,0,KEY_WRITE,nullptr,&h,nullptr)!=ERROR_SUCCESS)return;std::wstring data;for(auto &s:profiles){data+=s;data+=L'\n';}RegSetValueExW(h,L"Profiles",0,REG_SZ,reinterpret_cast<const BYTE*>(data.c_str()),DWORD((data.size()+1)*sizeof(wchar_t)));RegCloseKey(h);}static void loadProfiles(){HKEY h;if(RegOpenKeyExW(HKEY_CURRENT_USER,L"Software\\massPS4",0,KEY_READ,&h)!=ERROR_SUCCESS)return;wchar_t buf[256]={};DWORD bytes=sizeof(buf),type=0;if(RegQueryValueExW(h,L"Profiles",nullptr,&type,reinterpret_cast<BYTE*>(buf),&bytes)==ERROR_SUCCESS&&type==REG_SZ){buf[255]=0;std::wstring data=buf;std::vector<std::wstring> list;size_t pos=0;while(pos<data.size()&&list.size()<8){auto end=data.find(L'\n',pos);if(end==std::wstring::npos)break;if(end>pos&&end-pos<=20)list.push_back(data.substr(pos,end-pos));pos=end+1;}if(!list.empty())profiles=list;}RegCloseKey(h);} static const wchar_t* folders[]={L"All games",L"Arcade",L"Puzzle"}; static int libraryIds[3][14]={{0,1,2,3,4,5,6,7,8,9,10,11,12,13},{0,1,2,3,4,5,6,7,12},{8,9,10,11}}; static int libraryCounts[]={14,9,4};
static double tileFocus[6]={1,0,0,0,0};static double functionFocus[7]={};static double functionCursor=0;static double settingsCursor=0,settingsScroll=0;
static ULONGLONG transitionStart=0, signInStart=0;
static WINDOWPLACEMENT placement={sizeof(WINDOWPLACEMENT)};
static const wchar_t* tiles[]={L"What's New",L"Library",L"Internet Browser",L"Settings",L"Power",L"massPS Store"};
static const wchar_t* functions[]={L"Notifications",L"Friends",L"Messages",L"Profile",L"Trophies",L"Settings",L"Power"};
void toggle(){
 if(!full){GetWindowPlacement(window,&placement); MONITORINFO m={sizeof(m)};GetMonitorInfo(MonitorFromWindow(window,MONITOR_DEFAULTTONEAREST),&m);SetWindowLongPtr(window,GWL_STYLE,WS_POPUP|WS_VISIBLE|WS_CLIPCHILDREN);SetWindowPos(window,HWND_TOP,m.rcMonitor.left,m.rcMonitor.top,m.rcMonitor.right-m.rcMonitor.left,m.rcMonitor.bottom-m.rcMonitor.top,SWP_FRAMECHANGED);}
 else{SetWindowLongPtr(window,GWL_STYLE,WS_OVERLAPPEDWINDOW|WS_VISIBLE|WS_CLIPCHILDREN);SetWindowPlacement(window,&placement);SetWindowPos(window,nullptr,0,0,0,0,SWP_NOMOVE|SWP_NOSIZE|SWP_NOZORDER|SWP_FRAMECHANGED);}full=!full;
}
static int page(){return upper?functionIndex:(selected==3?5:selected==4?6:selected==1?8:selected==5?9:7);}
static const wchar_t* settings[]={L"Theme",L"System Music",L"Key Tone",L"Sound Volume",L"Fullscreen",L"System Information",L"System Software Update",L"Date and Time",L"Devices",L"Network",L"Storage",L"Language",L"Power Save Settings",L"Controller Vibration",L"Screen Lock Timeout"};
static const wchar_t* themes[]={L"Original Blue",L"Midnight",L"Emerald",L"Violet",L"Sunset"};
void key(WPARAM k){lastInput=GetTickCount64();if(locked){locked=false;return;}
 if(newGame>=0){if(k==VK_ESCAPE){newGame=-1;transitionStart=GetTickCount64();return;}if(k==VK_F2||k=='P'){newPaused=!newPaused;return;}if(newPaused)return;if(newWinner){if(k==VK_RETURN)resetNew(newGame);return;}int n=newGame==17?7:25;if(k==VK_LEFT)newCursor=(newCursor+n-1)%n;if(k==VK_RIGHT)newCursor=(newCursor+1)%n;if(newGame==18){if(k==VK_UP)newCursor=(newCursor+20)%25;if(k==VK_DOWN)newCursor=(newCursor+5)%25;}if(k==VK_RETURN||k==VK_SPACE){if(newGame==17){for(int y=5;y>=0;y--)if(!connectBoard[y*7+newCursor]){int p=1+newMoves%2;connectBoard[y*7+newCursor]=p;++newMoves;if(connectWin(p))newWinner=p;else if(newMoves==42)newWinner=3;break;}}else{int q=newCursor;lights^=1u<<q;if(q%5)lights^=1u<<(q-1);if(q%5<4)lights^=1u<<(q+1);if(q>=5)lights^=1u<<(q-5);if(q<20)lights^=1u<<(q+5);++newMoves;if(!lights)newWinner=1;}}return;}if(sonicActive){if(k==VK_ESCAPE)sonicActive=false;else if(k==VK_RETURN&&sonic.finished)sonic=masscore::Platformer{};return;}if(game){if(k==VK_F2||k=='P'){gamePaused=!gamePaused;motionTick=gameTick=GetTickCount64();return;}if(k==VK_ESCAPE){game=0;return;}if(gameOver){if(k==VK_RETURN)startGame(game);return;}if(gamePaused)return;if(game>=4){if(game==9||game==10||game==11){int side=game==10?3:4;if(game==11){int d=k==VK_LEFT?-1:k==VK_RIGHT?1:k==VK_UP?-4:k==VK_DOWN?4:0;if(d){bool changed=false;for(int pass=0;pass<4;pass++)for(int j=0;j<16;j++){int i=d>0?15-j:j,n=i+d;if(n<0||n>=16||(abs(d)==1&&i/4!=n/4)||!gridGame[i])continue;if(!gridGame[n]){gridGame[n]=gridGame[i];gridGame[i]=0;changed=true;}else if(gridGame[n]==gridGame[i]&&pass==0){gridGame[n]*=2;score+=gridGame[n];gridGame[i]=0;changed=true;}}if(changed){for(int j=0;j<16;j++){int i=(target+j)%16;if(!gridGame[i]){gridGame[i]=2;break;}}target=rnd(16);}}}else{if(k==VK_LEFT)cursor=(cursor+side*side-1)%(side*side);if(k==VK_RIGHT)cursor=(cursor+1)%(side*side);if(k==VK_UP)cursor=(cursor+side*side-side)%(side*side);if(k==VK_DOWN)cursor=(cursor+side)%(side*side);if(k==VK_RETURN){if(game==9){if(cursor==target){++score;target=rnd(16);}else gameOver=true;}else if(!gridGame[cursor]){gridGame[cursor]=1+turn%2;++turn;const int lines[8][3]={{0,1,2},{3,4,5},{6,7,8},{0,3,6},{1,4,7},{2,5,8},{0,4,8},{2,4,6}};for(auto &l:lines)if(gridGame[l[0]]&&gridGame[l[0]]==gridGame[l[1]]&&gridGame[l[1]]==gridGame[l[2]]){score=gridGame[l[0]];gameOver=true;}if(turn==9)gameOver=true;}}}}else if(game==13&&k==VK_RETURN){if(elapsed>2){++score;elapsed=0;}else gameOver=true;}else if(game==7&&k==VK_RETURN){if(fabs(ax-bx)<2){++score;by=0;bx=rnd(18)+1;}}return;}if(game==1){if(k==VK_LEFT&&dx==0){dx=-1;dy=0;}else if(k==VK_RIGHT&&dx==0){dx=1;dy=0;}else if(k==VK_UP&&dy==0){dx=0;dy=-1;}else if(k==VK_DOWN&&dy==0){dx=0;dy=1;}}return;}if(!notice.empty()){if(k==VK_RETURN||k==VK_ESCAPE)notice.clear();return;}if(k==VK_F11){toggle();return;}
 if(GetTickCount64()-boot<bootDuration)return;
 if(k==VK_LEFT||k==VK_RIGHT||k==VK_UP||k==VK_DOWN)sound(1);else if(k==VK_RETURN)sound(2);else if(k==VK_ESCAPE)sound(3);
 if(browsing){if(k==VK_ESCAPE)closeBrowser();return;}
 if(!login&&k==VK_F2){quick=!quick;quickItem=0;transitionStart=GetTickCount64();return;}
 if(quick){if(k==VK_ESCAPE){quick=false;return;}if(k==VK_UP)quickItem=(quickItem+4)%5;if(k==VK_DOWN)quickItem=(quickItem+1)%5;if(k==VK_RETURN){switch(quickItem){case 0:music=!music;if(music)startMusic();else stopMusic();break;case 1:effects=!effects;break;case 2:toggle();break;case 3:quick=false;detail=false;login=true;stopMusic();break;case 4:DestroyWindow(window);break;}saveSettings();}return;}
 if(login){if(signInStart)return;if(editingProfile){if(k==VK_ESCAPE){editingProfile=false;return;}if(k==VK_BACK&&!profileDraft.empty())profileDraft.pop_back();if(k==VK_RETURN&&!profileDraft.empty()){if(creatingProfile){profiles.push_back(profileDraft);profile=int(profiles.size())-1;}else profiles[profile]=profileDraft;saveProfiles();editingProfile=false;}return;}int n=int(profiles.size());if(k==VK_LEFT)profile=(profile+n-1)%n;if(k==VK_RIGHT)profile=(profile+1)%n;if(k==VK_INSERT&&n<8){creatingProfile=true;editingProfile=true;profileDraft.clear();return;}if(k==VK_F2){creatingProfile=false;editingProfile=true;profileDraft=profiles[profile];return;}if(k==VK_DELETE&&n>1){if(MessageBoxW(window,L"Delete selected local profile?",L"massPS4",MB_YESNO|MB_ICONQUESTION)==IDYES){profiles.erase(profiles.begin()+profile);if(profile>=int(profiles.size()))profile=int(profiles.size())-1;saveProfiles();}return;}if(k==VK_RETURN){signInStart=GetTickCount64();sound(4);}return;}
 if(k==VK_ESCAPE){if(detail&&page()==9&&storeInfo){storeInfo=false;transitionStart=GetTickCount64();return;}if(detail)detail=false;else return;transitionStart=GetTickCount64();return;}
 if(detail){int p=page();if(p==9){if(storeInfo){if(k==VK_RETURN){int id=storeFirst()+item;if(readyGame(id))resetNew(id);else storeInfo=false;transitionStart=GetTickCount64();}return;}int n=storeCount();if(k==VK_TAB||k==VK_PRIOR||k==VK_NEXT){storeFilter=(storeFilter+(k==VK_PRIOR?5:1))%6;item=0;return;}if(k==VK_LEFT)item=(item+n-1)%n;if(k==VK_RIGHT)item=(item+1)%n;if(k==VK_UP)item=(item+n-4)%n;if(k==VK_DOWN)item=(item+4)%n;if(k==VK_RETURN){storeInfo=true;transitionStart=GetTickCount64();}return;}if(p==8){int n=p==8?libraryCounts[folder]:13;if(k==VK_TAB){folder=(folder+1)%3;item=0;}if(k==VK_LEFT)item=(item+n-1)%n;if(k==VK_RIGHT)item=(item+1)%n;if(k==VK_UP)item=(item+n-4%n)%n;if(k==VK_DOWN)item=(item+4)%n;if(k==VK_RETURN){int id=p==8?libraryIds[folder][item]:item;if(id==13)openGuest();else startGame(id+1);}return;}int n=p==5?15:p==6?3:p==8?14:1;if(k==VK_UP)item=(item+n-1)%n;if(k==VK_DOWN)item=(item+1)%n;
 if(p==8&&k==VK_RETURN){if(item==13)openGuest();else startGame(item+1);return;}if(k==VK_RETURN||k==VK_LEFT||k==VK_RIGHT){int d=k==VK_LEFT?-1:1;if(p==5){switch(item){case 0:theme=(theme+5+d)%5;notify(L"Theme applied");award(2,L"Trophy earned: Personal Style");break;case 1:music=!music;if(music)startMusic();else stopMusic();break;case 2:effects=!effects;break;case 3:volume=(volume+110+d*10)%110;break;case 4:toggle();break;case 5:notice=L"System Information";break;case 6:notice=L"System Software Update";break;case 7:notice=L"Date and Time";break;case 8:notice=L"Devices";break;case 9:notice=L"Network";break;case 10:notice=L"Storage";break;case 11:notice=L"Language";break;case 12:notice=L"Power Save Settings";break;case 13:vibration=!vibration;notify(vibration?L"Controller vibration enabled":L"Controller vibration disabled");break;case 14:idleMinutes=idleMinutes==0?1:idleMinutes==1?5:idleMinutes==5?10:0;break;}saveSettings();}else if(p==6&&k==VK_RETURN){if(item==2)DestroyWindow(window);else{login=true;detail=false;stopMusic();transitionStart=GetTickCount64();}}}return;}
 if(k==VK_UP)upper=true;
 if(k==VK_DOWN)upper=false;
 if(k==VK_LEFT){if(upper)functionIndex=(functionIndex+6)%7;else selected=(selected+5)%6;}
 if(k==VK_RIGHT){if(upper)functionIndex=(functionIndex+1)%7;else selected=(selected+1)%6;}
 if(k==VK_RETURN){if(!upper&&selected==2){award(4,L"Trophy earned: Explorer");openBrowser();return;}detail=true;item=0;storeInfo=false;settingsCursor=0;settingsScroll=0;transitionStart=GetTickCount64();}
}
void label(HDC dc,int x,int y,int size,const wchar_t* s){HFONT f=CreateFontW(-size,0,0,0,FW_LIGHT,0,0,0,DEFAULT_CHARSET,0,0,CLEARTYPE_QUALITY,0,L"Segoe UI");auto old=SelectObject(dc,f);TextOutW(dc,x,y,s,lstrlenW(s));SelectObject(dc,old);DeleteObject(f);}
void centered(HDC dc,int W,int y,int size,const wchar_t* s){HFONT f=CreateFontW(-size,0,0,0,FW_LIGHT,0,0,0,DEFAULT_CHARSET,0,0,CLEARTYPE_QUALITY,0,L"Segoe UI");auto old=SelectObject(dc,f);SIZE z;GetTextExtentPoint32W(dc,s,lstrlenW(s),&z);TextOutW(dc,(W-z.cx)/2,y,s,lstrlenW(s));SelectObject(dc,old);DeleteObject(f);}
void artwork(HDC dc,int x,int y,int s,int kind){
 using namespace Gdiplus;
 POINT origin={0,0};GetViewportOrgEx(dc,&origin);
 Graphics g(dc);g.SetSmoothingMode(SmoothingModeAntiAlias);g.SetPixelOffsetMode(PixelOffsetModeHighQuality);
 g.TranslateTransform(float(x+origin.x),float(y+origin.y));g.ScaleTransform(s/100.f,s/100.f);
 g.SetCompositingQuality(CompositingQualityHighQuality);g.SetInterpolationMode(InterpolationModeHighQualityBicubic);Pen p(Color(255,245,250,255),3.5f);p.SetStartCap(LineCapRound);p.SetEndCap(LineCapRound);p.SetLineJoin(LineJoinRound);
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
 case WM_CREATE:lastInput=GetTickCount64();loadSettings();loadProfiles();boot=GetTickCount64();sound(0);
#ifdef MASSPS4_LEGACY
SetTimer(h,1,33,nullptr);
#else
SetTimer(h,1,16,nullptr);
#endif
return 0;
 case WM_CHAR:if(login&&editingProfile&&w>=32&&w!=127&&profileDraft.size()<20){profileDraft+=wchar_t(w);InvalidateRect(h,nullptr,FALSE);}return 0;
 case WM_KEYDOWN:key(w);
#ifdef MASSPS4_XP
settingsCursor=item;settingsScroll=item>5?item-5:0;functionCursor=functionIndex;for(int i=0;i<7;i++)functionFocus[i]=upper&&functionIndex==i?1:0;for(int i=0;i<6;i++)tileFocus[i]=!upper&&selected==i?1:0;
#endif
InvalidateRect(h,nullptr,FALSE);return 0;
 case WM_TIMER:{
#ifdef MASSPS4_XP
 static bool wasAnimated=false,wasLocked=false; static ULONGLONG lastFrame=0; static unsigned lastMinute=9999;
#endif
if(sonicActive){auto now=GetTickCount64();XINPUT_STATE st={};XInputGetState(0,&st);auto b=st.Gamepad.wButtons;sonic.tick((now-sonicTick)/1000.0,(GetAsyncKeyState(VK_LEFT)&0x8000)||(b&XINPUT_GAMEPAD_DPAD_LEFT),(GetAsyncKeyState(VK_RIGHT)&0x8000)||(b&XINPUT_GAMEPAD_DPAD_RIGHT),(GetAsyncKeyState(VK_SPACE)&0x8000)||(b&XINPUT_GAMEPAD_A));sonicTick=now;}if(game==1&&!gamePaused&&!gameOver&&GetTickCount64()-gameTick>=140){gameTick=GetTickCount64();if(game==1){previousSnake=snake;gx+=dx;gy+=dy;bool eat=gx==fx&&gy==fy;if(!eat)snake.pop_back();if(gx<0||gx>=20||gy<0||gy>=15)gameOver=true;for(auto p:snake)if(p.x==gx&&p.y==gy)gameOver=true;if(!gameOver){snake.insert(snake.begin(),POINT{gx,gy});if(eat){++score;if(snake.size()==300)gameOver=true;else{for(int j=0;j<300;j++){int q=(int(GetTickCount64()%300)+j)%300;bool used=false;for(auto p:snake)if(p.x==q%20&&p.y==q/20)used=true;if(!used){fx=q%20;fy=q/20;break;}}}}}}else{ballx+=bvx;bally+=bvy;if(bally<=0||bally>=14)bvy=-bvy;if(ballx>=19)bvx=-1;if(ballx==1&&bvx<0&&abs(bally-paddle)<=2){bvx=1;++score;}if(ballx<0)gameOver=true;}}if(game>=2&&game<=3&&!gamePaused&&!gameOver){ULONGLONG now=GetTickCount64();double dt=(now-motionTick)/1000.0;if(dt>.05)dt=.05;motionTick=now;XINPUT_STATE gs={};XInputGetState(0,&gs);WORD held=gs.Gamepad.wButtons;bool neg=(GetAsyncKeyState(game==2?VK_UP:VK_LEFT)&0x8000)||(held&(game==2?XINPUT_GAMEPAD_DPAD_UP:XINPUT_GAMEPAD_DPAD_LEFT));bool pos=(GetAsyncKeyState(game==2?VK_DOWN:VK_RIGHT)&0x8000)||(held&(game==2?XINPUT_GAMEPAD_DPAD_DOWN:XINPUT_GAMEPAD_DPAD_RIGHT));px+=(int(pos)-int(neg))*16*dt;double limit=game==2?12:17;if(px<2)px=2;if(px>limit)px=limit;bx+=vx*dt;by+=vy*dt;if(game==2){if(by<0){by=0;vy=fabs(vy);}if(by>14){by=14;vy=-fabs(vy);}if(bx>19){bx=19;vx=-fabs(vx);}if(bx<1&&vx<0&&fabs(by-px)<2.5){bx=1;vx=fabs(vx);++score;}if(bx<0)gameOver=true;}else{if(bx<0){bx=0;vx=fabs(vx);}if(bx>19){bx=19;vx=-fabs(vx);}if(by<0){by=0;vy=fabs(vy);}if(by>13&&vy>0&&fabs(bx-px)<2.5){by=13;vy=-fabs(vy);}if(by>15)gameOver=true;for(int j=0;j<40;j++)if(bricks[j]&&bx>=j%10*2&&bx<j%10*2+2&&by>=j/10+1&&by<j/10+2){bricks[j]=false;vy=-vy;++score;break;}if(score==40)gameOver=true;}}if(game>=4&&!gamePaused&&!gameOver){ULONGLONG now=GetTickCount64();double dt=(now-motionTick)/1000.0;if(dt>.05)dt=.05;motionTick=now;elapsed+=dt;XINPUT_STATE gs={};XInputGetState(0,&gs);auto held=[&](int k,WORD b){return (GetAsyncKeyState(k)&0x8000)||(gs.Gamepad.wButtons&b);};double mx=int(held(VK_RIGHT,XINPUT_GAMEPAD_DPAD_RIGHT))-int(held(VK_LEFT,XINPUT_GAMEPAD_DPAD_LEFT)),my=int(held(VK_DOWN,XINPUT_GAMEPAD_DPAD_DOWN))-int(held(VK_UP,XINPUT_GAMEPAD_DPAD_UP));if(game>=4&&game<=8||game==12){ax+=mx*10*dt;ay+=my*10*dt;if(ax<0)ax=0;if(ax>19)ax=19;if(ay<0)ay=0;if(ay>14)ay=14;if(game==12){if(ax>9&&ax<11&&ay<11)ax=mx>0?9:11;if(ax>18&&ay<2){score=1;gameOver=true;}}else if(game==8){if(fabs(ax-bx)<1&&fabs(ay-by)<1){++score;bx=rnd(19);by=rnd(14);}}else{by+=dt*(game==6?10:5);if(by>14){if(game==5&&fabs(ax-bx)>2)gameOver=true;else if(game==5)++score;else if(game!=7)++score;by=0;bx=rnd(19);}if((game==4||game==6||game==7)&&fabs(ax-bx)<1&&fabs(ay-by)<1)gameOver=true;}}}if(game&&score>int(records[game-1])){records[game-1]=score;saveSettings();}if(!sonicActive&&!game&&!login&&!browsing&&idleMinutes&&GetTickCount64()-lastInput>ULONGLONG(idleMinutes)*60000)locked=true;if(signInStart&&GetTickCount64()-signInStart>=1250){login=false;signInStart=0;lastInput=GetTickCount64();startMusic();notify(L"Welcome back, massPS4");award(1,L"Trophy earned: First Sign-In");transitionStart=GetTickCount64();}static WORD last=0;XINPUT_STATE s={};WORD b=XInputGetState(0,&s)==ERROR_SUCCESS?s.Gamepad.wButtons:0;WORD p=b&~last;last=b;const WORD masks[]={XINPUT_GAMEPAD_DPAD_LEFT,XINPUT_GAMEPAD_DPAD_RIGHT,XINPUT_GAMEPAD_DPAD_UP,XINPUT_GAMEPAD_DPAD_DOWN,XINPUT_GAMEPAD_A,XINPUT_GAMEPAD_B,XINPUT_GAMEPAD_START};const WPARAM keys[]={VK_LEFT,VK_RIGHT,VK_UP,VK_DOWN,VK_RETURN,VK_ESCAPE,VK_F2};for(int i=0;i<7;i++)if(p&masks[i])key(keys[i]);{static ULONGLONG pulse=0;if(p&&vibration)pulse=GetTickCount64()+85;XINPUT_VIBRATION v={};if(vibration&&GetTickCount64()<pulse){v.wLeftMotorSpeed=9000;v.wRightMotorSpeed=4500;}XInputSetState(0,&v);}
#ifdef MASSPS4_XP
 settingsCursor=item;settingsScroll=item>5?item-5:0;functionCursor=functionIndex;for(int i=0;i<7;i++)functionFocus[i]=upper&&functionIndex==i?1:0;for(int i=0;i<6;i++)tileFocus[i]=!upper&&selected==i?1:0;
#endif
if(detail){settingsCursor+=(item-settingsCursor)*.20;settingsScroll+=((item>5?item-5:0)-settingsScroll)*.20;}functionCursor+=(functionIndex-functionCursor)*.19;for(int i=0;i<7;i++)functionFocus[i]+=((upper&&functionIndex==i?1.0:0.0)-functionFocus[i])*.19;for(int i=0;i<6;i++)tileFocus[i]+=((!upper&&selected==i?1.0:0.0)-tileFocus[i])*.17;
#ifdef MASSPS4_XP
 ULONGLONG now=GetTickCount64(); SYSTEMTIME clock;GetLocalTime(&clock);unsigned minute=clock.wHour*60+clock.wMinute;
 bool animated=now-boot<bootDuration||signInStart||(transitionStart&&now-transitionStart<320)||(!toast.empty()&&now-toastStart<3600)||(game&&!gamePaused&&!gameOver)||sonicActive;
 if(!IsIconic(h)&&((animated&&now-lastFrame>=66)||wasAnimated!=animated||wasLocked!=locked||minute!=lastMinute)){InvalidateRect(h,nullptr,FALSE);lastFrame=now;}
 wasAnimated=animated;wasLocked=locked;lastMinute=minute;
#else
 InvalidateRect(h,nullptr,FALSE);
#endif
 return 0;}
 case WM_ERASEBKGND:return 1;
 case WM_PAINT:{PAINTSTRUCT ps;HDC out=BeginPaint(h,&ps);RECT r;GetClientRect(h,&r);int W=r.right,H=r.bottom;if(W<1||H<1){EndPaint(h,&ps);return 0;}HDC dc=CreateCompatibleDC(out);HBITMAP bmp=CreateCompatibleBitmap(out,W,H);auto old=SelectObject(dc,bmp);{
 using namespace Gdiplus;
 Graphics g(dc);g.SetSmoothingMode(SmoothingModeAntiAlias);
 LinearGradientBrush bg(Point(0,0),Point(0,H),login?Color(255,6,87,155):theme==0?Color(255,6,54,112):theme==1?Color(255,5,16,32):theme==2?Color(255,5,90,65):theme==3?Color(255,70,24,110):Color(255,130,45,30),login?Color(255,1,7,47):Color(255,0,0,0));g.FillRectangle(&bg,0,0,W,H);
 #ifdef MASSPS4_XP
 float drift=0;
#else
 float drift=float(sin(GetTickCount64()*.00025)*W*.025);
#endif
 GraphicsPath ribbon;ribbon.StartFigure();ribbon.AddBezier(-W*.1f,H*.15f,W*.25f,H*.52f,W*.65f,H*.49f,W*.83f,H*1.12f);ribbon.AddBezier(W*.83f,H*1.12f,W*.55f,H*.58f,W*.17f,H*.52f,-W*.1f,H*.25f);ribbon.CloseFigure();
 g.TranslateTransform(drift,0);SolidBrush glow(login?Color(35,28,130,255):Color(80,8,63,130));g.FillPath(&glow,&ribbon);
#ifndef MASSPS4_XP
for(int i=0;i<32;i++){float x=float(fmod(i*137.31+GetTickCount64()*.006*(1+i%3),W+20.0))-10;float y=float(H*(.18+.72*(sin(i*2.39)*.5+.5))+sin(GetTickCount64()*.0006+i)*12);SolidBrush particle(Color(20+i%4*9,150,205,255));g.FillEllipse(&particle,x,y,2.f+i%3,2.f+i%3);}
#endif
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
 double t=double(GetTickCount64()-signInStart)/1250.0;if(t>1)t=1;double e=t*t*(3-2*t);
 int s=int(W*.14*(1-.08*e)),x=(W-s)/2,y=int(H*.39-H*.12*e);
 RECT tile={x,y,x+s,y+H*36/100};HBRUSH blue=CreateSolidBrush(RGB(24,75,160));FillRect(dc,&tile,blue);DeleteObject(blue);FrameRect(dc,&tile,(HBRUSH)GetStockObject(WHITE_BRUSH));artwork(dc,x+s/6,y+s/10,s*2/3,10);label(dc,x+12,y+H*25/100,W/55,L"massPS4");
 }else if(login){
 {using namespace Gdiplus;Graphics g(dc);g.SetSmoothingMode(SmoothingModeAntiAlias);g.TranslateTransform(float(W/18),float(H/15));float s=W/1000.f;g.ScaleTransform(s,s);Pen p(Color(255,255,255,255),5.f);g.DrawLine(&p,0,45,0,0);g.DrawLine(&p,0,0,36,0);g.DrawLine(&p,36,0,36,22);g.DrawLine(&p,36,22,10,22);g.DrawLine(&p,80,0,48,0);g.DrawLine(&p,48,0,48,22);g.DrawLine(&p,48,22,80,22);g.DrawLine(&p,80,22,80,45);g.DrawLine(&p,80,45,48,45);g.DrawLine(&p,116,0,92,30);g.DrawLine(&p,92,30,132,30);g.DrawLine(&p,124,0,124,45);}
 centered(dc,W,H/5,W/43,L"Welcome Back to PlayStation");
 XINPUT_STATE state={};bool connected=XInputGetState(0,&state)==ERROR_SUCCESS;
 centered(dc,W,H/5+H/16,W/55,connected?L"Wireless controller connected.":L"Keyboard connected.");
 centered(dc,W,H/5+H/10,W/55,L"Who is using this controller?");
 int first=(profile/4)*4,count=int(profiles.size())-first;if(count>4)count=4;for(int j=first;j<first+count;j++){int x=(W-count*W*18/100)/2+(j-first)*W*18/100,y=H*39/100,s=W*14/100;RECT tile={x,y,x+s,y+H*36/100};HBRUSH blue=CreateSolidBrush(RGB(24,75,160));FillRect(dc,&tile,blue);DeleteObject(blue);if(j==profile)FrameRect(dc,&tile,(HBRUSH)GetStockObject(WHITE_BRUSH));artwork(dc,x+s/6,y+s/10,s*2/3,10);label(dc,x+12,y+H*25/100,W/55,profiles[j].c_str());}if(editingProfile){label(dc,W/8,H*78/100,W/45,(L"Name: "+profileDraft+L"  |  Enter to save").c_str());}RECT line={0,H*87/100,W,H*87/100+1};FillRect(dc,&line,(HBRUSH)GetStockObject(GRAY_BRUSH));
 label(dc,W/18,H-55,20,L"Enter / A - Sign in   Insert - New   F2 - Rename   Delete - Remove");
 }else if(detail){label(dc,W/18,H/9,W/30,upper?functions[functionIndex]:tiles[selected]);{using namespace Gdiplus;Graphics g(dc);Pen line(Color(100,220,240,255),1.f);g.DrawLine(&line,W/18,H/5,W*17/18,H/5);}int p=page();if(p==5||p==6){const wchar_t* power[]={L"Log Out",L"Return to Login",L"Exit massPS4"};int n=p==5?15:3;int saved=SaveDC(dc);IntersectClipRect(dc,W/12,H/3-8,W*11/12,H/3+6*H/13);int cy=int(H/3+(settingsCursor-settingsScroll)*(H/13));{using namespace Gdiplus;Graphics g(dc);g.SetSmoothingMode(SmoothingModeAntiAlias);SolidBrush fill(Color(48,120,180,255));g.FillRectangle(&fill,W/10,cy-5,W*8/10,H/14+5);Pen border(Color(245,255,255,255),2.f);g.DrawRectangle(&border,W/10,cy-5,W*8/10,H/14+5);}for(int i=0;i<n;i++){int y=int(H/3+(i-settingsScroll)*(H/13));if(y<H/3-H/13||y>H/3+6*H/13)continue;label(dc,W/8,y,W/48,p==5?settings[i]:power[i]);if(p==5){std::wstring value=i==0?themes[theme]:i==1?(music?L"On":L"Off"):i==2?(effects?L"On":L"Off"):i==3?std::to_wstring(volume)+L"%":i==4?(full?L"On":L"Off"):i==13?(vibration?L"On":L"Off"):i==14?(idleMinutes?std::to_wstring(idleMinutes)+L" min":L"Off"):L"View";label(dc,W*65/100,y,W/48,value.c_str());}}RestoreDC(dc,saved);}else{const wchar_t* status=p==0?(history.empty()?L"No new notifications":L"Recent notifications"):p==1?L"Friends unavailable offline":p==2?L"No messages - offline":p==3?profiles[profile].c_str():p==4?L"Local trophy collection":p==8?L"Built-in games":p==9?L"Upcoming games":L"Welcome to massPS4";label(dc,W/10,H/3,W/48,status);if(p==9){int id=storeFirst()+item;label(dc,W/18,H*28/100,W/55,storeCategories[storeFilter]);if(storeInfo){label(dc,W/18,H*40/100,W/28,storeNames[id]);label(dc,W/18,H*52/100,W/48,readyGame(id)?L"Free - Ready to play":L"In development - not available to install");label(dc,W/18,H*62/100,W/65,readyGame(id)?L"Enter / A - Play   B - Back":L"Enter / B - Return to catalog");}else{int first=(item/8)*8;for(int i=first;i<storeCount()&&i<first+8;i++){int idx=storeFirst()+i,x=W/18+(i%4)*W*23/100,y=H*38/100+((i-first)/4)*H/5,s=W/5;RECT a={x,y,x+s,y+H/7};{using namespace Gdiplus;Graphics g(dc);LinearGradientBrush br(Point(x,y),Point(x+s,y+H/7),Color(255,40+idx*17%150,55+idx*29%150,110+idx*7%120),Color(255,12,22,48));g.FillRectangle(&br,x,y,s,H/7);}artwork(dc,x+s/2-H/24,y+H/100,H/12,7);if(item==i)FrameRect(dc,&a,(HBRUSH)GetStockObject(WHITE_BRUSH));label(dc,x,y+H/7,W/85,storeNames[idx]);}label(dc,W/18,H*84/100,W/65,(std::to_wstring(item+1)+L" / "+std::to_wstring(storeCount())+L"   |   Tab - Category   |   Enter - Details").c_str());}}if(p==8){int n=p==8?libraryCounts[folder]:13;label(dc,W/10,H*39/100,W/65,p==8?folders[folder]:L"Free games - Included with massPS4");int first=(item/8)*8;for(int i=first;i<n&&i<first+8;i++){int id=p==8?libraryIds[folder][i]:i;int x=W/10+(i%4)*W/5,y=H*45/100+((i-first)/4)*H/5,s=W/7;RECT a={x,y,x+s,y+H/7};HBRUSH br=CreateSolidBrush(RGB(20,65,120));FillRect(dc,&a,br);DeleteObject(br);if(item==i)FrameRect(dc,&a,(HBRUSH)GetStockObject(WHITE_BRUSH));artwork(dc,x+s/3,y+H/100,H/12,id==13?8:7);label(dc,x,y+H/7,W/75,id==13?L"Open ELF":gameNames[id]);}if(p==8)label(dc,W/10,H*90/100,W/75,L"Tab - Change folder");}if(p==0){for(int i=0;i<int(history.size())&&i<7;i++)label(dc,W/10,H*42/100+i*H/15,W/55,history[i].c_str());}if(p==4){const wchar_t* names[]={L"First Sign-In",L"Personal Style",L"Explorer"};for(int i=0;i<3;i++){artwork(dc,W/10,H*42/100+i*H/10,W/30,4);std::wstring line=std::wstring(names[i])+((trophies&(1u<<i))?L"  -  Earned":L"  -  Locked");label(dc,W/6,H*42/100+i*H/10,W/48,line.c_str());}}if(p==7){const wchar_t* changes[]={L"System update - massPS4 1.0",L"Improved profile sign-in animation",L"Redesigned Internet Browser",L"Dynamic themes and menu music",L"Quick Menu and saved preferences",L"Expanded system settings"};for(int i=0;i<6;i++)label(dc,W/10,H*42/100+i*H/15,W/55,changes[i]);}}label(dc,W/10,H-65,20,L"Esc / B   Back");}else{label(dc,W*67/100,H/18,W/70,profiles[profile].c_str());SYSTEMTIME now;GetLocalTime(&now);wchar_t clock[16];wsprintfW(clock,L"%02u:%02u",now.wHour,now.wMinute);label(dc,W-W/9,H/18,22,clock);for(int i=0;i<7;i++){int step=(W*5/6)/7,cx=W/12+i*step+step/2,sz=int(W/34.0*(1+.22*functionFocus[i]));if(sz<24)sz=24;artwork(dc,cx-sz/2,H/9-sz/2,sz,i);if(functionFocus[i]>.025){int shade=int(245*functionFocus[i]+10);SetTextColor(dc,RGB(shade,shade,shade));int fs=W/80;if(fs<12)fs=12;HFONT f=CreateFontW(-fs,0,0,0,FW_LIGHT,0,0,0,DEFAULT_CHARSET,0,0,CLEARTYPE_QUALITY,0,L"Segoe UI");auto prev=SelectObject(dc,f);SIZE ext;GetTextExtentPoint32W(dc,functions[i],lstrlenW(functions[i]),&ext);SelectObject(dc,prev);DeleteObject(f);label(dc,cx-ext.cx/2,H/9+sz/2+8,fs,functions[i]);SetTextColor(dc,RGB(245,249,255));}}if(upper){using namespace Gdiplus;Graphics g(dc);g.SetSmoothingMode(SmoothingModeAntiAlias);int step=(W*5/6)/7;float cx=W/12.f+step*(float(functionCursor)+.5f),y=H/9.f+W/68.f*1.22f+W/80.f+19;Pen underline(Color(245,255,255,255),2.5f);underline.SetStartCap(LineCapRound);underline.SetEndCap(LineCapRound);g.DrawLine(&underline,cx-step*.375f,y,cx+step*.375f,y);}for(int i=0;i<6;i++){int base=W*10/100;int grow=int(base*.62*tileFocus[i]);int size=base+grow,x=W/18+i*(base+6),y=H*23/100;for(int j=0;j<i;j++)x+=int(base*.62*tileFocus[j]);RECT a={x,y,x+size,y+size};{using namespace Gdiplus;Graphics g(dc);Color top=i==0?Color(255,30,115,205):i==1?Color(255,27,54,105):i==2?Color(255,20,100,180):Color(255,25,47,83);LinearGradientBrush tile(Point(x,y),Point(x,y+size),top,Color(255,5,20,45));g.FillRectangle(&tile,x,y,size,size);}if(!upper&&i==selected){FrameRect(dc,&a,(HBRUSH)GetStockObject(WHITE_BRUSH));InflateRect(&a,-3,-3);FrameRect(dc,&a,(HBRUSH)GetStockObject(WHITE_BRUSH));}artwork(dc,x+size/4,y+size/5,size/2,i==0?7:i==1?8:i==2?9:i==3?5:i==4?6:8);if(!upper&&i==selected){label(dc,x,y+size+12,W/34,tiles[i]);label(dc,x,y+size+W/20,W/65,i==0?L"Recent activity":i==1?L"Games and applications":i==2?L"Browse the Internet":i==3?L"System settings":i==4?L"Power options":L"Free built-in games");}}if(!upper&&selected==0){label(dc,W/18,H*70/100,W/50,L"Recent activity");label(dc,W/18,H*76/100,W/65,L"Welcome to massPS4");label(dc,W/18,H*81/100,W/70,L"Local profile - Offline mode");}label(dc,W/12,H-65,20,L"Enter / A   Select     Esc / B   Back     F11   Fullscreen     F2 / Start   Quick Menu");}SetViewportOrgEx(dc,0,0,nullptr);
 if(quick&&!login){using namespace Gdiplus;Graphics g(dc);SolidBrush shade(Color(155,0,0,0));g.FillRectangle(&shade,0,0,W,H);SolidBrush panel(Color(248,8,28,55));g.FillRectangle(&panel,0,0,W*42/100,H);label(dc,W/25,H/12,W/30,L"Quick Menu");const wchar_t* q[]={L"System Music",L"Key Tone",L"Fullscreen",L"Log Out",L"Exit massPS4"};for(int i=0;i<5;i++){int y=H/4+i*H/10;RECT a={W/40,y-6,W*40/100,y+H/12};if(i==quickItem)FrameRect(dc,&a,(HBRUSH)GetStockObject(WHITE_BRUSH));label(dc,W/20,y,W/48,q[i]);if(i<3)label(dc,W*32/100,y,W/55,(i==0?music:i==1?effects:full)?L"On":L"Off");}}
 if(signInStart){double t=double(GetTickCount64()-signInStart)/1250.0;if(t>.35){using namespace Gdiplus;Graphics g(dc);int a=int(255*(t-.35)/.65);if(a>255)a=255;SolidBrush veil(Color(a,0,0,0));g.FillRectangle(&veil,0,0,W,H);}}
 else if(!login&&transitionStart&&GetTickCount64()-transitionStart<320){using namespace Gdiplus;Graphics g(dc);int a=int(255*(1-double(GetTickCount64()-transitionStart)/320));SolidBrush veil(Color(a,0,0,0));g.FillRectangle(&veil,0,0,W,H);}
 if(!notice.empty()){using namespace Gdiplus;{Graphics g(dc);SolidBrush shade(Color(185,0,0,0));g.FillRectangle(&shade,0,0,W,H);SolidBrush panel(Color(255,13,40,76));g.FillRectangle(&panel,W/8,H/5,W*3/4,H*3/5);}label(dc,W/6,H/4,W/34,notice.c_str());std::wstring lines[4];if(notice==L"System Information"){lines[0]=L"Console model: PlayStation 4 Slim (simulated)";lines[1]=L"System software: massPS4 1.0";lines[2]=L"User: massPS4";lines[3]=L"Platform: Windows / Offline shell";}else if(notice==L"System Software Update"){lines[0]=L"Installed system software: massPS4 1.0";lines[1]=L"Updates are distributed through GitHub.";}else if(notice==L"Date and Time"){SYSTEMTIME st;GetLocalTime(&st);wchar_t v[80];wsprintfW(v,L"%02u/%02u/%04u  %02u:%02u",st.wDay,st.wMonth,st.wYear,st.wHour,st.wMinute);lines[0]=v;lines[1]=L"Uses Windows system clock.";}else if(notice==L"Devices"){XINPUT_STATE st={};lines[0]=XInputGetState(0,&st)==ERROR_SUCCESS?L"Wireless controller connected":L"No XInput controller connected";lines[1]=L"Keyboard supported";}else if(notice==L"Storage"){ULARGE_INTEGER freeBytes,totalBytes;if(GetDiskFreeSpaceExW(nullptr,&freeBytes,&totalBytes,nullptr))lines[0]=L"Host disk free: "+std::to_wstring(freeBytes.QuadPart/1073741824)+L" GB";}else if(notice==L"Network"){lines[0]=L"Internet Browser uses host network.";lines[1]=L"PlayStation Network unavailable.";}else if(notice==L"Language"){lines[0]=L"System language: English";}else if(notice==L"Power Save Settings"){lines[0]=L"Power management is controlled by Windows.";}else lines[0]=notice;for(int i=0;i<4;i++)label(dc,W/6,H*35/100+i*H/15,W/53,lines[i].c_str());RECT ok={W*42/100,H*68/100,W*58/100,H*76/100};FrameRect(dc,&ok,(HBRUSH)GetStockObject(WHITE_BRUSH));centered(dc,W,H*69/100,W/48,L"OK");}
 if(!login&&!locked&&!toast.empty()&&GetTickCount64()-toastStart<3600){double t=double(GetTickCount64()-toastStart);double a=t<300?t/300:t>3200?(3600-t)/400:1;int x=int(-W*.37*(1-a));{using namespace Gdiplus;Graphics g(dc);SolidBrush b(Color(240,13,38,72));g.FillRectangle(&b,x,H/30,W*36/100,H/10);}label(dc,x+W/50,H/20,W/55,toast.c_str());}
 if(game){using namespace Gdiplus;int cell=(W/24<H/20?W/24:H/20);int x=(W-cell*20)/2,y=(H-cell*15)/2;{Graphics g(dc);SolidBrush bg(Color(255,5,20,42)),board(Color(255,12,38,65)),green(Color(255,95,230,160)),white(Color(255,245,250,255)),red(Color(255,250,100,100));g.SetSmoothingMode(SmoothingModeAntiAlias);LinearGradientBrush backdrop(Point(0,0),Point(W,H),Color(255,7,25,53),Color(255,2,8,22));g.FillRectangle(&backdrop,0,0,W,H);g.FillRectangle(&board,x,y,cell*20,cell*15);Pen grid(Color(25,120,180,240),1.f);for(int i=0;i<=20;i++)g.DrawLine(&grid,x+i*cell,y,x+i*cell,y+15*cell);for(int i=0;i<=15;i++)g.DrawLine(&grid,x,y+i*cell,x+20*cell,y+i*cell);Pen edge(Color(150,110,180,255),2.f);g.DrawRectangle(&edge,x,y,20*cell,15*cell);if(game==1){double a=(GetTickCount64()-gameTick)/140.0;if(a>1||gameOver)a=1;for(size_t i=0;i<snake.size();i++){auto p=snake[i],q=i<previousSnake.size()?previousSnake[i]:p;g.FillRectangle(&green,float(x+(q.x+(p.x-q.x)*a)*cell+1),float(y+(q.y+(p.y-q.y)*a)*cell+1),float(cell-2),float(cell-2));}g.FillEllipse(&red,x+fx*cell,y+fy*cell,cell,cell);}else if(game<=3){if(game==2)g.FillRectangle(&white,float(x),float(y+(px-2)*cell),float(cell/3),float(cell*5));else{g.FillRectangle(&white,float(x+(px-2)*cell),float(y+14*cell),float(cell*5),float(cell/3));for(int j=0;j<40;j++)if(bricks[j])g.FillRectangle(&green,x+j%10*2*cell+1,y+(j/10+1)*cell+1,2*cell-2,cell-2);}g.FillEllipse(&white,float(x+bx*cell),float(y+by*cell),float(cell),float(cell));}else if(game==9||game==10||game==11){int side=game==10?3:4;for(int i=0;i<side*side;i++){int xx=x+cell*(4+i%side*3),yy=y+cell*(1+i/side*3);g.FillRectangle(i==cursor?&green:&white,xx,yy,cell*3-3,cell*3-3);if(game==9&&i==target&&fmod(elapsed,2.0)<1)g.FillEllipse(&red,xx+cell/2,yy+cell/2,cell,cell);if(game==10&&gridGame[i]){Pen pen(Color(255,12,38,65),4);if(gridGame[i]==1){g.DrawLine(&pen,xx+5,yy+5,xx+cell*2,yy+cell*2);g.DrawLine(&pen,xx+cell*2,yy+5,xx+5,yy+cell*2);}else g.DrawEllipse(&pen,xx+5,yy+5,cell*2,cell*2);}}}else if(game==13){g.FillEllipse(elapsed>2?&green:&red,x+cell*8,y+cell*5,cell*4,cell*4);}else{g.FillRectangle(&green,float(x+ax*cell),float(y+ay*cell),float(cell),float(cell));if(game==12){g.FillRectangle(&white,x+cell*10,y,cell,cell*11);g.FillEllipse(&red,x+cell*18,y,cell,cell);}else g.FillEllipse(&red,float(x+bx*cell),float(y+by*cell),float(cell),float(cell));}}if(game==11){SetTextColor(dc,RGB(12,38,65));for(int i=0;i<16;i++)if(gridGame[i])label(dc,x+cell*(4+i%4*3)+5,y+cell*(1+i/4*3)+5,cell,std::to_wstring(gridGame[i]).c_str());SetTextColor(dc,RGB(245,249,255));}std::wstring title=std::wstring(gameNames[game-1])+L"   Score: "+std::to_wstring(score);centered(dc,W,H/25,W/30,title.c_str());label(dc,W/25,H/12,W/60,(L"BEST  "+std::to_wstring(records[game-1])).c_str());if(gamePaused||gameOver){{Graphics g(dc);SolidBrush shade(Color(205,3,12,30));g.FillRectangle(&shade,W/4,H/3,W/2,H/3);}centered(dc,W,H*40/100,W/23,gamePaused?L"PAUSED":L"ROUND OVER");centered(dc,W,H*53/100,W/55,gamePaused?L"P / Start to resume":L"Enter / A to retry");}centered(dc,W,H*92/100,W/55,gameOver?L"Game over - Enter / A to retry, Esc / B to exit":L"Arrows / D-pad   Move     P / Start   Pause     Esc / B   Exit");}if(newGame>=0){using namespace Gdiplus;int cols=newGame==17?7:5,rows=newGame==17?6:5,s=H/10;if(s>W/10)s=W/10;int x=(W-cols*s)/2,y=H/4;{Graphics g(dc);g.SetSmoothingMode(SmoothingModeAntiAlias);LinearGradientBrush bg(Point(0,0),Point(W,H),Color(255,12,20,48),Color(255,35,65,100));g.FillRectangle(&bg,0,0,W,H);SolidBrush board(Color(255,25,65,120));g.FillRectangle(&board,x-8,y-8,cols*s+16,rows*s+16);for(int j=0;j<rows;j++)for(int i=0;i<cols;i++){int q=j*cols+i,v=newGame==17?connectBoard[q]:int((lights>>q)&1u);SolidBrush cell(v==0?Color(255,12,28,55):v==2?Color(255,255,198,65):newGame==17?Color(255,245,75,95):Color(255,85,235,190));if(newGame==17)g.FillEllipse(&cell,x+i*s+5,y+j*s+5,s-10,s-10);else g.FillRectangle(&cell,x+i*s+5,y+j*s+5,s-10,s-10);if((newGame==17&&i==newCursor)||(newGame==18&&q==newCursor)){Pen pen(Color(255,255,255,255),2.f);g.DrawRectangle(&pen,x+i*s+2,y+j*s+2,s-4,s-4);}}}centered(dc,W,H/18,W/30,storeNames[newGame]);std::wstring status=newPaused?L"PAUSED":newWinner?(newGame==18?L"Puzzle solved! Enter to restart":newWinner==3?L"Draw! Enter to restart":newWinner==1?L"Red wins! Enter to restart":L"Gold wins! Enter to restart"):newGame==17?(newMoves%2?L"Gold player - choose a column":L"Red player - choose a column"):(L"Turn all lights off   Moves: "+std::to_wstring(newMoves));centered(dc,W,H/7,W/55,status.c_str());centered(dc,W,H*91/100,W/65,L"Arrows - Select   Enter / A - Play   P - Pause   Esc / B - Exit");}if(sonicActive){using namespace Gdiplus;float scale=float(W)/24.f,cam=float(sonic.x>8?sonic.x-8:0),ground=H*.78f;{Graphics g(dc);g.SetSmoothingMode(SmoothingModeAntiAlias);LinearGradientBrush sky(Point(0,0),Point(0,H),Color(255,30,125,220),Color(255,150,220,255));g.FillRectangle(&sky,0,0,W,H);SolidBrush grass(Color(255,65,180,65)),soil(Color(255,130,80,40)),blue(Color(255,25,75,220));g.FillRectangle(&soil,0.f,ground,float(W),float(H)-ground);g.FillRectangle(&grass,0.f,ground,float(W),scale*.3f);Pen ring(Color(255,255,215,30),scale*.09f);for(int i=0;i<12;i++)if(!sonic.collected[i])g.DrawEllipse(&ring,(5+i*4-cam)*scale,ground-float(i%3==0?2.0:.6)*scale,scale*.5f,scale*.5f);g.FillEllipse(&blue,float(sonic.x-cam)*scale,ground-float(sonic.y+1)*scale,scale,scale);}label(dc,W/20,H/20,W/30,(L"massSonic   Rings: "+std::to_wstring(sonic.rings)).c_str());centered(dc,W,H*92/100,W/55,sonic.finished?L"FINISH! Enter to restart":L"Left / Right - Run   Space / A - Jump   Esc / B - Exit");}if(locked){using namespace Gdiplus;{Graphics g(dc);SolidBrush b(Color(235,2,12,32));g.FillRectangle(&b,0,0,W,H);}SYSTEMTIME st;GetLocalTime(&st);wchar_t time[16];wsprintfW(time,L"%02u:%02u",st.wHour,st.wMinute);centered(dc,W,H/3,W/12,time);centered(dc,W,H*65/100,W/48,L"Press any key to return");}
 BitBlt(out,0,0,W,H,dc,0,0,SRCCOPY);SelectObject(dc,old);DeleteObject(bmp);DeleteDC(dc);EndPaint(h,&ps);return 0;}
 case WM_DESTROY:saveSettings();stopMusic();
#ifndef MASSPS4_LEGACY
if(controller)controller->Close();web.Reset();controller.Reset();
#endif
PostQuitMessage(0);return 0;
 }return DefWindowProcW(h,m,w,l);
}
int WINAPI wWinMain(HINSTANCE instance,HINSTANCE,PWSTR,int show){CoInitializeEx(nullptr,COINIT_APARTMENTTHREADED);Gdiplus::GdiplusStartupInput gdInput; ULONG_PTR gdToken=0; if(Gdiplus::GdiplusStartup(&gdToken,&gdInput,nullptr)!=Gdiplus::Ok)return 1; WNDCLASSW c={};c.hInstance=instance;c.lpfnWndProc=proc;c.lpszClassName=L"massPS4Host";c.hCursor=LoadCursor(nullptr,IDC_ARROW);c.hIcon=LoadIconW(instance,MAKEINTRESOURCEW(101));RegisterClassW(&c);window=CreateWindowW(c.lpszClassName,L"massPS4",WS_OVERLAPPEDWINDOW|WS_CLIPCHILDREN,CW_USEDEFAULT,CW_USEDEFAULT,1280,720,nullptr,nullptr,instance,nullptr);if(!window)return 1;ShowWindow(window,show);MSG msg;while(GetMessageW(&msg,nullptr,0,0)>0){TranslateMessage(&msg);DispatchMessageW(&msg);}Gdiplus::GdiplusShutdown(gdToken);CoUninitialize();return 0;}
