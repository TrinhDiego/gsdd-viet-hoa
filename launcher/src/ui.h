// Giao diện launcher: Win32 + GDI+, tự vẽ.
#pragma once
#include <math.h>
#include <commdlg.h>
#include "draw.h"
GPF GdipCreateBitmapFromStream(void*,void**); GPF GdipDrawImageRectI(void*,void*,int,int,int,int); GPF GdipDisposeImage(void*); GPF GdipSetInterpolationMode(void*,int);
enum { P_HOME, P_CHEAT, P_KEYS, P_SAVE };
enum { I_PLAY=1, I_VERT, I_HORZ, I_CHEAT, I_KEYS, I_SAVE, I_BACK, I_DONE, I_ALLOFF, I_FOLDER, I_CH0=20, I_RES0=40, I_YES=90, I_NO };
#define MAXB 256
typedef struct { wchar_t file[MAX_PATH], when[40]; int off; const wchar_t *tag; } bk; // off: chỗ bắt đầu ngày giờ trong tên file
typedef struct { RECT r; int id; } item;
static void build(void);
static struct {
    HWND h; float s; int w,ht,page,hover,focus,scroll,nb,ni,layout,busy,ret,other; BOOL keys,wide_tab,on[NCH],had,ready,haspatch,hasrom; float an[NCH];
    HFONT f11b,f13,f14b,f15,f16b,f22b,f38b,f18b; HBITMAP bg,fg; BOOL anim; DWORD t0,pend,pcost; bk b[MAXB]; item it[64]; wchar_t rom[MAXP],ver[48],note[128];
    void *logo; int modal,mres,mfl; wchar_t mt[2048]; RECT mc;
} U;
static int S(float v){ return (int)(v*U.s+.5f); }
static RECT R(float x,float y,float w,float h){ RECT r={S(x),S(y),S(x+w),S(y+h)}; return r; }
static void rra(void *g, RECT r, float rad, DWORD fill, DWORD line){
    void *p,*b; float x=r.left,y=r.top,w=r.right-r.left,h=r.bottom-r.top,d=rad*2*U.s; if(d>h) d=h; if(line){ x+=.5f; y+=.5f; w-=1; h-=1; }
    GdipCreatePath(0,&p); GdipAddPathArc(p,x,y,d,d,180,90); GdipAddPathArc(p,x+w-d,y,d,d,270,90); GdipAddPathArc(p,x+w-d,y+h-d,d,d,0,90); GdipAddPathArc(p,x,y+h-d,d,d,90,90); GdipClosePathFigure(p);
    if(fill){ GdipCreateSolidFill(fill,&b); GdipFillPath(g,b,p); GdipDeleteBrush(b); }
    if(line){ GdipCreatePen1(line,U.s>1.4f?2.0f:1.0f,2,&b); GdipDrawPath(g,b,p); GdipDeletePen(b); }
    GdipDeletePath(p);
}
#define A(c) (0xFF000000u|(c))
static void tx(HDC d, HFONT f, DWORD c, RECT r, UINT fl, const wchar_t *t){ SelectObject(d,f); SetTextColor(d,RGBOF(c)); DrawTextW(d,t,-1,&r,fl|DT_VCENTER|DT_SINGLELINE|DT_NOPREFIX); }
static int tw(HDC d, HFONT f, const wchar_t *t){ SIZE z; SelectObject(d,f); GetTextExtentPoint32W(d,t,(int)wcslen(t),&z); return z.cx; }
static DWORD mix(DWORD a, DWORD b, float t){ DWORD o=0; for(int i=0;i<24;i+=8){ int x=a>>i&255,y=b>>i&255; o|=(DWORD)(x+(y-x)*t+.5f)<<i; } return o; }

