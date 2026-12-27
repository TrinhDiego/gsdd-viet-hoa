// ---------- khai báo GDI+ (flat API) và bảng màu ----------
#pragma once
typedef struct { UINT32 v; void *cb; BOOL a,b; } gpin;
#define GPF __declspec(dllimport) int WINAPI
GPF GdiplusStartup(ULONG_PTR*,const gpin*,void*); __declspec(dllimport) void WINAPI GdiplusShutdown(ULONG_PTR);
GPF GdipCreateFromHDC(HDC,void**); GPF GdipDeleteGraphics(void*); GPF GdipSetSmoothingMode(void*,int);
GPF GdipCreateSolidFill(DWORD,void**); GPF GdipDeleteBrush(void*); GPF GdipCreatePath(int,void**); GPF GdipDeletePath(void*);
GPF GdipAddPathArc(void*,float,float,float,float,float,float); GPF GdipClosePathFigure(void*); GPF GdipFillPath(void*,void*,void*);
GPF GdipFillEllipse(void*,void*,float,float,float,float); GPF GdipCreatePen1(DWORD,float,int,void**); GPF GdipDeletePen(void*); GPF GdipDrawPath(void*,void*,void*);

#define C_BG   0x15172A
#define C_CARD 0x20233D
#define C_HOV  0x292D4C
#define C_LINE 0x353A5E
#define C_TXT  0xF6F3EA
#define C_MUT  0xB3B5CC
#define C_GOLD 0xF6BE4B
#define C_OFF  0x565B80
#define RGBOF(c) RGB((c)>>16&255,(c)>>8&255,(c)&255)
