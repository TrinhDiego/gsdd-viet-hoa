// Cheat có sẵn. Mặc định tắt hết.
// Ghi vào Save\<tên game>.mch của melonDS, trong nhóm riêng CAT_NAME. Mã người chơi tự thêm được giữ nguyên.
#pragma once
typedef struct { const wchar_t *name,*desc,*tag; const char *code; int group; } cheat;
static const wchar_t *const GROUPS[3]={L"Tiện lợi",L"Chiến đấu",L"Mạnh tay"};
#define CAT_NAME "Cheat có sẵn (bản Việt hoá)"
static const cheat CH[]={
 {L"Đầy tiền",L"Bấm Backspace trong game để nhận 999.999",NULL,"94000130 FFFB0000\n0207DD2C 000F423F\nD2000000 00000000\n",0},
 {L"Không gặp quái ngẫu nhiên",L"Giữ Z khi đi để tránh trận",NULL,"94000130 FFFD0000\n1207DD8C 00000000\nD2000000 00000000\n",0},
 {L"Hồi đầy HP",L"Bấm Backspace + Q, dùng cả trong trận",NULL,"94000130 FDFB0000\nC0000000 00000007\nDA000000 0207B1BA\nD7000000 0207B1BE\nDC000000 0000015A\nD2000000 00000000\n",1},
 {L"Hồi đầy PP",L"Bấm Backspace + W, dùng cả trong trận",NULL,"94000130 FEFB0000\nC0000000 00000007\nDA000000 0207B1BC\nD7000000 0207B1C0\nDC000000 0000015A\nD2000000 00000000\n",1},
 {L"Luôn tung đòn đặc biệt",L"Đánh bằng vũ khí là ra đòn mạnh nhất",NULL,"5213C210 EB000016\n0213C210 E2410001\n0213C1D4 E3A00000\n0213C184 E3A09A01\nD2000000 00000000\n",1},
 {L"Thắng trận luôn rơi đồ",L"Quái có đồ thì chắc chắn rơi",NULL,"521219CC D8BD87F0\n021219CC E1A00000\n02121A38 E3500000\nD2000000 00000000\n",1},
 {L"Kinh nghiệm x128",L"Lên cấp rất nhanh, không lấy lại được",L"Dễ mất hay","5212194C E0820000\n1212194C 00000380\nD0000000 00000000\n",2},
 {L"Đi xuyên tường",L"Giữ X để đi xuyên. Nhớ save trước",L"Dễ kẹt game","52112AF0 E59F00C0\n12112AEE 00000A00\nD2000000 00000000\n52112AF0 E59F00C0\n94000130 FFFE0000\n12112AEE 0000EA00\nD2000000 00000000\n52112F80 E28D3B01\n12112F4C 00006B07\n12112FB8 00006A02\nD0000000 00000000\n52112F80 E28D3B01\n94000130 FFFE0000\n12112F4C 00006B18\n12112FB8 00006B19\nD2000000 00000000\n",2},
};
#define NCH ((int)(sizeof CH/sizeof CH[0]))