// ---------- dữ liệu ----------
// Đường dẫn file game sẽ được mở (có thể chưa tồn tại nếu chưa Việt hoá)
static void ui_scan(void){
    ULONGLONG t=0; int s=0; wchar_t pf[MAXP]=L"",st[MAXP]; U.rom[0]=0; U.ver[0]=0; U.haspatch=pick_patch(pf);
    if(U.haspatch){ stem_of(pf,st); ascii_name(st); join(U.rom,root,st); wcscat(U.rom,L".nds"); wchar_t *v=wcsstr(st,L"_v"); if(v){ wcsncpy(U.ver,v+1,47); U.ver[47]=0; } }
    else newest(root,L"*.nds",TRUE,U.rom,&t,&s);
    U.ready=U.rom[0]&&isfile(U.rom); U.hasrom=has(L"*.nds")||has(L"*.zip");
}
static void *ctx(INT_PTR v){ void *(WINAPI *f)(void*)=(void*)GetProcAddress(GetModuleHandleW(L"user32.dll"),"SetThreadDpiAwarenessContext"); return f?f((void*)v):NULL; }
static char *toml_get(DWORD *cap){ wchar_t p[MAXP]; join(p,root,L"melonDS\\portable\\melonDS.toml"); DWORD n=0; BYTE *f=readall(p,256*1024,&n); if(!f) return NULL; *cap=n+1024; char *t=calloc(1,*cap); if(t) memcpy(t,f,n); free(f); return t; }
static void toml_put(const char *t){ wchar_t p[MAXP]; join(p,root,L"melonDS\\portable\\melonDS.toml"); write_atomic(p,t,(DWORD)strlen(t),TRUE); }
static int layout_get(void){ DWORD c; char *t=toml_get(&c),*h=t?strstr(t,"[Instance0.Window0]"):NULL,*k=h?strstr(h,"\nScreenLayout = "):NULL; int r=k?atoi(k+16):1; free(t); return r; }
static void layout_set(int k){
    DWORD cap; char *t=toml_get(&cap),*h=t?strstr(t,"[Instance0.Window0]"):NULL; if(!h){ free(t); return; }
    size_t left=cap-(h-t); setline(h,left,"ScreenLayout",k==2?"2":"1"); setline(h,left,"ScreenGap",k==2?"0":"90"); setline(h,left,"ScreenSizing","0"); setline(h,left,"ScreenRotation","0");
    char g[160]; g[0]='"'; void *o=ctx(-1); geometry(g+1,k==2); if(o) ctx((INT_PTR)o); strcat(g,"\""); setline(h,left,"Geometry",g); toml_put(t); free(t);
}
static void cheats_load(void){ wchar_t p[MAXP+8]; char *r=NULL; memset(U.on,0,sizeof U.on); U.other=0; if(U.rom[0]){ mch_path(U.rom,p); U.other=mch_read(p,&r,U.on); } free(r); if(!toml_cheats_on()) memset(U.on,0,sizeof U.on); U.had=FALSE; for(int i=0;i<NCH;i++){ U.an[i]=U.on[i]; U.had|=U.on[i]; } }
static int cheats_n(void){ int n=0; for(int i=0;i<NCH;i++) n+=U.on[i]; return n; }
static void cheats_save(void){
    if(!U.rom[0]) return;
    wchar_t p[MAXP+8]; char *rest; BOOL old[NCH]; mch_path(U.rom,p); BOOL any=cheats_n()>0;
    if(mch_read(p,&rest,old)<0){ free(rest); msg(MB_ICONWARNING,L"Không đọc được danh sách cheat đang có nên chưa lưu thay đổi.\n\nHãy thử lại sau."); cheats_load(); return; }
    if(any&&!U.had&&!backup_before(L"truoc-cheat_",U.rom)){ // giữ riêng save trước khi bật cheat; không giữ được thì không bật
        free(rest); msg(MB_ICONWARNING,L"Không sao lưu được save nên chưa bật cheat.\n\nHãy kiểm tra ổ đĩa còn chỗ trống rồi thử lại."); cheats_load(); return;
    }
    if((any||isfile(p))&&!mch_write(p,rest,U.on)) msg(MB_ICONWARNING,L"Không ghi được danh sách cheat.");
    if(any) toml_cheats(TRUE); else if(U.had&&!U.other) toml_cheats(FALSE);
    U.had=any; free(rest);
}
static int bkcmp(const void *a, const void *b){ const bk *x=a,*y=b; return wcscmp(y->file+y->off,x->file+x->off); }
static void backups_load(void){
    static const struct { const wchar_t *pre,*tag; } T[]={{L"truoc-cheat_",L"Trước khi bật cheat"},{L"truoc-khoi-phuc_",L"Trước khi khôi phục"},{L"lech-gio_",L"Đồng hồ máy sai"}};
    wchar_t q[MAXP]; join(q,root,L"Save\\Sao luu\\*.sav"); WIN32_FIND_DATAW fd; U.nb=0; HANDLE h=FindFirstFileW(q,&fd); if(h==INVALID_HANDLE_VALUE) return;
    do{
        int off=0; const wchar_t *tag=NULL; for(int i=0;i<3;i++) if(!wcsncmp(fd.cFileName,T[i].pre,wcslen(T[i].pre))){ off=(int)wcslen(T[i].pre); tag=T[i].tag; }
        int y,mo,d,hh,mm,ss; if(swscanf(fd.cFileName+off,L"%4d%2d%2d-%2d%2d%2d_",&y,&mo,&d,&hh,&mm,&ss)!=6) continue;
        bk k; memset(&k,0,sizeof k); wcscpy(k.file,fd.cFileName); k.off=off; k.tag=tag; _snwprintf(k.when,39,L"%02d/%02d/%04d   %02d:%02d",d,mo,y,hh,mm);
        if(U.nb<MAXB) U.b[U.nb++]=k; else { int o=0; for(int i=1;i<MAXB;i++) if(bkcmp(&U.b[i],&U.b[o])>0) o=i; if(bkcmp(&k,&U.b[o])<0) U.b[o]=k; } // quá nhiều thì bỏ bản cũ nhất khỏi danh sách hiện ra
    }while(FindNextFileW(h,&fd));
    FindClose(h); qsort(U.b,U.nb,sizeof U.b[0],bkcmp);
}
static void restore(int i){
    if(!U.rom[0]||i<0||i>=U.nb) return;
    bk k=U.b[i]; if(msg(MB_YESNO|MB_ICONQUESTION,L"Khôi phục save ngày %ls?\n\nSave đang dùng sẽ được giữ lại trước, nên vẫn quay lại được.",k.when)!=IDYES) return;
    int e=restore_file(U.rom,k.file); backups_load();
    if(e==RS_OK){ _snwprintf(U.note,127,L"Đã khôi phục save ngày %ls",k.when); U.scroll=0; build(); }
    else if(e==RS_RUNNING) msg(MB_ICONWARNING,L"Game đang chạy.\n\nHãy tắt game trước khi khôi phục save.");
    else if(e==RS_BADFILE) msg(MB_ICONWARNING,L"Bản sao lưu này bị hỏng nên không khôi phục. Save hiện tại vẫn nguyên.\n\nHãy chọn bản khác.");
    else if(e==RS_NOBACKUP) msg(MB_ICONWARNING,L"Không giữ lại được save hiện tại nên chưa khôi phục gì.\n\nHãy kiểm tra ổ đĩa còn chỗ trống rồi thử lại.");
    else msg(MB_ICONWARNING,L"Không ghi được file save. Save hiện tại vẫn nguyên.");
}

// ---------- bố cục ----------
#define ROWH 46
#define SHOWN 7
static void add(RECT r, int id){ if(U.ni<64){ U.it[U.ni].r=r; U.it[U.ni++].id=id; } }
static void build(void){
    U.ni=0;
    if(U.page==P_HOME){ add(R(36,408,250,60),I_PLAY); add(R(484,74,138,118),I_VERT); add(R(632,74,138,118),I_HORZ); add(R(478,214,298,58),I_CHEAT); add(R(478,272,298,58),I_KEYS); add(R(478,330,298,58),I_SAVE); return; }
    add(R(28,22,44,44),I_BACK);
    if(U.page==P_CHEAT){
        static const float X[3]={36,418,36},Y[3]={128,128,288}; int c[3]={0};
        for(int i=0;i<NCH;i++){ int g=CH[i].group; add(R(X[g],Y[g]+56*c[g]++,366,56),I_CH0+i); }
        add(R(552,468,100,44),I_ALLOFF); add(R(664,468,120,44),I_DONE);
    } else if(U.page==P_SAVE){ for(int i=0;i<SHOWN&&i+U.scroll<U.nb;i++) add(R(656,104+ROWH*i+7,116,32),I_RES0+i); add(R(36,468,190,44),I_FOLDER); add(R(664,468,120,44),I_DONE); }
    else add(R(664,468,120,44),I_DONE);
}
static int hit(int x,int y){ POINT p={x,y}; for(int i=0;i<U.ni;i++) if(PtInRect(&U.it[i].r,p)) return U.it[i].id; return 0; }
static RECT rof(int id){ for(int i=0;i<U.ni;i++) if(U.it[i].id==id) return U.it[i].r; RECT z={0,0,0,0}; return z; }

