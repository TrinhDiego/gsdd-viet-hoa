// Dòng báo "Đang bật N cheat" lúc vào game.
#pragma once
#include "draw.h"
static wchar_t toast_s[64];
static LRESULT CALLBACK toastproc(HWND h,UINT m,WPARAM w,LPARAM l){
    if(m==WM_PAINT){ PAINTSTRUCT ps; HDC d=BeginPaint(h,&ps); RECT r; GetClientRect(h,&r); HBRUSH b=CreateSolidBrush(RGBOF(C_BG)); FillRect(d,&r,b); DeleteObject(b); SetBkMode(d,TRANSPARENT);
        HFONT f=CreateFontW(-16,0,0,0,600,0,0,0,DEFAULT_CHARSET,0,0,CLEARTYPE_QUALITY,0,L"Segoe UI"); HGDIOBJ o=SelectObject(d,f); SetTextColor(d,RGBOF(C_GOLD)); DrawTextW(d,toast_s,-1,&r,DT_CENTER|DT_VCENTER|DT_SINGLELINE); SelectObject(d,o); DeleteObject(f); EndPaint(h,&ps); return 0; }
    return DefWindowProcW(h,m,w,l);
}
static HWND toast(int n){
    _snwprintf(toast_s,63,L"Đang bật %d cheat",n); toast_s[63]=0; HINSTANCE in=GetModuleHandleW(NULL); WNDCLASSW wc={0}; wc.lpfnWndProc=toastproc; wc.hInstance=in; wc.lpszClassName=L"gsddtoast"; RegisterClassW(&wc);
    HWND h=CreateWindowExW(WS_EX_TOPMOST|WS_EX_NOACTIVATE|WS_EX_TOOLWINDOW|WS_EX_TRANSPARENT|WS_EX_LAYERED,L"gsddtoast",L"",WS_POPUP,(GetSystemMetrics(0)-230)/2,24,230,44,NULL,NULL,in,NULL);
    SetLayeredWindowAttributes(h,0,235,LWA_ALPHA); SetWindowRgn(h,CreateRoundRectRgn(0,0,231,45,22,22),FALSE); return h;
}