static void u8(const wchar_t *w, char *o, int n){ WideCharToMultiByte(CP_UTF8,0,w,-1,o,n,NULL,NULL); }
static void mch_path(const wchar_t *rom, wchar_t *p){ wchar_t d[MAXP],st[MAXP]; join(d,root,L"Save"); stem_of(rom,st); join(p,d,st); wcscat(p,L".mch"); }
// Đọc file .mch: tách phần của người chơi (rest) và trạng thái các cheat có sẵn (on).
// Trả về số mã khác đang bật, hoặc -1 nếu có file mà không đọc được (khi đó không được ghi đè).
static int mch_read(const wchar_t *p, char **rest, BOOL *on){
    DWORD n=0; char *f=(char*)readall(p,4*1024*1024,&n); char *r=calloc(1,(size_t)n+2); *rest=r; int other=0; memset(on,0,sizeof(BOOL)*NCH);
    if(!f||!r){ free(f); return isfile(p)?-1:0; }
    f[n]=0; BOOL mine=FALSE; size_t k=0;
    for(char *q=f;*q;){
        char *e=strchr(q,'\n'); size_t l=e?(size_t)(e-q+1):strlen(q); char *s=q; while(*s==' '||*s=='\t') s++;
        if(!strncmp(s,"CAT",3)||!strncmp(s,"ROOT",4)){ char c=q[l]; q[l]=0; mine=strstr(s,CAT_NAME)!=NULL; q[l]=c; }
        if(!mine){ memcpy(r+k,q,l); k+=l; if(!strncmp(s,"CODE 1 ",7)) other++; }
        else if(!strncmp(s,"CODE 1 ",7)) for(int i=0;i<NCH;i++){ char nm[128]; u8(CH[i].name,nm,sizeof nm); size_t m=strlen(nm); if(!strncmp(s+7,nm,m)&&(s[7+m]=='\r'||s[7+m]=='\n'||!s[7+m])) on[i]=TRUE; }
        q+=l;
    }
    r[k]=0; free(f); return other;
}
static BOOL mch_write(const wchar_t *p, const char *rest, const BOOL *on){
    size_t cap=strlen(rest)+16384; char *o=malloc(cap); if(!o) return FALSE;
    int n=sprintf(o,"%s%sCAT 0 %s\n\n",rest,*rest&&rest[strlen(rest)-1]!='\n'?"\n":"",CAT_NAME);
    for(int i=0;i<NCH;i++){ char nm[128],ds[256]; u8(CH[i].name,nm,sizeof nm); u8(CH[i].desc,ds,sizeof ds); n+=sprintf(o+n,"CODE %d %s\nDESC %s\n%s\n",on[i]?1:0,nm,ds,CH[i].code); }
    BOOL ok=write_atomic(p,o,n,TRUE); free(o); return ok;
}
// Bật hoặc tắt EnableCheats trong [Instance0]
static void toml_cheats(BOOL on){
    wchar_t p[MAXP]; join(p,root,L"melonDS\\portable\\melonDS.toml"); DWORD n=0; BYTE *f=readall(p,256*1024,&n); if(!f) return;
    char *t=calloc(1,n+128); if(!t){ free(f); return; } memcpy(t,f,n); free(f);
    char *s=strstr(t,"[Instance0]"); if(!s){ free(t); return; }
    char *k=strstr(s,"\nEnableCheats = "),*nx=strstr(s+1,"\n[");
    if(k&&(!nx||k<nx)) setline(k+1,n+128-(k+1-t),"EnableCheats",on?"true":"false");
    else if((k=strchr(s,'\n'))){ char l[40]; int m=sprintf(l,"EnableCheats = %s\n",on?"true":"false"); k++; memmove(k+m,k,strlen(k)+1); memcpy(k,l,m); }
    write_atomic(p,t,(DWORD)strlen(t),TRUE); free(t);
}
static BOOL toml_cheats_on(void){
    wchar_t p[MAXP]; join(p,root,L"melonDS\\portable\\melonDS.toml"); DWORD n=0; BYTE *f=readall(p,256*1024,&n); if(!f) return FALSE;
    f[n]=0; BOOL r=strstr((char*)f,"\nEnableCheats = true")!=NULL; free(f); return r;
}
// Lên bản dịch mới: mang theo danh sách cheat của bản cũ
static void ensure_cheat(const wchar_t *rom){
    wchar_t p[MAXP+8],d[MAXP],b[MAXP]=L""; mch_path(rom,p); if(isfile(p)) return;
    ULONGLONG t=0; int s=0; join(d,root,L"Save"); newest(d,L"*.mch",FALSE,b,&t,&s); if(s) CopyFileW(b,p,TRUE);
}
static int cheats_active(const wchar_t *rom){
    if(!toml_cheats_on()) return 0;
    wchar_t p[MAXP+8]; char *r; BOOL on[NCH]; mch_path(rom,p); int n=mch_read(p,&r,on); free(r); if(n<0) n=0; for(int i=0;i<NCH;i++) n+=on[i]; return n;
}