// ---------- vẽ ----------
static void chev(void *g, int x, int y, BOOL left, DWORD c){ void *p,*b; float s=5*U.s,k=left?-1:1; GdipCreatePath(0,&p); (void)k;
    GPF GdipAddPathLine(void*,float,float,float,float); if(left){ GdipAddPathLine(p,x+s/2,y-s,x-s/2,y); GdipAddPathLine(p,x-s/2,y,x+s/2,y+s); } else { GdipAddPathLine(p,x-s/2,y-s,x+s/2,y); GdipAddPathLine(p,x+s/2,y,x-s/2,y+s); }
    GdipCreatePen1(A(c),2*U.s,2,&b); GdipDrawPath(g,b,p); GdipDeletePen(b); GdipDeletePath(p); }
static void button(void *g, HDC d, int id, const wchar_t *t, BOOL gold){ RECT r=rof(id); BOOL h=U.hover==id; rra(g,r,10,gold?A(h?0xFFD27A:C_GOLD):h?A(C_HOV):0xCC15172A,gold?0:A(C_LINE)); tx(d,gold?U.f14b:U.f15,gold?0x2A1F08:C_TXT,r,DT_CENTER,t); }
static void tile(void *g, HDC d, int id, BOOL sel, const wchar_t *t){
    RECT r=rof(id); BOOL v=id==I_VERT; rra(g,r,12,A(sel?0x33304A:U.hover==id?C_HOV:C_CARD),A(sel?C_GOLD:C_LINE)); if(sel){ RECT q=r; InflateRect(&q,-1,-1); rra(g,q,11,0,A(C_GOLD)); }
    float x=r.left/U.s,y=r.top/U.s; DWORD c=sel?C_GOLD:0x8A8FB5;
    if(v){ rra(g,R(x+48,y+14,42,28),3,A(c),0); rra(g,R(x+48,y+52,42,28),3,A(mix(c,C_CARD,.35f)),0); } else { rra(g,R(x+16,y+27,52,39),3,A(c),0); rra(g,R(x+70,y+27,52,39),3,A(mix(c,C_CARD,.35f)),0); }
    RECT q=R(x,y+88,138,24); tx(d,U.f13,sel?C_TXT:C_MUT,q,DT_CENTER,t);
}
static void mrow(void *g, HDC d, int id, const wchar_t *t, const wchar_t *sub, DWORD sc, BOOL line){
    RECT r=rof(id); if(U.hover==id){ RECT q=r; InflateRect(&q,-S(4),-S(4)); rra(g,q,9,A(C_HOV),0); }
    float x=r.left/U.s,y=r.top/U.s; tx(d,U.f15,C_TXT,R(x+16,y+8,230,22),DT_LEFT,t); tx(d,U.f13,sc,R(x+16,y+30,240,20),DT_LEFT|DT_END_ELLIPSIS,sub); chev(g,r.right-S(20),(r.top+r.bottom)/2,FALSE,C_MUT);
    if(line){ RECT q={r.left+S(16),r.bottom-(U.s>1.4f?2:1),r.right-S(16),r.bottom}; HBRUSH b=CreateSolidBrush(RGBOF(C_LINE)); FillRect(d,&q,b); DeleteObject(b); }
}
static void shade(void *g, DWORD c){ void *b; GPF GdipFillRectangleI(void*,void*,int,int,int,int); GdipCreateSolidFill(c,&b); GdipFillRectangleI(g,b,0,0,U.w,U.ht); GdipDeleteBrush(b); }
static void keyline(void *g, HDC d, float x, float y, const wchar_t *k, const wchar_t *t){
    float kx=x+16; const wchar_t *p=k; while(*p){ wchar_t one[24]; int n=0; while(*p&&*p!=L'|'&&n<23) one[n++]=*p++; one[n]=0; if(*p) p++; float w=tw(d,U.f11b,one)/U.s+16; if(w<28) w=28; rra(g,R(kx,y+5,w,24),6,A(0x343A60),A(0x4A5180)); tx(d,U.f11b,C_TXT,R(kx,y+5,w,24),DT_CENTER,one); kx+=w+5; }
    tx(d,U.f13,C_MUT,R(x+150,y,220,34),DT_LEFT,t);
}
// Cảnh nền động: tia nắng xoay chậm, sao lấp lánh, bụi sáng bay lên. Hình tự vẽ, không dùng hình của game.
GPF GdipAddPathPolygon(void*,const float*,int);
static float frac(float v){ return v-floorf(v); }
static void dot(void *g, float x, float y, float r, DWORD c){ void *b; GdipCreateSolidFill(c,&b); GdipFillEllipse(g,b,(x-r)*U.s,(y-r)*U.s,2*r*U.s,2*r*U.s); GdipDeleteBrush(b); }
static void scene(void *g, float t){
    const float cx=280,cy=345;
    for(int i=0;i<32;i++){ float a=6.2831853f*i/32+.05f+t*.035f,rr2=(i&1?125:165)+(i&1?5:8)*sinf(t*.8f+i*1.7f),w=.054f; float p[6]={(cx+93*cosf(a-w))*U.s,(cy+93*sinf(a-w))*U.s,(cx+rr2*cosf(a))*U.s,(cy+rr2*sinf(a))*U.s,(cx+93*cosf(a+w))*U.s,(cy+93*sinf(a+w))*U.s};
        void *h,*b; GdipCreatePath(0,&h); GdipAddPathPolygon(h,p,3); GdipCreateSolidFill((i&1?0x80000000u:0xCC000000u)|0xFFD675,&b); GdipFillPath(g,b,h); GdipDeleteBrush(b); GdipDeletePath(h); }
    for(int i=0;i<22;i++){ float x=frac(i*.61803f+.13f)*800+10,y=frac(i*.37519f+.41f)*150+8,k=.5f+.5f*sinf(t*(1.1f+.13f*(i%7))+i*2.3f); dot(g,x,y,.7f+.7f*k,((DWORD)(40+200*k)<<24)|0xFFF3DC); }
}
static void motes(void *g, float t){
    for(int i=0;i<26;i++){ float sp=.022f+.018f*frac(i*.713f),v=frac(i*.6180f+t*sp),x=frac(i*.7548f+.2f)*470+6*sinf(t*.7f+i),y=530-v*330,k=sinf(3.14159f*v); dot(g,x,y,.9f+1.1f*frac(i*.291f),((DWORD)(150*k)<<24)|0xFFD98A); }
}
static void draw(HDC d){
    void *g; HDC m=CreateCompatibleDC(d); HGDIOBJ o=SelectObject(m,U.bg); BitBlt(d,0,0,U.w,U.ht,m,0,0,SRCCOPY); SelectObject(m,o);
    GdipCreateFromHDC(d,&g); GdipSetSmoothingMode(g,4); scene(g,U.anim?(GetTickCount()-U.t0)/1000.0f:0); GdipDeleteGraphics(g);
    o=SelectObject(m,U.fg); BLENDFUNCTION bf={AC_SRC_OVER,0,255,AC_SRC_ALPHA}; AlphaBlend(d,0,0,U.w,U.ht,m,0,0,U.w,U.ht,bf); SelectObject(m,o); DeleteDC(m);
    SetBkMode(d,TRANSPARENT); GdipCreateFromHDC(d,&g); GdipSetSmoothingMode(g,4); if(U.page==P_HOME) motes(g,U.anim?(GetTickCount()-U.t0)/1000.0f:3); wchar_t s[256]; HBRUSH br;
    if(U.page==P_HOME){
        tx(d,U.f38b,0xFFF4DC,R(36,34,420,50),DT_LEFT,L"Golden Sun"); tx(d,U.f18b,0xF9D58E,R(38,84,420,28),DT_LEFT,L"Dark Dawn · Việt hoá");
        rra(g,R(470,28,314,372),16,0xE615172A,0); tx(d,U.f14b,C_GOLD,R(486,40,280,26),DT_LEFT,L"Kiểu màn hình");
        tile(g,d,I_VERT,U.layout!=2,L"Dọc như NDS"); tile(g,d,I_HORZ,U.layout==2,L"Ngang, hình to");
        int n=cheats_n(); if(n) _snwprintf(s,255,L"Đang bật %d cheat",n); else wcscpy(s,L"Đang tắt hết"); mrow(g,d,I_CHEAT,L"Cheat",s,n?C_GOLD:C_MUT,TRUE);
        mrow(g,d,I_KEYS,L"Phím điều khiển",L"Bàn phím và tay cầm Xbox",C_MUT,TRUE);
        if(U.nb) _snwprintf(s,255,L"%d bản sao lưu",U.nb); else wcscpy(s,L"Tự sao lưu mỗi lần lưu game"); mrow(g,d,I_SAVE,L"Save và sao lưu",s,C_MUT,FALSE);
        RECT r=rof(I_PLAY);
        if(U.busy){ rra(g,r,14,0xE620233D,A(C_LINE)); RECT q=r; int f=(r.right-r.left)*job.prog/1000; if(f<S(28)) f=S(28); q.right=q.left+f; rra(g,q,14,A(0x8A6420),0); _snwprintf(s,255,job.zip||job.p?L"Đang Việt hoá… %d%%":L"Đang kiểm tra… %d%%",(int)job.prog/10); tx(d,U.f16b,C_TXT,r,DT_CENTER,s); }
        else { rra(g,r,14,A(U.hover==I_PLAY?0xFFD27A:C_GOLD),0); tx(d,U.f22b,0x2A1F08,r,DT_CENTER,U.hasrom||U.ready?L"Chơi ngay":L"Chọn file game"); }
        const wchar_t *st=U.busy?L"Chỉ làm một lần, lần sau vào thẳng game.":U.ready?L"Nhấn Enter để vào game":U.hasrom?L"Lần đầu sẽ tự Việt hoá, mất chưa tới một phút.":L"Bấm để chọn, hoặc kéo thả file .nds / .zip bản USA vào đây.";
        tx(d,U.f13,U.ready||U.busy||U.hasrom?0xD9D3E2:0xFFC27A,R(36,474,430,22),DT_LEFT,st);
        if(U.logo) GdipDrawImageRectI(g,U.logo,S(688),S(418),S(96),S(96));
        tx(d,U.f14b,0xF9D58E,R(470,444,206,22),DT_RIGHT,L"Người dịch: " TRANSLATOR); if(U.ver[0]){ _snwprintf(s,255,L"Bản dịch %ls",U.ver); s[255]=0; tx(d,U.f13,0xD9D3E2,R(470,466,206,22),DT_RIGHT,s); }
    } else {
        shade(g,0xD612142A); RECT r=rof(I_BACK); if(U.hover==I_BACK) rra(g,r,10,A(C_HOV),0); chev(g,(r.left+r.right)/2,(r.top+r.bottom)/2,TRUE,C_TXT);
        static const wchar_t *const T[]={L"",L"Cheat",L"Phím điều khiển",L"Save và sao lưu"},*const D[]={L"",L"Mặc định tắt hết. Save được sao lưu riêng trước khi bật.",L"Đổi phím: trong game bấm F11, vào Config > Input and hotkeys.",L"Tự sao lưu mỗi lần bạn lưu game. Giữ 10 bản gần nhất và bản cuối mỗi ngày."};
        tx(d,U.f22b,C_TXT,R(80,18,500,30),DT_LEFT,T[U.page]); tx(d,U.f13,C_MUT,R(80,48,690,22),DT_LEFT,D[U.page]);
    }
    if(U.page==P_CHEAT){
        static const float X[3]={36,418,36},Y[3]={128,128,288}; static const int N[3]={2,4,2};
        for(int k=0;k<3;k++){ tx(d,U.f14b,C_GOLD,R(X[k]+4,Y[k]-30,300,26),DT_LEFT,GROUPS[k]); rra(g,R(X[k],Y[k],366,56*N[k]),12,0xF220233D,0); }
        for(int i=0;i<NCH;i++){ RECT r=rof(I_CH0+i); float x=r.left/U.s,y=r.top/U.s; if(U.hover==I_CH0+i){ RECT q=r; InflateRect(&q,-S(4),-S(4)); rra(g,q,9,A(C_HOV),0); }
            if(i+1<NCH&&CH[i+1].group==CH[i].group){ RECT q={r.left+S(16),r.bottom-(U.s>1.4f?2:1),r.right-S(16),r.bottom}; br=CreateSolidBrush(RGBOF(C_LINE)); FillRect(d,&q,br); DeleteObject(br); }
            tx(d,U.f15,C_TXT,R(x+16,y+7,280,22),DT_LEFT,CH[i].name); tx(d,U.f13,C_MUT,R(x+16,y+29,284,20),DT_LEFT|DT_END_ELLIPSIS,CH[i].desc);
            if(CH[i].tag){ float a=x+16+tw(d,U.f15,CH[i].name)/U.s+9,w=tw(d,U.f11b,CH[i].tag)/U.s+14; rra(g,R(a,y+9,w,19),9,A(0x4A3A1E),0); tx(d,U.f11b,0xFFD27A,R(a,y+9,w,19),DT_CENTER,CH[i].tag); }
            float v=U.an[i]; rra(g,R(x+306,y+16,44,24),12,A(mix(C_OFF,C_GOLD,v)),0); void *b; GdipCreateSolidFill(A(mix(0xF6F3EA,0x2A1F08,v)),&b); GdipFillEllipse(g,b,(x+309+20*v)*U.s,(y+19)*U.s,18*U.s,18*U.s); GdipDeleteBrush(b); }
        int n=cheats_n(); if(n) _snwprintf(s,255,L"Đang bật %d cheat",n); else wcscpy(s,L"Đang tắt hết"); tx(d,U.f13,n?C_GOLD:C_MUT,R(40,468,300,44),DT_LEFT,s); button(g,d,I_ALLOFF,L"Tắt hết",FALSE); button(g,d,I_DONE,L"Xong",TRUE);
    } else if(U.page==P_KEYS){
        static const wchar_t *const K[2][9][2]={{{L"Mũi tên",L"Di chuyển"},{L"X",L"Nút A (chọn, nói chuyện)"},{L"Z",L"Nút B (huỷ, chạy)"},{L"S",L"Nút X"},{L"A",L"Nút Y"},{L"Q|W",L"Nút L / nút R"},{L"Enter",L"Start"},{L"Backspace",L"Select"},{L"Chuột",L"Bút cảm ứng, bấm màn dưới"}},
            {{L"Giữ Space",L"Tua nhanh, tự tắt tiếng"},{L"P",L"Tạm dừng / chơi tiếp"},{L"F11",L"Bật / tắt toàn màn hình"},{L"F10",L"Đổi chỗ hai màn"},{L"Shift|F1–F8",L"Lưu nhanh"},{L"F1–F8",L"Bấm 2 lần để mở lại"},{L"F12",L"Hoàn tác khi mở nhầm"},{L"Alt|F4",L"Thoát, nhớ save trước"},{L"Tay cầm",L"Xbox: A B X Y đúng tên"}}};
        for(int c=0;c<2;c++){ float x=c?418:36; tx(d,U.f14b,C_GOLD,R(x+4,82,300,26),DT_LEFT,c?L"Tiện ích":L"Chơi game"); rra(g,R(x,112,366,9*37+12),12,0xF220233D,0); for(int i=0;i<9;i++) keyline(g,d,x,119+37*i,K[c][i][0],K[c][i][1]); }
        button(g,d,I_DONE,L"Xong",TRUE);
    } else if(U.page==P_SAVE){
        int n=U.nb<SHOWN?U.nb:SHOWN; rra(g,R(36,104,748,ROWH*(n?n:2)),12,0xF220233D,0);
        if(!n) tx(d,U.f15,C_MUT,R(36,104,748,ROWH*2),DT_CENTER,L"Chưa có bản sao lưu nào. Chơi và save trong game là sẽ có.");
        for(int i=0;i<n;i++){ bk *k=&U.b[i+U.scroll]; float y=104+ROWH*i; tx(d,U.f15,C_TXT,R(52,y,260,ROWH),DT_LEFT,k->when); if(k->tag){ float w=tw(d,U.f11b,k->tag)/U.s+16; rra(g,R(236,y+13,w,20),10,A(0x4A3A1E),0); tx(d,U.f11b,0xFFD27A,R(236,y+13,w,20),DT_CENTER,k->tag); } else if(!i&&!U.scroll) tx(d,U.f13,C_MUT,R(236,y,200,ROWH),DT_LEFT,L"Mới nhất");
            if(i<n-1){ RECT q=R(52,y+ROWH-1,716,1); if(q.bottom<=q.top) q.bottom=q.top+1; br=CreateSolidBrush(RGBOF(C_LINE)); FillRect(d,&q,br); DeleteObject(br); } button(g,d,I_RES0+i,L"Khôi phục",FALSE); }
        if(U.nb>SHOWN){ _snwprintf(s,255,L"Lăn chuột để xem thêm (%d–%d trong %d)",U.scroll+1,U.scroll+n,U.nb); tx(d,U.f13,C_MUT,R(40,428,500,24),DT_LEFT,s); }
        button(g,d,I_FOLDER,L"Mở thư mục save",FALSE); if(U.note[0]) tx(d,U.f13,C_GOLD,R(240,468,410,44),DT_LEFT,U.note); button(g,d,I_DONE,L"Xong",TRUE);
    }
    if(U.keys&&!U.modal&&U.focus<U.ni){ RECT q=U.it[U.focus].r; InflateRect(&q,S(3),S(3)); rra(g,q,12,0,A(C_TXT)); }
    if(U.modal){
        shade(g,0xB0080914); RECT t={0,0,S(420),0}; SelectObject(d,U.f15); DrawTextW(d,U.mt,-1,&t,DT_CALCRECT|DT_WORDBREAK|DT_NOPREFIX); int th=t.bottom; if(th>S(340)) th=S(340);
        int cw=S(476),chh=th+S(28+20+40+24),x=(U.w-cw)/2,y=(U.ht-chh)/2; RECT c={x,y,x+cw,y+chh}; rra(g,c,16,A(C_CARD),A(C_LINE)); RECT q={x+S(28),y+S(28),x+cw-S(28),y+S(28)+th}; SetTextColor(d,RGBOF(C_TXT)); SelectObject(d,U.f15); DrawTextW(d,U.mt,-1,&q,DT_WORDBREAK|DT_NOPREFIX);
        BOOL yn=(U.mfl&0xF)==MB_YESNO; int by=q.bottom+S(20); U.ni=0; RECT b1={c.right-S(28+124),by,c.right-S(28),by+S(40)}; add(b1,I_YES); if(yn){ RECT b2={b1.left-S(10+124),by,b1.left-S(10),by+S(40)}; add(b2,I_NO); }
        BOOL def2=yn&&(U.mfl&MB_DEFBUTTON2); button(g,d,I_YES,yn?L"Có":L"Đã hiểu",!def2); if(yn) button(g,d,I_NO,L"Không",def2);
    }
    GdipDeleteGraphics(g);
}

