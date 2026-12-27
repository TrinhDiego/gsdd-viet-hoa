// Cài đặt sẵn cho melonDS. Nội dung mặc định nằm ở config/melonDS.toml, được nhúng lúc build.
#pragma once
#include "config_default.h" // static const char CONFIG[]

// Cửa sổ đặt vừa màn hình, ghi theo định dạng QWidget::saveGeometry của Qt.
static void geometry(char *o, BOOL wide){
    RECT r; SystemParametersInfoW(SPI_GETWORKAREA,0,&r,0); int H=r.bottom-r.top-31-21-20,W=r.right-r.left; if(H<474) H=474;
    int w=H*256/474,h=H+21; if(wide){ w=W*9/10; h=w*192/512; if(h>H){ h=H; w=h*512/192; } h+=21; }
    int x=r.left+(W-w)/2,y=r.top+31+(wide?(H+20-h)/2:10); BYTE b[70]; int n=0;
    #define P32(v) do{ DWORD z=(DWORD)(v); b[n++]=z>>24; b[n++]=z>>16; b[n++]=z>>8; b[n++]=z; }while(0)
    P32(0x01D9D0CB); b[n++]=0; b[n++]=3; b[n++]=0; b[n++]=0;
    P32(x-1); P32(y-31); P32(x+w); P32(y+h); P32(x); P32(y); P32(x+w-1); P32(y+h-1);
    P32(0); b[n++]=0; b[n++]=0; P32(GetSystemMetrics(0)); P32(x); P32(y); P32(x+w-1); P32(y+h-1);
    static const char T[]="ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789+/"; // n = 66, chia hết cho 3
    for(int i=0;i<n;i+=3){ DWORD v=b[i]<<16|b[i+1]<<8|b[i+2]; *o++=T[v>>18]; *o++=T[v>>12&63]; *o++=T[v>>6&63]; *o++=T[v&63]; }
    *o=0;
}
// Thay dòng "key = ..." đầu tiên trong bộ đệm toml. FALSE nếu không có.
static BOOL setline(char *t, size_t cap, const char *key, const char *val){
    size_t k=strlen(key); char *p=t;
    while(p&&*p){ if(!strncmp(p,key,k)&&!strncmp(p+k," = ",3)) break; p=strchr(p,'\n'); if(p) p++; }
    if(!p||!*p) return FALSE;
    p+=k+3; size_t old=strcspn(p,"\r\n"),n=strlen(val); if(strlen(t)+n-old+1>cap) return TRUE;
    memmove(p+n,p+old,strlen(p+old)+1); memcpy(p,val,n); return TRUE;
}
// Chỉ chạy một lần cho mỗi thư mục, đánh dấu bằng file <name>.ok.
static BOOL once(const wchar_t *dir, const wchar_t *name){ wchar_t p[MAXP]; join(p,dir,name); if(isfile(p)) return FALSE; write_atomic(p,"1",1,TRUE); return TRUE; }

// Tạo cài đặt nếu chưa có. Đã có thì chỉ cập nhật đường dẫn Save (phòng khi chuyển thư mục) và vài sửa đổi một lần
// cho bản launcher cũ; các lựa chọn khác của người chơi được giữ nguyên. FALSE nếu có file mà không đọc được.
static BOOL ensure_config(void){
    wchar_t d[MAXP],p[MAXP],w[MAXP]; join(d,root,L"melonDS\\portable"); CreateDirectoryW(d,NULL); join(p,d,L"melonDS.toml");
    DWORD n=0; BYTE *f=readall(p,256*1024,&n); if(!f&&isfile(p)) return FALSE;
    size_t cap=n+sizeof CONFIG+32768; char *t=calloc(1,cap); if(!t){ free(f); return FALSE; }
    if(f&&n) memcpy(t,f,n); else strcpy(t,CONFIG);
    char *orig=_strdup(f?t:"");
    join(w,root,L"Save"); CreateDirectoryW(w,NULL); static char u[MAXP*3],v[MAXP*6]; int j=0; WideCharToMultiByte(CP_UTF8,0,w,-1,u,sizeof u,NULL,NULL);
    v[j++]='"'; for(char *q=u;*q;q++){ if(*q=='\\') v[j++]='\\'; v[j++]=*q; } v[j++]='"'; v[j]=0;
    setline(t,cap,"SaveFilePath",v); setline(t,cap,"SavestatePath",v); setline(t,cap,"CheatFilePath",v);
    if(once(d,L"jit.ok")){ char *jt=strstr(t,"[JIT]"); if(!jt) strcat(t,"\n[JIT]\nEnable = true\n"); else setline(jt,cap-(jt-t),"Enable","true"); }
    // Select từ Shift phải sang Backspace: bấm Shift nhiều lần làm Windows bật Sticky Keys.
    if(once(d,L"select.ok")){ char *kb=strstr(t,"[Instance0.Keyboard]"),*sl=kb?strstr(kb,"\nSelect = -2130706400"):NULL; if(sl) setline(sl+1,cap-(sl+1-t),"Select","16777219"); }
    // Mức 4x làm khung thoại hai dòng bị một vệt ngang.
    if(once(d,L"net3x.ok")){ char *gl=strstr(t,"[3D.GL]"),*sf=gl?strstr(gl,"ScaleFactor = 4"):NULL; if(sf&&(sf[15]=='\n'||sf[15]=='\r'||!sf[15])) sf[14]='3'; }
    if(once(d,L"pause.ok")){ char *kb=strstr(t,"[Instance0.Keyboard]"),*nx=kb?strstr(kb,"\n["):NULL,*pp=kb?strstr(kb,"HK_Pause = -1"):NULL; if(pp&&(!nx||pp<nx)) setline(kb,cap-(kb-t),"HK_Pause","80"); }
    char *h=strstr(t,"[Instance0.Window0]");
    if(h&&!strstr(h,"Geometry = ")&&(h=strchr(h,'\n'))){ char g[128],l[160]; geometry(g,strstr(h,"ScreenLayout = 2")!=NULL); int m=sprintf(l,"Geometry = \"%s\"\n",g); h++; memmove(h+m,h,strlen(h)+1); memcpy(h,l,m); }
    BOOL ok=orig&&!strcmp(orig,t)?TRUE:write_atomic(p,t,(DWORD)strlen(t),TRUE);
    free(orig); free(t); free(f); return ok;
}
