// Bảo vệ save: nhận dạng, nhập từ giả lập khác, sao lưu và khôi phục.
#pragma once
#define SAVESIZE (256*1024)
#define SAVEBLOCK 0x4000
enum { SV_BAD, SV_EMPTY, SV_OK };

// Save của Dark Dawn gồm 16 khối 16 KB, mỗi khối mở đầu bằng "TLMCDDSG".
// Khối có tiến trình chơi mang thêm "DDSG" ở vị trí 0x20.
static int save_state(const BYTE *b, DWORD n){
    if(!b || !n) return SV_EMPTY;
    BOOL same=TRUE; for(DWORD i=1;i<n && same;i++) same=b[i]==b[0];
    if(same) return SV_EMPTY;
    if(n!=SAVESIZE) return SV_BAD;
    BOOL sign=FALSE;
    for(DWORD i=0;i<n;i+=SAVEBLOCK) if(!memcmp(b+i, "TLMCDDSG", 8)){ sign=TRUE; if(!memcmp(b+i+0x20, "DDSG", 4)) return SV_OK; }
    return sign?SV_EMPTY:SV_BAD;
}

// Đọc .sav hoặc .dsv về đúng 256 KB. Trả về NULL nếu không phải save có tiến trình của game này.
static BYTE *load_foreign(const wchar_t *src){
    DWORD n; BYTE *b=readall(src, 16*1024*1024, &n); if(!b) return NULL;
    static const char mark[]="|<--Snip above here to create a raw sav"; DWORD len=n; // phần đuôi của DeSmuME
    if(n>400) for(DWORD i=n-400;i+sizeof mark-1<=n;i++) if(!memcmp(b+i, mark, sizeof mark-1)){ len=i; break; }
    for(DWORD i=SAVESIZE;i<len;i++) if(b[i]!=0xFF && b[i]!=0){ free(b); return NULL; } // phần dư phải trống
    BYTE *o=malloc(SAVESIZE); if(o){ memset(o, 0xFF, SAVESIZE); memcpy(o, b, len<SAVESIZE?len:SAVESIZE); }
    free(b); if(o && save_state(o, SAVESIZE)!=SV_OK){ free(o); o=NULL; }
    return o;
}

static void save_path(const wchar_t *rom, wchar_t *p){ wchar_t st[MAXP], d[MAXP]; join(d, root, L"Save"); CreateDirectoryW(d, NULL); stem_of(rom, st); join(p, d, st); wcscat(p, L".sav"); }
static BOOL backup_dir(wchar_t *d){ join(d, root, L"Save\\Sao luu"); CreateDirectoryW(d, NULL); DWORD a=GetFileAttributesW(d); return a!=INVALID_FILE_ATTRIBUTES && (a&FILE_ATTRIBUTE_DIRECTORY); }

// ---------- sao lưu ----------
#define KEEP 10      // số bản gần nhất luôn giữ
#define KEEP_DAYS 14 // cộng thêm bản cuối của mỗi ngày, trong 14 ngày chơi gần nhất
enum { BK_FAIL, BK_NONE, BK_OK };
typedef wchar_t fname[MAX_PATH];
static int name_cmp(const void *a, const void *b){ return wcscmp(a, b); }
// Tên dạng 20261227-101500_... là bản tự sao lưu. Các bản giữ riêng (truoc-cheat_...) không bị dọn.
static BOOL is_auto(const wchar_t *s){ if(wcslen(s)<17 || s[8]!=L'-' || s[15]!=L'_') return FALSE; for(int i=0;i<15;i++) if(i!=8 && (s[i]<L'0' || s[i]>L'9')) return FALSE; return TRUE; }