// ---------- thao tác ----------
static void inval(void); static void go(int page);
// Chép file game người chơi chọn hoặc kéo thả vào thư mục launcher. Chép ra file tạm trước để không để lại file dở dang.
static void add_rom(const wchar_t *src){
    const wchar_t *e=wcsrchr(src,L'.'),*b=wcsrchr(src,L'\\'); if(!e||!b||(_wcsicmp(e,L".nds")&&_wcsicmp(e,L".zip"))){ msg(MB_ICONINFORMATION,L"Chỉ nhận file .nds hoặc .zip.\n\nFile .7z hoặc .rar thì hãy giải nén ra trước."); return; }
    wchar_t dst[MAXP],t[MAXP]; join(dst,root,b+1); WIN32_FILE_ATTRIBUTE_DATA x,y;
    if(_wcsicmp(dst,src)){
        if(!GetFileAttributesExW(src,GetFileExInfoStandard,&x)){ msg(MB_ICONWARNING,L"Không đọc được file:\n%ls",src); return; }
        BOOL same=GetFileAttributesExW(dst,GetFileExInfoStandard,&y)&&x.nFileSizeLow==y.nFileSizeLow&&x.nFileSizeHigh==y.nFileSizeHigh&&!CompareFileTime(&x.ftLastWriteTime,&y.ftLastWriteTime);
        for(int i=2;!same&&isfile(dst)&&i<100;i++){ wchar_t st[MAXP],nm[MAXP]; stem_of(src,st); _snwprintf(nm,MAXP-1,L"%ls (%d)%ls",st,i,e); nm[MAXP-1]=0; join(dst,root,nm); } // trùng tên nhưng khác file: đặt tên khác, không đè
        if(!same){
            if(disk_free()<(((ULONGLONG)x.nFileSizeHigh<<32)|x.nFileSizeLow)+OUT_SIZE+16*1024*1024){ msg(MB_ICONWARNING,L"Ổ đĩa không đủ chỗ trống để chép file game vào đây.\n\nCần khoảng 600 MB."); return; }
            join(t,root,L"~chep_tam.tmp"); HCURSOR o=SetCursor(LoadCursorW(NULL,(LPCWSTR)IDC_WAIT)); BOOL ok=CopyFileW(src,t,FALSE)&&MoveFileExW(t,dst,MOVEFILE_WRITE_THROUGH); SetCursor(o);
            if(!ok){ DeleteFileW(t); msg(MB_ICONWARNING,L"Không chép được file game vào thư mục này.\n\nHãy kiểm tra ổ đĩa còn trống ít nhất 600 MB."); return; }
        }
    }
    ui_scan(); if(U.page!=P_HOME) go(P_HOME); inval(); PostMessageW(U.h,WM_APP,0,0);
}
static void pick_rom(void){
    static wchar_t f[MAXP]; f[0]=0; OPENFILENAMEW o; memset(&o,0,sizeof o); o.lStructSize=sizeof o; o.hwndOwner=U.h; o.lpstrFile=f; o.nMaxFile=MAXP; o.lpstrTitle=L"Chọn file game gốc, bản USA (.nds hoặc .zip)"; o.lpstrFilter=L"File game (*.nds; *.zip)\0*.nds;*.zip\0"; o.Flags=OFN_FILEMUSTEXIST|OFN_NOCHANGEDIR|OFN_HIDEREADONLY;
    if(GetOpenFileNameW(&o)) add_rom(f);
}
static void inval(void){ InvalidateRect(U.h,NULL,FALSE); }
static void go(int page){ if(U.page==P_CHEAT&&page!=P_CHEAT) cheats_save(); U.page=page; U.hover=0; U.focus=0; U.keys=FALSE; U.note[0]=0; U.scroll=0; if(page==P_SAVE||page==P_HOME) backups_load(); build(); inval(); }
static int pump_modal(void){ MSG m; while(!U.mres&&GetMessageW(&m,NULL,0,0)>0){ TranslateMessage(&m); DispatchMessageW(&m); } return U.mres; }
static int ui_msg(UINT f, const wchar_t *t){
    U.modal=1; U.mres=0; U.mfl=f; wcsncpy(U.mt,t,2047); U.mt[2047]=0; U.hover=0; inval(); int r=pump_modal(); U.modal=0; build(); inval();
    BOOL yn=(f&0xF)==MB_YESNO; return r==I_YES?(yn?IDYES:IDOK):IDNO;
}
static void ui_wait(HANDLE t){ // mỗi vòng chỉ xử lý một thông điệp rồi kiểm tra lại, để máy vẽ chậm cũng không bị kẹt
    U.busy=1; MSG m; DWORD last=0;
    while(WaitForSingleObject(t,0)==WAIT_TIMEOUT){
        if(GetTickCount()-last>100){ last=GetTickCount(); inval(); }
        MsgWaitForMultipleObjects(1,&t,FALSE,40,QS_ALLINPUT);
        if(PeekMessageW(&m,NULL,0,0,PM_REMOVE)){ TranslateMessage(&m); DispatchMessageW(&m); }
    }
    U.busy=0; inval();
}
static void play(void){
    static BOOL in; if(in) return; in=TRUE; if(U.page!=P_HOME) go(P_HOME);
    if(game_running()){ msg(MB_ICONINFORMATION,L"melonDS trong thư mục này đang chạy.\n\nHãy lưu và tắt game trước, để tránh ghi đè save."); in=FALSE; return; }
    wchar_t rom[MAXP]=L""; if(find_game(rom)&&ensure_save(rom)&&(backup(rom)!=BK_FAIL||msg(MB_YESNO|MB_ICONWARNING|MB_DEFBUTTON2,L"Không sao lưu được save.\n\nHãy kiểm tra ổ đĩa còn chỗ trống. Vẫn vào game?")==IDYES)){ ensure_cheat(rom); wcscpy(U.rom,rom); U.ret=1; DestroyWindow(U.h); } else { ui_scan(); inval(); }
    in=FALSE;
}
static void act(int id){
    if(U.modal){ if(id==I_YES||id==I_NO) U.mres=id; return; }
    if(U.busy||!id) return;
    if(id==I_PLAY){ ui_scan(); if(U.ready||U.hasrom) PostMessageW(U.h,WM_APP,0,0); else pick_rom(); }
    else if(id==I_VERT||id==I_HORZ){ U.layout=id==I_VERT?1:2; layout_set(U.layout); inval(); }
    else if(id==I_CHEAT||id==I_SAVE){ if(!U.rom[0]) msg(MB_ICONINFORMATION,L"Hãy thêm file game trước đã."); else go(id==I_CHEAT?P_CHEAT:P_SAVE); }
    else if(id==I_KEYS) go(P_KEYS);
    else if(id==I_BACK||id==I_DONE) go(P_HOME);
    else if(id==I_FOLDER){ wchar_t d[MAXP]; join(d,root,L"Save"); CreateDirectoryW(d,NULL); ShellExecuteW(U.h,L"open",d,NULL,NULL,SW_SHOWNORMAL); }
    else if(id==I_ALLOFF||(id>=I_CH0&&id<I_CH0+NCH)){ if(id==I_ALLOFF) memset(U.on,0,sizeof U.on); else U.on[id-I_CH0]^=1; SetTimer(U.h,1,15,NULL); inval(); }
    else if(id>=I_RES0&&id<I_RES0+SHOWN) restore(id-I_RES0+U.scroll);
}
static LRESULT CALLBACK uiproc(HWND h,UINT m,WPARAM w,LPARAM l){
    switch(m){
    case WM_PAINT:{ DWORD p0=GetTickCount(); PAINTSTRUCT ps; HDC wd=BeginPaint(h,&ps),d=CreateCompatibleDC(wd); HBITMAP bm=CreateCompatibleBitmap(wd,U.w,U.ht); HGDIOBJ ob=SelectObject(d,bm),of=GetCurrentObject(d,OBJ_FONT); draw(d); BitBlt(wd,0,0,U.w,U.ht,d,0,0,SRCCOPY); SelectObject(d,of); SelectObject(d,ob); DeleteObject(bm); DeleteDC(d); EndPaint(h,&ps); U.pend=GetTickCount(); U.pcost=U.pend-p0; if(U.pcost>200) U.pcost=200; return 0; }
    case WM_ERASEBKGND: return 1;
    case WM_APP: play(); return 0;
    case WM_DROPFILES:{ static wchar_t f[MAXP]; HDROP q=(HDROP)w; UINT n=DragQueryFileW(q,0,f,MAXP); DragFinish(q); if(n&&!U.busy&&!U.modal) add_rom(f); return 0; }
    case WM_ACTIVATE: if(LOWORD(w)&&!U.busy&&!U.modal){ ui_scan(); inval(); } break;
    case WM_TIMER: if(w==2){ if(U.page==P_HOME&&!U.modal&&!U.busy&&GetTickCount()-U.pend>=33+2*U.pcost&&!IsIconic(h)&&GetForegroundWindow()==h) inval(); return 0; } { BOOL more=FALSE; for(int i=0;i<NCH;i++){ float t=U.on[i]?1:0,*a=&U.an[i]; if(*a<t){ *a+=.14f; if(*a>t)*a=t; } else if(*a>t){ *a-=.14f; if(*a<t)*a=t; } if(*a!=t) more=TRUE; } if(!more) KillTimer(h,1); inval(); return 0; }
    case WM_MOUSEMOVE:{ int k=U.busy?0:hit((short)LOWORD(l),(short)HIWORD(l)); if(k!=U.hover){ U.hover=k; inval(); } TRACKMOUSEEVENT t={sizeof t,TME_LEAVE,h,0}; TrackMouseEvent(&t); SetCursor(LoadCursorW(NULL,(LPCWSTR)(k?IDC_HAND:IDC_ARROW))); return 0; }
    case WM_MOUSELEAVE: if(U.hover){ U.hover=0; inval(); } return 0;
    case WM_MOUSEWHEEL: if(U.page==P_SAVE&&!U.modal&&U.nb>SHOWN){ int s=U.scroll-(short)HIWORD(w)/WHEEL_DELTA; if(s<0)s=0; if(s>U.nb-SHOWN)s=U.nb-SHOWN; U.scroll=s; build(); inval(); } return 0;
    case WM_LBUTTONDOWN: case WM_LBUTTONDBLCLK: U.keys=FALSE; act(hit((short)LOWORD(l),(short)HIWORD(l))); return 0;
    case WM_KEYDOWN:
        if(U.busy) return 0;
        if(U.modal){ BOOL yn=(U.mfl&0xF)==MB_YESNO; if(w==VK_RETURN) U.mres=yn&&(U.mfl&MB_DEFBUTTON2)?I_NO:I_YES; else if(w==VK_ESCAPE) U.mres=yn?I_NO:I_YES; return 0; }
        { int d=0; if(w==VK_DOWN||w==VK_RIGHT||(w==VK_TAB&&GetKeyState(VK_SHIFT)>=0)) d=1; else if(w==VK_UP||w==VK_LEFT||w==VK_TAB) d=U.ni-1;
          if(d){ if(U.keys) U.focus=(U.focus+d)%U.ni; U.keys=TRUE; inval(); }
          else if(w==VK_SPACE&&U.keys) act(U.it[U.focus].id);
          else if(w==VK_RETURN){ if(U.keys) act(U.it[U.focus].id); else act(U.page==P_HOME?I_PLAY:I_DONE); }
          else if(w==VK_ESCAPE){ if(U.page!=P_HOME) go(P_HOME); else DestroyWindow(h); } } return 0;
    case WM_CLOSE: if(U.busy){ job.cancel=1; return 0; } if(U.modal){ U.mres=(U.mfl&0xF)==MB_YESNO?I_NO:I_YES; return 0; } if(U.page==P_CHEAT) cheats_save(); DestroyWindow(h); return 0;
    case WM_DESTROY: PostQuitMessage(0); return 0;
    }
    return DefWindowProcW(h,m,w,l);
}
static void *res_image(int id, IStream **st){
    HRSRC rs=FindResourceW(NULL,MAKEINTRESOURCEW(id),(LPCWSTR)RT_RCDATA); DWORD n=rs?SizeofResource(NULL,rs):0; if(!n) return NULL; HGLOBAL g=GlobalAlloc(GMEM_MOVEABLE,n); void *p=GlobalLock(g); memcpy(p,LockResource(LoadResource(NULL,rs)),n); GlobalUnlock(g);
    void *im=NULL; CreateStreamOnHGlobal(g,TRUE,st); if(!*st||GdipCreateBitmapFromStream(*st,&im)) return NULL; return im;
}
GPF GdipCreateBitmapFromScan0(int,int,int,int,void*,void**); GPF GdipGetImageGraphicsContext(void*,void**);
static HBITMAP dib(void **bits){ BITMAPINFO bi; memset(&bi,0,sizeof bi); bi.bmiHeader.biSize=sizeof bi.bmiHeader; bi.bmiHeader.biWidth=U.w; bi.bmiHeader.biHeight=-U.ht; bi.bmiHeader.biPlanes=1; bi.bmiHeader.biBitCount=32; return CreateDIBSection(NULL,&bi,DIB_RGB_COLORS,bits,NULL,0); }
// Thu nhỏ sẵn các lớp hình theo kích thước cửa sổ để mỗi khung vẽ nhẹ
static void load_bg(void){
    for(int k=0;k<2;k++){
        void *bits=NULL,*im,*bm=NULL,*g; HBITMAP b=dib(&bits); IStream *st=NULL; if(b&&bits&&!k) for(int i=0;i<U.w*U.ht;i++) ((DWORD*)bits)[i]=A(C_BG);
        im=res_image(k?3:2,&st); if(im&&bits&&!GdipCreateBitmapFromScan0(U.w,U.ht,U.w*4,0xE200B,bits,&bm)){ GdipGetImageGraphicsContext(bm,&g); GdipSetInterpolationMode(g,7); GdipDrawImageRectI(g,im,-1,-1,U.w+2,U.ht+2); GdipDeleteGraphics(g); GdipDisposeImage(bm); }
        if(im) GdipDisposeImage(im);
        if(st) IStream_Release(st);
        if(k) U.fg=b; else U.bg=b;
    }
    void *im,*g; IStream *st=NULL; im=res_image(4,&st); 
    if(im&&!GdipCreateBitmapFromScan0(S(96),S(96),0,0xE200B,NULL,&U.logo)){ GdipGetImageGraphicsContext(U.logo,&g); GdipSetInterpolationMode(g,7); GdipDrawImageRectI(g,im,0,0,S(96),S(96)); GdipDeleteGraphics(g); }
    if(im) GdipDisposeImage(im);
    if(st) IStream_Release(st);
}
// Trả về TRUE và đường dẫn game nếu người chơi bấm "Chơi ngay"
static BOOL launcher(wchar_t *rom){
    void *old=ctx(-2); memset(&U,0,sizeof U); ui_scan(); if(U.rom[0]) ensure_cheat(U.rom); cheats_load(); backups_load(); U.layout=layout_get();
    HDC sc=GetDC(NULL); U.s=GetDeviceCaps(sc,LOGPIXELSY)/96.0f; ReleaseDC(NULL,sc); RECT wa; SystemParametersInfoW(SPI_GETWORKAREA,0,&wa,0);
    float mx=(float)(wa.bottom-wa.top-GetSystemMetrics(SM_CYCAPTION)-20)/540,mw=(float)(wa.right-wa.left-20)/820; if(U.s>mx) U.s=mx; if(U.s>mw) U.s=mw; U.w=S(820); U.ht=S(540); build();
    #define FN(px,wt) CreateFontW(-S(px),0,0,0,wt,0,0,0,DEFAULT_CHARSET,0,0,CLEARTYPE_QUALITY,0,L"Segoe UI")
    U.f11b=FN(11.5f,600); U.f13=FN(13,400); U.f14b=FN(14,600); U.f15=FN(15,400); U.f16b=FN(16,600); U.f18b=FN(18,600); U.f22b=FN(21,600); U.f38b=FN(38,700);
    ULONG_PTR tk; gpin gi={1,NULL,FALSE,FALSE}; GdiplusStartup(&tk,&gi,NULL); load_bg();
    HINSTANCE in=GetModuleHandleW(NULL); WNDCLASSW wc={0}; wc.lpfnWndProc=uiproc; wc.hInstance=in; wc.lpszClassName=L"gsddlauncher"; wc.hIcon=LoadIconW(in,MAKEINTRESOURCEW(1)); wc.style=CS_DBLCLKS; RegisterClassW(&wc);
    DWORD st=WS_OVERLAPPED|WS_CAPTION|WS_SYSMENU|WS_MINIMIZEBOX; RECT r={0,0,U.w,U.ht}; AdjustWindowRect(&r,st,FALSE); int W=r.right-r.left,H=r.bottom-r.top;
    U.h=CreateWindowW(L"gsddlauncher",TITLE,st,wa.left+(wa.right-wa.left-W)/2,wa.top+(wa.bottom-wa.top-H)/2,W,H,NULL,NULL,in,NULL);
    HRESULT (WINAPI *dw)(HWND,DWORD,const void*,DWORD)=(void*)GetProcAddress(LoadLibraryExW(L"dwmapi.dll",NULL,LOAD_LIBRARY_SEARCH_SYSTEM32),"DwmSetWindowAttribute"); BOOL dk=TRUE; COLORREF cc=RGB(14,15,34); if(dw){ dw(U.h,20,&dk,sizeof dk); dw(U.h,35,&cc,sizeof cc); }
    DragAcceptFiles(U.h,TRUE); msg_hook=ui_msg; job_wait=ui_wait; if(wcsstr(GetCommandLineW(),L"/cheat")&&U.rom[0]) go(P_CHEAT);
    SystemParametersInfoW(SPI_GETCLIENTAREAANIMATION,0,&U.anim,0); U.t0=GetTickCount(); if(U.anim) SetTimer(U.h,2,33,NULL); // tắt theo cài đặt hiệu ứng của Windows
    ShowWindow(U.h,SW_SHOW); SetForegroundWindow(U.h); MSG m; while(GetMessageW(&m,NULL,0,0)>0){ TranslateMessage(&m); DispatchMessageW(&m); }
    msg_hook=NULL; job_wait=NULL; DeleteObject(U.bg); DeleteObject(U.fg); if(U.logo) GdipDisposeImage(U.logo); GdiplusShutdown(tk); if(old) ctx((INT_PTR)old);
    if(U.ret) wcscpy(rom,U.rom); return U.ret;
}
