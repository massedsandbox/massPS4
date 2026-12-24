#define UNICODE
#define _UNICODE
#include <windows.h>
#include <xinput.h>
#include <string>
#include <cmath>
#pragma comment(lib,"xinput.lib")
static HWND window;
static bool full=false, login=true, upper=false, detail=false;
static int selected=0, functionIndex=0;
static WINDOWPLACEMENT placement={sizeof(WINDOWPLACEMENT)};
static const wchar_t* tiles[]={L"What's New",L"Library",L"Settings",L"Power"};
static const wchar_t* functions[]={L"Notifications",L"Friends",L"Messages",L"Profile",L"Trophies",L"Settings",L"Power"};
void toggle(){
 if(!full){GetWindowPlacement(window,&placement); MONITORINFO m={sizeof(m)};GetMonitorInfo(MonitorFromWindow(window,MONITOR_DEFAULTTONEAREST),&m);SetWindowLongPtr(window,GWL_STYLE,WS_POPUP|WS_VISIBLE);SetWindowPos(window,HWND_TOP,m.rcMonitor.left,m.rcMonitor.top,m.rcMonitor.right-m.rcMonitor.left,m.rcMonitor.bottom-m.rcMonitor.top,SWP_FRAMECHANGED);}
 else{SetWindowLongPtr(window,GWL_STYLE,WS_OVERLAPPEDWINDOW|WS_VISIBLE);SetWindowPlacement(window,&placement);SetWindowPos(window,nullptr,0,0,0,0,SWP_NOMOVE|SWP_NOSIZE|SWP_NOZORDER|SWP_FRAMECHANGED);}full=!full;
}
void key(WPARAM k){
 if(k==VK_F11){toggle();return;}
 if(login){if(k==VK_RETURN)login=false;return;}
 if(k==VK_ESCAPE){if(detail)detail=false;else login=true;return;}
 if(detail)return;
 if(k==VK_UP)upper=true;
 if(k==VK_DOWN)upper=false;
 if(k==VK_LEFT){if(upper)functionIndex=(functionIndex+6)%7;else selected=(selected+3)%4;}
 if(k==VK_RIGHT){if(upper)functionIndex=(functionIndex+1)%7;else selected=(selected+1)%4;}
 if(k==VK_RETURN)detail=true;
}
void label(HDC dc,int x,int y,int size,const wchar_t* s){HFONT f=CreateFontW(-size,0,0,0,FW_LIGHT,0,0,0,DEFAULT_CHARSET,0,0,CLEARTYPE_QUALITY,0,L"Segoe UI");auto old=SelectObject(dc,f);TextOutW(dc,x,y,s,lstrlenW(s));SelectObject(dc,old);DeleteObject(f);}
void artwork(HDC dc,int x,int y,int s,int kind){int saved=SaveDC(dc);SetViewportOrgEx(dc,x,y,nullptr);SetMapMode(dc,MM_ANISOTROPIC);SetWindowExtEx(dc,100,100,nullptr);SetViewportExtEx(dc,s,s,nullptr);HPEN p=CreatePen(PS_SOLID,3,RGB(245,250,255));SelectObject(dc,p);SelectObject(dc,GetStockObject(NULL_BRUSH));auto line=[&](int a,int b,int c,int d){MoveToEx(dc,a,b,nullptr);LineTo(dc,c,d);};switch(kind){case 0:Ellipse(dc,15,15,85,85);line(50,43,50,72);Ellipse(dc,47,29,53,35);break;case 1:Ellipse(dc,12,12,46,46);Ellipse(dc,54,12,88,46);Arc(dc,4,45,54,96,54,70,4,70);Arc(dc,46,45,96,96,96,70,46,70);break;case 2:Rectangle(dc,8,22,92,78);line(8,22,50,55);line(50,55,92,22);break;case 3:Ellipse(dc,33,9,67,43);RoundRect(dc,17,49,83,90,25,25);break;case 4:RoundRect(dc,29,10,71,60,15,15);Arc(dc,9,15,40,53,9,15,40,53);Arc(dc,60,15,91,53,60,53,91,15);line(50,60,50,83);line(28,84,72,84);break;case 5:RoundRect(dc,9,30,91,83,8,8);Rectangle(dc,34,15,66,30);line(9,48,91,48);Rectangle(dc,44,44,56,56);break;case 6:Arc(dc,13,13,87,87,66,13,34,13);line(50,5,50,49);break;case 7:for(int i=0;i<4;i++)Rectangle(dc,12+(i%2)*40,12+(i/2)*40,47+(i%2)*40,47+(i/2)*40);break;case 8:for(int i=0;i<3;i++)Rectangle(dc,12+i*26,13,30+i*26,87);break;}RestoreDC(dc,saved);DeleteObject(p);}
LRESULT CALLBACK proc(HWND h,UINT m,WPARAM w,LPARAM l){
 switch(m){
 case WM_CREATE:SetTimer(h,1,33,nullptr);return 0;
 case WM_KEYDOWN:key(w);InvalidateRect(h,nullptr,FALSE);return 0;
 case WM_TIMER:{static WORD last=0;XINPUT_STATE s={};WORD b=XInputGetState(0,&s)==ERROR_SUCCESS?s.Gamepad.wButtons:0;WORD p=b&~last;last=b;const WORD masks[]={XINPUT_GAMEPAD_DPAD_LEFT,XINPUT_GAMEPAD_DPAD_RIGHT,XINPUT_GAMEPAD_DPAD_UP,XINPUT_GAMEPAD_DPAD_DOWN,XINPUT_GAMEPAD_A,XINPUT_GAMEPAD_B};const WPARAM keys[]={VK_LEFT,VK_RIGHT,VK_UP,VK_DOWN,VK_RETURN,VK_ESCAPE};for(int i=0;i<6;i++)if(p&masks[i])key(keys[i]);InvalidateRect(h,nullptr,FALSE);return 0;}
 case WM_ERASEBKGND:return 1;
 case WM_PAINT:{PAINTSTRUCT ps;HDC out=BeginPaint(h,&ps);RECT r;GetClientRect(h,&r);int W=r.right,H=r.bottom;if(W<1||H<1){EndPaint(h,&ps);return 0;}HDC dc=CreateCompatibleDC(out);HBITMAP bmp=CreateCompatibleBitmap(out,W,H);auto old=SelectObject(dc,bmp);for(int y=0;y<H;y+=4){HBRUSH br=CreateSolidBrush(RGB(4,35+65*y/H,100+70*y/H));RECT a={0,y,W,y+4};FillRect(dc,&a,br);DeleteObject(br);}for(int j=0;j<16;j++){HPEN wave=CreatePen(PS_SOLID,1,RGB(35+j*3,105+j*4,170+j*3));auto prev=SelectObject(dc,wave);for(int x=0;x<W;x+=5){int y=int(H*(.62+j*.006)+H*.13*sin(x*5.0/W+GetTickCount64()*.00045+j*.08));if(x==0)MoveToEx(dc,x,y,nullptr);else LineTo(dc,x,y);}SelectObject(dc,prev);DeleteObject(wave);}SetBkMode(dc,TRANSPARENT);SetTextColor(dc,RGB(245,249,255));if(login){label(dc,W/10,H/6,36,L"Welcome back. Select a user.");artwork(dc,W/2-65,H/3,130,3);label(dc,W/2-65,H/3+145,32,L"massPS4");label(dc,W/10,H-65,20,L"Enter / A   Select");}else if(detail){label(dc,W/10,H/6,40,upper?functions[functionIndex]:tiles[selected]);label(dc,W/10,H/3,24,L"No content available");label(dc,W/10,H-65,20,L"Esc / B   Back");}else{label(dc,W/12,H/12,24,L"massPS4");for(int i=0;i<7;i++){int x=W/12+i*(W*5/6)/7;artwork(dc,x+12,H/5-55,48,i);label(dc,x,H/5,16,functions[i]);if(upper&&i==functionIndex){RECT a={x,H/5+25,x+90,H/5+28};FillRect(dc,&a,(HBRUSH)GetStockObject(WHITE_BRUSH));}}for(int i=0;i<4;i++){int size=W/7,x=W/12+i*(size+15),y=H/3;RECT a={x,y,x+size,y+size};HBRUSH br=CreateSolidBrush(RGB(25,95,170));FillRect(dc,&a,br);DeleteObject(br);if(!upper&&i==selected)FrameRect(dc,&a,(HBRUSH)GetStockObject(WHITE_BRUSH));artwork(dc,x+size/4,y+size/5,size/2,i==0?7:i==1?8:i==2?5:6);label(dc,x+8,y+size-35,20,tiles[i]);}label(dc,W/12,H-65,20,L"Enter / A   Select     Esc / B   Back     F11   Fullscreen");}BitBlt(out,0,0,W,H,dc,0,0,SRCCOPY);SelectObject(dc,old);DeleteObject(bmp);DeleteDC(dc);EndPaint(h,&ps);return 0;}
 case WM_DESTROY:PostQuitMessage(0);return 0;
 }return DefWindowProcW(h,m,w,l);
}
int WINAPI wWinMain(HINSTANCE instance,HINSTANCE,PWSTR,int show){WNDCLASSW c={};c.hInstance=instance;c.lpfnWndProc=proc;c.lpszClassName=L"massPS4Host";c.hCursor=LoadCursor(nullptr,IDC_ARROW);RegisterClassW(&c);window=CreateWindowW(c.lpszClassName,L"massPS4",WS_OVERLAPPEDWINDOW,CW_USEDEFAULT,CW_USEDEFAULT,1280,720,nullptr,nullptr,instance,nullptr);if(!window)return 1;ShowWindow(window,show);MSG msg;while(GetMessageW(&msg,nullptr,0,0)>0){TranslateMessage(&msg);DispatchMessageW(&msg);}return 0;}