// Danh sách bản tự sao lưu, cũ trước mới sau. Tên bắt đầu bằng ngày giờ nên xếp theo tên là đủ.
static fname *backup_list(const wchar_t *d, int *cnt){
    wchar_t q[MAXP]; join(q, d, L"*.sav"); int c=0, cap=0; fname *v=NULL; WIN32_FIND_DATAW fd; HANDLE h=FindFirstFileW(q, &fd);
    if(h!=INVALID_HANDLE_VALUE){
        do{ if((fd.dwFileAttributes&FILE_ATTRIBUTE_DIRECTORY) || !is_auto(fd.cFileName)) continue; if(c==cap){ cap=cap?cap*2:64; fname *w=realloc(v, cap*sizeof *v); if(!w) break; v=w; } wcscpy(v[c++], fd.cFileName); }while(FindNextFileW(h, &fd));
        FindClose(h);
    }
    if(c) qsort(v, c, sizeof *v, name_cmp);
    *cnt=c; return v;
}
static void backup_prune(const wchar_t *d){
    int c; fname *v=backup_list(d, &c); wchar_t p[MAXP], day[9]=L""; int days=0;
    for(int i=c-1;i>=0;i--){ BOOL last=wcsncmp(v[i], day, 8)!=0; if(last){ wcsncpy(day, v[i], 8); day[8]=0; days++; } if(c-1-i<KEEP || (last && days<=KEEP_DAYS)) continue; join(p, d, v[i]); DeleteFileW(p); }
    free(v);
}
// Ghi một bản vào "Sao luu" với tên <prefix><ngày giờ>_<tên game>.sav. Trùng giây thì lùi sang giây sau.
static BOOL backup_put(const wchar_t *prefix, const wchar_t *rom, const BYTE *a, DWORD n){
    wchar_t d[MAXP], st[MAXP], f[MAXP], p[MAXP]; if(!backup_dir(d)) return FALSE;
    stem_of(rom, st); SYSTEMTIME t; FILETIME ft; ULARGE_INTEGER u; GetLocalTime(&t); SystemTimeToFileTime(&t, &ft); u.LowPart=ft.dwLowDateTime; u.HighPart=ft.dwHighDateTime;
    for(int k=0;k<30;k++, u.QuadPart+=10000000){
        ft.dwLowDateTime=u.LowPart; ft.dwHighDateTime=u.HighPart; FileTimeToSystemTime(&ft, &t);
        _snwprintf(f, MAXP-1, L"%ls%04d%02d%02d-%02d%02d%02d_%ls.sav", prefix, t.wYear, t.wMonth, t.wDay, t.wHour, t.wMinute, t.wSecond, st); f[MAXP-1]=0; join(p, d, f);
        if(!isfile(p)) return write_atomic(p, a, n, FALSE);
    }
    return FALSE;
}
// Lưu một bản nếu save có tiến trình và khác bản gần nhất. Save trống hoặc hỏng không được đẩy bản tốt ra khỏi danh sách.
static int backup(const wchar_t *rom){
    wchar_t sv[MAXP+8], d[MAXP], p[MAXP]; save_path(rom, sv); DWORD n, m; if(!isfile(sv)) return BK_NONE;
    BYTE *a=readall(sv, 16*1024*1024, &n); if(!a) return BK_FAIL;
    if(save_state(a, n)!=SV_OK){ free(a); return BK_NONE; }
    int c, r=BK_FAIL;
    if(backup_dir(d)){
        fname *v=backup_list(d, &c); BOOL same=FALSE; if(c){ join(p, d, v[c-1]); BYTE *b=readall(p, 16*1024*1024, &m); same=b && m==n && !memcmp(a, b, n); free(b); }
        free(v); if(same) r=BK_OK; else if(backup_put(L"", rom, a, n)){ r=BK_OK; backup_prune(d); }
    }
    free(a); return r;
}
// Giữ riêng save hiện tại trước một thao tác có thể làm mất nó. Trả về FALSE nếu không giữ được.
static BOOL backup_before(const wchar_t *prefix, const wchar_t *rom){
    wchar_t sv[MAXP+8]; save_path(rom, sv); if(!isfile(sv)) return TRUE;
    DWORD n; BYTE *a=readall(sv, 16*1024*1024, &n); if(!a) return FALSE;
    BOOL ok=!n || backup_put(prefix, rom, a, n); free(a); return ok;
}
// Thay save đang dùng bằng một bản sao lưu. Không động vào save nếu bản sao lưu hỏng hoặc không giữ lại được save hiện tại.
enum { RS_OK, RS_BADFILE, RS_NOBACKUP, RS_WRITE, RS_RUNNING };
static int restore_file(const wchar_t *rom, const wchar_t *file){
    if(game_running()) return RS_RUNNING;
    wchar_t d[MAXP], p[MAXP], sv[MAXP+8]; join(d, root, L"Save\\Sao luu"); join(p, d, file); DWORD n; BYTE *b=readall(p, 16*1024*1024, &n);
    if(save_state(b, b?n:0)!=SV_OK){ free(b); return RS_BADFILE; }
    if(!backup_before(L"truoc-khoi-phuc_", rom)){ free(b); return RS_NOBACKUP; }
    save_path(rom, sv); BOOL ok=write_atomic(sv, b, n, TRUE); free(b); return ok?RS_OK:RS_WRITE;
}

// ---------- chuẩn bị save trước khi vào game ----------
// Tìm save mới nhất có tiến trình của đúng game này. *junk=TRUE nếu người chơi đặt save lạ cạnh launcher.
static BYTE *best_save(const wchar_t *dst, wchar_t *best, BOOL *junk){
    static const wchar_t *const W[3][2]={{L"Save", L"*.sav"}, {L"", L"*.sav"}, {L"", L"*.dsv"}}; BYTE *r=NULL; ULONGLONG bt=0; *junk=FALSE;
    for(int k=0;k<3;k++){
        wchar_t d[MAXP], q[MAXP], p[MAXP]; if(W[k][0][0]) join(d, root, W[k][0]); else wcscpy(d, root);
        join(q, d, W[k][1]); WIN32_FIND_DATAW fd; HANDLE h=FindFirstFileW(q, &fd); if(h==INVALID_HANDLE_VALUE) continue;
        do{
            if(fd.dwFileAttributes&FILE_ATTRIBUTE_DIRECTORY) continue;
            join(p, d, fd.cFileName); if(!_wcsicmp(p, dst)) continue;
            BYTE *b=load_foreign(p); if(!b){ if(k) *junk=TRUE; continue; }
            ULONGLONG t=((ULONGLONG)fd.ftLastWriteTime.dwHighDateTime<<32)|fd.ftLastWriteTime.dwLowDateTime;
            if(!r || t>bt){ free(r); r=b; bt=t; wcscpy(best, p); } else free(b);
        }while(FindNextFileW(h, &fd));
        FindClose(h);
    }
    return r;
}
// Trả về FALSE nếu nên dừng, chưa mở game.
static BOOL ensure_save(const wchar_t *rom){
    wchar_t dst[MAXP+8], best[MAXP]; save_path(rom, dst);
    if(isfile(dst)){
        DWORD n; BYTE *a=readall(dst, 16*1024*1024, &n); if(!a){ msg(MB_ICONERROR, L"Không đọc được file save:\n%ls\n\nHãy đóng chương trình đang dùng file này rồi thử lại.", base(dst)); return FALSE; }
        int s=save_state(a, n); free(a);
        if(s==SV_BAD) return msg(MB_YESNO|MB_ICONWARNING|MB_DEFBUTTON2, L"File save có vẻ đã hỏng:\n%ls\n\nNên chọn Không, rồi vào \"Save và sao lưu\" để khôi phục bản gần nhất.\n\nVẫn vào game?", base(dst))==IDYES && backup_before(L"hong_", rom);
        return TRUE;
    }
    BOOL junk; BYTE *b=best_save(dst, best, &junk); BOOL go=TRUE;
    if(b){
        if(msg(MB_YESNO|MB_ICONQUESTION, L"Tìm thấy save cũ:\n%ls\n\nChơi tiếp từ save này? File cũ vẫn được giữ nguyên.", base(best))==IDYES && !write_atomic(dst, b, SAVESIZE, FALSE))
            go=msg(MB_YESNO|MB_ICONWARNING|MB_DEFBUTTON2, L"Không chép được file save.\n\nVẫn vào game và chơi từ đầu?")==IDYES;
        free(b);
    } else if(junk) msg(MB_ICONINFORMATION, L"File save đặt cạnh launcher không phải save của game này, hoặc chưa có tiến trình nào, nên không dùng được.\n\nGame sẽ bắt đầu từ đầu.");
    return go;
}
