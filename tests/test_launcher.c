// Kiểm thử lõi launcher trên Windows thật (GitHub Actions) hoặc Wine, bằng dữ liệu giả sinh trong run_tests.py.
// Dùng: test_launcher.exe <thư mục dữ liệu>. In một dòng PASS/FAIL cho mỗi trường hợp.
#define GSDD_TEST
#include "main.c"

static wchar_t fx[MAXP]; static int npass, nfail; static const char *why; static int whyl;
static wchar_t said[8][4096]; static int nsaid, answer; // các hộp thoại launcher đã hiện, và câu trả lời giả lập
static int hook(UINT f, const wchar_t *t){ if(nsaid<8) wcscpy(said[nsaid++], t); return (f&0xF)==MB_YESNO?(answer?IDYES:IDNO):IDOK; }
#define CK(c) do{ if(!(c)){ why=#c; whyl=__LINE__; return; } }while(0)
static BOOL heard(const wchar_t *s){ for(int i=0;i<nsaid;i++) if(wcsstr(said[i], s)) return TRUE; return FALSE; }

static void rmtree(const wchar_t *d){
    wchar_t q[MAXP], p[MAXP]; join(q, d, L"*"); WIN32_FIND_DATAW fd; HANDLE h=FindFirstFileW(q, &fd); if(h!=INVALID_HANDLE_VALUE){
        do{ if(!wcscmp(fd.cFileName, L".") || !wcscmp(fd.cFileName, L"..")) continue; join(p, d, fd.cFileName); SetFileAttributesW(p, FILE_ATTRIBUTE_NORMAL); if(fd.dwFileAttributes&FILE_ATTRIBUTE_DIRECTORY) rmtree(p); else DeleteFileW(p); }while(FindNextFileW(h, &fd));
        FindClose(h); }
    RemoveDirectoryW(d);
}
static wchar_t *at(const wchar_t *n){ static wchar_t b[8][MAXP]; static int k; wchar_t *p=b[k++&7]; join(p, root, n); return p; }
static BOOL put(const wchar_t *f, const wchar_t *as){ wchar_t a[MAXP]; join(a, fx, f); return CopyFileW(a, at(as), FALSE); }
static BOOL text(const wchar_t *as, const char *s){ return write_atomic(at(as), s, (DWORD)strlen(s), TRUE); }
static char *slurp(const wchar_t *n){ DWORD l; char *b=(char*)readall(at(n), 64<<20, &l); if(b) b[l]=0; return b; }
static BOOL same_file(const wchar_t *n, const wchar_t *f){ wchar_t a[MAXP]; join(a, fx, f); DWORD x, y; BYTE *p=readall(at(n), 64<<20, &x), *q=readall(a, 64<<20, &y); BOOL r=p && q && x==y && !memcmp(p, q, x); free(p); free(q); return r; }
static void age(const wchar_t *n, int days){ HANDLE h=CreateFileW(at(n), FILE_WRITE_ATTRIBUTES, 7, NULL, OPEN_EXISTING, 0, NULL); FILETIME f; GetSystemTimeAsFileTime(&f); ULARGE_INTEGER u={{f.dwLowDateTime, f.dwHighDateTime}}; u.QuadPart-=864000000000ull*days; f.dwLowDateTime=u.LowPart; f.dwHighDateTime=u.HighPart; SetFileTime(h, NULL, NULL, &f); CloseHandle(h); }
static void fresh(void){ // thư mục có dấu tiếng Việt và khoảng trắng, giống máy người chơi
    rmtree(root); CreateDirectoryW(root, NULL); CreateDirectoryW(at(L"melonDS"), NULL); CreateDirectoryW(at(L"melonDS\\portable"), NULL); CreateDirectoryW(at(L"Save"), NULL);
    text(L"melonDS\\melonDS.exe", "gia lap"); nsaid=0; answer=1; test_free=0; memset(&job, 0, sizeof job);
}
static BYTE *mksave(int state, BYTE seed){ // 0: trống, 1: đã khởi tạo, chưa chơi, 2: có tiến trình
    BYTE *b=malloc(SAVESIZE); memset(b, 0xFF, SAVESIZE); if(state) for(int i=0;i<SAVESIZE;i+=SAVEBLOCK) memcpy(b+i, "TLMCDDSG", 8);
    if(state==2){ memcpy(b+0x20, "DDSG", 4); b[0x100]=seed; } return b;
}
static void savefile(const wchar_t *n, int state, BYTE seed){ BYTE *b=mksave(state, seed); write_atomic(at(n), b, SAVESIZE, TRUE); free(b); }
static int seed_of(const wchar_t *n){ DWORD l; BYTE *b=readall(at(n), 1<<20, &l); int r=b && l==SAVESIZE?b[0x100]:-1; free(b); return r; }
static int count(const wchar_t *pat){ wchar_t q[MAXP]; join(q, root, pat); WIN32_FIND_DATAW fd; int n=0; HANDLE h=FindFirstFileW(q, &fd); if(h==INVALID_HANDLE_VALUE) return 0; do n+=!(fd.dwFileAttributes&FILE_ATTRIBUTE_DIRECTORY); while(FindNextFileW(h, &fd)); FindClose(h); return n; }

#define P108 L"GSDD_VietHoa_v1.0.8.xdelta"
#define OUT108 L"GSDD_VietHoa_v1.0.8.nds"
#define SAV L"Save\\GSDD_VietHoa_v1.0.8.sav"
static wchar_t rom[MAXP]; // file game đang dùng trong các bài thử save

// ---------- bản dịch và ROM ----------
static void t_version_order(void){
    fresh(); put(L"ok.xdelta", L"GSDD_VietHoa_v1.0.9.xdelta"); put(L"ok.xdelta", L"GSDD_VietHoa_v1.0.10.xdelta"); put(L"ok.xdelta", L"khac.xdelta"); age(L"GSDD_VietHoa_v1.0.10.xdelta", 30);
    wchar_t p[MAXP]; CK(pick_patch(p)); CK(!wcscmp(base(p), L"GSDD_VietHoa_v1.0.10.xdelta"));
    CK(cmp_version(L"a_v1.0.8", L"a_v1.0.8.xdelta")==0); CK(cmp_version(L"a_v2", L"a_v1.9.9")>0); CK(cmp_version(L"a", L"a_v0")<0);
}
static void t_patch_ok(void){ fresh(); put(L"ok.xdelta", P108); put(L"goc.nds", L"Golden Sun gốc.nds"); wchar_t r[MAXP]; CK(find_game(r)); CK(!nsaid); CK(!wcscmp(base(r), OUT108)); CK(same_file(OUT108, L"viethoa.nds")); CK(job.input==1); CK(same_file(L"Golden Sun gốc.nds", L"goc.nds")); CK(!count(L"*.tmp")); CK(count(L"melonDS\\portable\\game.ok")==1); }
static void t_patch_plain(void){ fresh(); put(L"khong-nen.xdelta", L"GSDD_VietHoa_v1.0.7.xdelta"); put(L"goc.nds", L"goc.nds"); wchar_t r[MAXP]; CK(find_game(r)); CK(same_file(L"GSDD_VietHoa_v1.0.7.nds", L"viethoa.nds")); }
static void t_patch_corrupt(void){ fresh(); put(L"hong.xdelta", P108); put(L"goc.nds", L"goc.nds"); wchar_t r[MAXP]; CK(!find_game(r)); CK(heard(L"bị hỏng hoặc tải thiếu")); CK(!count(L"GSDD*.nds")); }
static void t_patch_truncated(void){ fresh(); put(L"cut.xdelta", P108); put(L"goc.nds", L"goc.nds"); wchar_t r[MAXP]; CK(!find_game(r)); CK(heard(L"bị hỏng hoặc tải thiếu")); }
static void t_patch_unknown_corrupt(void){ fresh(); put(L"hong.xdelta", L"GSDD_VietHoa_v9.9.9.xdelta"); put(L"goc.nds", L"goc.nds"); wchar_t r[MAXP]; CK(!find_game(r)); CK(nsaid==1); CK(!count(L"GSDD*.nds")); CK(!count(L"*.tmp")); }
static void t_patch_newer(void){ fresh(); put(L"moi.xdelta", L"GSDD_VietHoa_v9.9.9.xdelta"); put(L"goc.nds", L"goc.nds"); wchar_t r[MAXP]; CK(find_game(r)); CK(!wcscmp(base(r), L"GSDD_VietHoa_v9.9.9.nds")); CK(same_file(L"GSDD_VietHoa_v9.9.9.nds", L"moi.nds")); }
static void t_wrong_region(void){ fresh(); put(L"ok.xdelta", P108); put(L"chauau.nds", L"goc.nds"); wchar_t r[MAXP]; CK(!find_game(r)); CK(heard(L"bản châu Âu")); }
static void t_bad_dump(void){ fresh(); put(L"ok.xdelta", P108); put(L"chep-loi.nds", L"goc.nds"); wchar_t r[MAXP]; CK(!find_game(r)); CK(heard(L"sao chép thiếu")); CK(!count(L"GSDD*.nds")); }
static void t_not_game(void){ fresh(); put(L"ok.xdelta", P108); put(L"rac.nds", L"goc.nds"); wchar_t r[MAXP]; CK(!find_game(r)); CK(heard(L"không phải Golden Sun")); }
static void t_no_rom(void){ fresh(); put(L"ok.xdelta", P108); wchar_t r[MAXP]; CK(!find_game(r)); CK(heard(L"Chưa thấy file game")); }
static void t_picks_right_rom(void){ fresh(); put(L"ok.xdelta", P108); put(L"chauau.nds", L"a.nds"); put(L"rac.nds", L"b.nds"); put(L"goc.nds", L"c.nds"); wchar_t r[MAXP]; CK(find_game(r)); CK(same_file(OUT108, L"viethoa.nds")); }
static void t_zip_deflate(void){ fresh(); put(L"ok.xdelta", P108); put(L"goc.zip", L"trò chơi.zip"); wchar_t r[MAXP]; CK(find_game(r)); CK(same_file(OUT108, L"viethoa.nds")); CK(!count(L"*.tmp")); CK(same_file(L"trò chơi.zip", L"goc.zip")); }
static void t_zip_store(void){ fresh(); put(L"ok.xdelta", P108); put(L"goc-store.zip", L"goc.zip"); wchar_t r[MAXP]; CK(find_game(r)); CK(same_file(OUT108, L"viethoa.nds")); }
static void t_zip_corrupt(void){ fresh(); put(L"ok.xdelta", P108); put(L"goc-hong.zip", L"goc.zip"); wchar_t r[MAXP]; CK(!find_game(r)); CK(nsaid==1); CK(heard(L"zip bị hỏng")); CK(!count(L"*.tmp")); CK(!count(L"*.nds")); }
static void t_zip_truncated(void){ fresh(); put(L"ok.xdelta", P108); put(L"goc-cut.zip", L"goc.zip"); wchar_t r[MAXP]; CK(!find_game(r)); CK(nsaid==1); CK(heard(L"zip bị hỏng")); CK(!count(L"*.tmp")); }
static void t_zip_norom(void){ fresh(); put(L"ok.xdelta", P108); put(L"khong-rom.zip", L"tailieu.zip"); wchar_t r[MAXP]; CK(!find_game(r)); CK(heard(L"Chưa thấy file game")); }
static void t_no_space(void){ fresh(); put(L"ok.xdelta", P108); put(L"goc.nds", L"goc.nds"); test_free=1<<20; wchar_t r[MAXP]; CK(!find_game(r)); CK(heard(L"không đủ chỗ trống")); CK(!count(L"*.tmp")); CK(!count(L"GSDD*.nds")); }
static void t_output_tampered(void){
    fresh(); put(L"ok.xdelta", P108); put(L"goc.nds", L"goc.nds"); wchar_t r[MAXP]; CK(find_game(r));
    put(L"rac.nds", OUT108); CK(find_game(r)); CK(same_file(OUT108, L"viethoa.nds")); // tự tạo lại
    put(L"rac.nds", OUT108); DeleteFileW(at(L"goc.nds")); CK(!find_game(r)); CK(heard(L"bị thay đổi hoặc hỏng"));
}
static void t_output_reused(void){ fresh(); put(L"ok.xdelta", P108); put(L"viethoa.nds", OUT108); wchar_t r[MAXP]; CK(find_game(r)); CK(!nsaid); CK(count(L"melonDS\\portable\\game.ok")==1); memset(&job, 0, sizeof job); CK(find_game(r)); CK(!job.out256[0]); } // lần hai không phải băm lại
static void t_missing_patch(void){ fresh(); wchar_t r[MAXP]; CK(!find_game(r)); CK(heard(L"Thiếu file bản dịch")); }
static void t_leftovers(void){ fresh(); text(L"~rom_tam.tmp", "x"); text(L"GSDD_VietHoa_v1.0.8.tmp", "x"); text(L"cua nguoi choi.tmp", "x"); clean_temp(); CK(count(L"*.tmp")==1); }

// ---------- save ----------
static void t_save_states(void){
    BYTE *b=mksave(0, 0); CK(save_state(b, SAVESIZE)==SV_EMPTY); free(b); b=mksave(1, 0); CK(save_state(b, SAVESIZE)==SV_EMPTY); free(b); b=mksave(2, 1); CK(save_state(b, SAVESIZE)==SV_OK); CK(save_state(b, SAVESIZE-1)==SV_BAD);
    memset(b, 7, 64); for(int i=0;i<SAVESIZE;i+=SAVEBLOCK) b[i]=9; CK(save_state(b, SAVESIZE)==SV_BAD); free(b); CK(save_state(NULL, 0)==SV_EMPTY);
}
static void t_atomic_keeps_old(void){
    fresh(); text(L"a.txt", "cu"); HANDLE h=CreateFileW(at(L"a.txt"), GENERIC_READ, FILE_SHARE_READ, NULL, OPEN_EXISTING, 0, NULL); // file đang bị giữ: không thay được
    BOOL ok=write_atomic(at(L"a.txt"), "moi", 3, TRUE); CloseHandle(h); char *s=slurp(L"a.txt"); CK(!ok); CK(s && !strcmp(s, "cu")); free(s); CK(!count(L"*.moi"));
    CK(write_atomic(at(L"a.txt"), "moi", 3, TRUE)); s=slurp(L"a.txt"); CK(!strcmp(s, "moi")); free(s); CK(!write_atomic(at(L"a.txt"), "x", 1, FALSE)); s=slurp(L"a.txt"); CK(!strcmp(s, "moi")); free(s);
}
static void t_upgrade_save(void){ fresh(); savefile(L"Save\\GSDD_VietHoa_v1.0.7.sav", 2, 42); savefile(L"Save\\GSDD_VietHoa_v1.0.6.sav", 1, 0); age(L"Save\\GSDD_VietHoa_v1.0.7.sav", 3); CK(ensure_save(rom)); CK(heard(L"GSDD_VietHoa_v1.0.7.sav")); CK(seed_of(SAV)==42); CK(seed_of(L"Save\\GSDD_VietHoa_v1.0.7.sav")==42); } // bỏ qua save mới hơn nhưng chưa có tiến trình
static void t_decline_save(void){ fresh(); savefile(L"Save\\cu.sav", 2, 5); answer=0; CK(ensure_save(rom)); CK(!isfile(at(SAV))); CK(seed_of(L"Save\\cu.sav")==5); }
static void t_import_dsv(void){ fresh(); put(L"desmume.dsv", L"Golden Sun.dsv"); CK(ensure_save(rom)); CK(seed_of(SAV)==77); CK(save_state(NULL, 0)==SV_EMPTY); }
static void t_import_junk(void){ fresh(); put(L"rac.nds", L"game khac.sav"); CK(ensure_save(rom)); CK(heard(L"không phải save của game này")); CK(!isfile(at(SAV))); }
static void t_never_overwrite_save(void){ fresh(); savefile(SAV, 2, 1); savefile(L"moi.sav", 2, 2); CK(ensure_save(rom)); CK(!nsaid); CK(seed_of(SAV)==1); }
static void t_corrupt_save_warns(void){ fresh(); text(SAV, "hong roi"); answer=0; CK(!ensure_save(rom)); CK(heard(L"có vẻ đã hỏng")); answer=1; CK(ensure_save(rom)); CK(count(L"Save\\Sao luu\\hong_*.sav")==1); }
static void t_backup_dedupe(void){ fresh(); savefile(SAV, 2, 1); CK(backup(rom)==BK_OK); CK(backup(rom)==BK_OK); CK(count(L"Save\\Sao luu\\*.sav")==1); savefile(SAV, 2, 2); CK(backup(rom)==BK_OK); CK(count(L"Save\\Sao luu\\*.sav")==2); }
static void t_backup_skips_blank(void){ fresh(); savefile(SAV, 1, 0); CK(backup(rom)==BK_NONE); savefile(SAV, 0, 0); CK(backup(rom)==BK_NONE); text(SAV, "hong"); CK(backup(rom)==BK_BAD); CK(!count(L"Save\\Sao luu\\*.sav")); }
static wchar_t *bkp(const wchar_t *f){ static wchar_t b[MAXP]; join(b, L"Save\\Sao luu", f); return b; }
static BOOL kept(int seed){ wchar_t d[MAXP]; join(d, root, L"Save\\Sao luu"); int c; fname *v=backup_list(d, &c); BOOL r=FALSE; for(int i=0;i<c;i++) r|=seed_of(bkp(v[i]))==seed; free(v); return r; }
static void t_backup_clock_back(void){ // đồng hồ máy chạy lùi: có sẵn bản mang ngày tương lai, bản mới vẫn phải được giữ
    fresh(); wchar_t n[128]; CreateDirectoryW(at(L"Save\\Sao luu"), NULL);
    for(int d=1;d<=25;d++){ _snwprintf(n, 127, L"Save\\Sao luu\\209901%02d-000000_x.sav", d); savefile(n, 2, (BYTE)d); }
    for(int s=101;s<=108;s++){ savefile(SAV, 2, (BYTE)s); CK(backup(rom)==BK_OK); CK(kept(s)); }
    for(int s=101;s<=108;s++) CK(kept(s));
    CK(count(L"Save\\Sao luu\\lech-gio_2099*.sav")==25); CK(!count(L"Save\\Sao luu\\2099*.sav")); // giữ riêng, không mất
}
static void t_backup_clock_hour(void){ // lệch vài giờ (đổi múi giờ): bản mới xếp ngay sau bản cũ; tên có ngày vô lý bị bỏ qua
    fresh(); CreateDirectoryW(at(L"Save\\Sao luu"), NULL); SYSTEMTIME t; FILETIME f; ULARGE_INTEGER u; GetLocalTime(&t); SystemTimeToFileTime(&t, &f); u.LowPart=f.dwLowDateTime; u.HighPart=f.dwHighDateTime; wchar_t n[128];
    for(int i=0;i<30;i++){ u.QuadPart+=2400000000ull; f.dwLowDateTime=u.LowPart; f.dwHighDateTime=u.HighPart; FileTimeToSystemTime(&f, &t); _snwprintf(n, 127, L"Save\\Sao luu\\%04d%02d%02d-%02d%02d%02d_x.sav", t.wYear, t.wMonth, t.wDay, t.wHour, t.wMinute, t.wSecond); savefile(n, 2, (BYTE)(i+1)); }
    savefile(L"Save\\Sao luu\\20269999-999999_x.sav", 2, 99);
    for(int s=101;s<=108;s++){ savefile(SAV, 2, (BYTE)s); CK(backup(rom)==BK_OK); } for(int s=101;s<=108;s++) CK(kept(s));
    CK(seed_of(L"Save\\Sao luu\\20269999-999999_x.sav")==99);
}
static void t_backup_same_second(void){ fresh(); for(int s=1;s<=9;s++){ savefile(SAV, 2, (BYTE)s); CK(backup(rom)==BK_OK); } for(int s=1;s<=9;s++) CK(kept(s)); }
static void t_quickload_needs_backup(void){
    fresh(); CK(keep_before_load(rom)); savefile(SAV, 2, 1); CK(keep_before_load(rom)); CK(kept(1));
    text(SAV, "hong"); CK(keep_before_load(rom)); CK(count(L"Save\\Sao luu\\hong_*.sav")==1);
    fresh(); savefile(SAV, 2, 1); text(L"Save\\Sao luu", "khong phai thu muc"); CK(!keep_before_load(rom)); text(SAV, "hong"); CK(!keep_before_load(rom));
}
static void t_offer_old_save_again(void){ // lỡ bấm Không, game tạo save trống, lần sau vẫn phải hỏi lại
    fresh(); savefile(L"Save\\GSDD_VietHoa_v1.0.7.sav", 2, 42); answer=0; CK(ensure_save(rom)); savefile(SAV, 1, 0);
    nsaid=0; answer=1; CK(ensure_save(rom)); CK(heard(L"GSDD_VietHoa_v1.0.7.sav")); CK(seed_of(SAV)==42); CK(count(L"Save\\Sao luu\\truoc-nhap_*.sav")==1);
    nsaid=0; CK(ensure_save(rom)); CK(!nsaid); // đã có tiến trình thì không hỏi nữa
}
static void t_readonly_save(void){ fresh(); savefile(SAV, 2, 1); SetFileAttributesW(at(SAV), FILE_ATTRIBUTE_READONLY); CK(ensure_save(rom)); CK(!(GetFileAttributesW(at(SAV))&FILE_ATTRIBUTE_READONLY)); CK(seed_of(SAV)==1); }
static void t_locked_save(void){
    fresh(); savefile(SAV, 2, 1); HANDLE h=CreateFileW(at(SAV), GENERIC_READ, FILE_SHARE_READ, NULL, OPEN_EXISTING, 0, NULL); BOOL r=ensure_save(rom); CloseHandle(h); CK(!r); CK(heard(L"không lưu được")); CK(seed_of(SAV)==1);
    fresh(); text(SAV, "hong"); text(L"Save\\Sao luu", "khong phai thu muc"); CK(!ensure_save(rom)); CK(heard(L"Chưa giữ lại được"));
}
static void t_patch_fuzz(void){ // patch hỏng ở phiên bản launcher chưa biết: phải báo lỗi, không được văng
    static const wchar_t *const N[]={L"vang1.xdelta", L"vang2.xdelta", L"vang3.xdelta", L"vang4.xdelta"}; wchar_t r[MAXP];
    for(int i=0;i<4;i++){ fresh(); put(N[i], L"GSDD_VietHoa_v9.9.9.xdelta"); put(L"goc.nds", L"goc.nds"); CK(!find_game(r)); CK(nsaid==1); CK(!count(L"*.tmp")); }
    wchar_t f[MAXP]; join(f, fx, L"moi.xdelta"); DWORD n; BYTE *b=readall(f, 64<<20, &n); CK(b);
    fresh(); put(L"goc.nds", L"goc.nds"); int ok=0;
    for(int i=0;i<300;i+=3){ b[i]^=0x41; write_atomic(at(L"GSDD_VietHoa_v9.9.9.xdelta"), b, n, TRUE); b[i]^=0x41; ok+=find_game(r); DeleteFileW(at(L"GSDD_VietHoa_v9.9.9.nds")); }
    free(b); CK(ok<100); CK(!count(L"*.tmp"));
}
static void t_zip_not_blocking(void){ fresh(); put(L"ok.xdelta", P108); put(L"goc-hong.zip", L"a.zip"); put(L"goc.zip", L"b.zip"); wchar_t r[MAXP]; CK(find_game(r)); CK(!nsaid); CK(same_file(OUT108, L"viethoa.nds")); }
static DWORD WINAPI let_go(LPVOID h){ Sleep(350); CloseHandle((HANDLE)h); return 0; }
static void t_atomic_waits_for_lock(void){ // file bị giữ trong chốc lát rồi thả
    fresh(); text(L"a.txt", "cu"); HANDLE h=CreateFileW(at(L"a.txt"), GENERIC_READ, FILE_SHARE_READ, NULL, OPEN_EXISTING, 0, NULL), t=CreateThread(NULL, 0, let_go, h, 0, NULL);
    BOOL ok=write_atomic(at(L"a.txt"), "moi", 3, TRUE); WaitForSingleObject(t, INFINITE); CloseHandle(t); char *s=slurp(L"a.txt"); CK(ok); CK(s && !strcmp(s, "moi")); free(s);
}
static void t_backup_rotation(void){
    fresh(); wchar_t n[128]; CreateDirectoryW(at(L"Save\\Sao luu"), NULL); savefile(L"Save\\Sao luu\\truoc-cheat_20200101-000000_x.sav", 2, 9);
    for(int d=1;d<=20;d++) for(int h=1;h<=2;h++){ _snwprintf(n, 127, L"Save\\Sao luu\\202501%02d-%02d0000_x.sav", d, h); savefile(n, 2, d); }
    savefile(SAV, 2, 200); CK(backup(rom)==BK_OK); // còn: 10 bản gần nhất, cộng bản cuối mỗi ngày trong 14 ngày
    CK(count(L"Save\\Sao luu\\truoc-cheat_*.sav")==1); CK(isfile(at(L"Save\\Sao luu\\20250120-010000_x.sav"))); CK(isfile(at(L"Save\\Sao luu\\20250110-020000_x.sav"))); CK(!isfile(at(L"Save\\Sao luu\\20250110-010000_x.sav"))); CK(!isfile(at(L"Save\\Sao luu\\20250105-020000_x.sav")));
    CK(count(L"Save\\Sao luu\\2*.sav")==18); // hôm nay + 13 ngày trước đó
}
static void t_restore_ok(void){ fresh(); savefile(SAV, 2, 1); backup(rom); wchar_t d[MAXP]; join(d, root, L"Save\\Sao luu"); int c; fname *v=backup_list(d, &c); CK(c==1); savefile(SAV, 2, 2); CK(restore_file(rom, v[0])==RS_OK); free(v); CK(seed_of(SAV)==1); CK(count(L"Save\\Sao luu\\truoc-khoi-phuc_*.sav")==1); }
static void t_restore_bad_file(void){ fresh(); savefile(SAV, 2, 1); CreateDirectoryW(at(L"Save\\Sao luu"), NULL); text(L"Save\\Sao luu\\20250101-000000_x.sav", "hong"); CK(restore_file(rom, L"20250101-000000_x.sav")==RS_BADFILE); CK(seed_of(SAV)==1); }
static void t_restore_needs_backup(void){ // không giữ lại được save hiện tại thì không được ghi đè
    fresh(); savefile(SAV, 2, 1); CreateDirectoryW(at(L"Save\\Sao luu"), NULL); savefile(L"Save\\Sao luu\\20250101-000000_x.sav", 2, 3);
    HANDLE h=CreateFileW(at(SAV), GENERIC_READ|GENERIC_WRITE, 0, NULL, OPEN_EXISTING, 0, NULL); int r=restore_file(rom, L"20250101-000000_x.sav"); CloseHandle(h); CK(r==RS_NOBACKUP); CK(seed_of(SAV)==1);
}
static void t_backup_dir_blocked(void){ fresh(); savefile(SAV, 2, 1); text(L"Save\\Sao luu", "la file, khong phai thu muc"); CK(backup(rom)==BK_FAIL); CK(!backup_before(L"truoc-cheat_", rom)); CK(seed_of(SAV)==1); }
static void t_restore_while_running(void){ // giữ exe như khi Windows đang chạy nó
    fresh(); savefile(SAV, 2, 1); CreateDirectoryW(at(L"Save\\Sao luu"), NULL); savefile(L"Save\\Sao luu\\20250101-000000_x.sav", 2, 3); CK(!game_running());
    HANDLE h=CreateFileW(at(L"melonDS\\melonDS.exe"), GENERIC_READ, FILE_SHARE_READ, NULL, OPEN_EXISTING, 0, NULL); int r=restore_file(rom, L"20250101-000000_x.sav"); CloseHandle(h); CK(r==RS_RUNNING); CK(seed_of(SAV)==1);
}

// ---------- cài đặt và cheat ----------
static void t_config_new(void){ fresh(); CK(ensure_config()); char *t=slurp(L"melonDS\\portable\\melonDS.toml"); CK(t); CK(strstr(t, "ScreenGap = 90")); CK(strstr(t, "ScaleFactor = 3")); CK(!strstr(t, "EnableCheats = true")); CK(strstr(t, "Thử nghiệm")); CK(strstr(t, "Geometry = ")); free(t); CK(!cheats_active(rom)); }
static void t_config_keeps(void){ fresh(); CK(ensure_config()); char *t=slurp(L"melonDS\\portable\\melonDS.toml"); char *b=calloc(1, strlen(t)+400); strcpy(b, t); free(t); setline(b, strlen(b)+300, "ScaleFactor", "2"); strcat(b, "\n[CuaToi]\nTuyChon = 5\n"); text(L"melonDS\\portable\\melonDS.toml", b); free(b); CK(ensure_config()); t=slurp(L"melonDS\\portable\\melonDS.toml"); CK(strstr(t, "ScaleFactor = 2")); CK(strstr(t, "TuyChon = 5")); free(t); }
static void t_config_locked(void){ fresh(); text(L"melonDS\\portable\\melonDS.toml", "[CuaToi]\nTuyChon = 5\n"); HANDLE h=CreateFileW(at(L"melonDS\\portable\\melonDS.toml"), GENERIC_READ|GENERIC_WRITE, 0, NULL, OPEN_EXISTING, 0, NULL); BOOL ok=ensure_config(); CloseHandle(h); CK(!ok); char *t=slurp(L"melonDS\\portable\\melonDS.toml"); CK(strstr(t, "TuyChon = 5")); free(t); }
static void t_cheats(void){
    fresh(); CK(ensure_config()); wchar_t p[MAXP+8]; mch_path(rom, p); BOOL on[NCH]; char *r; memset(on, 0, sizeof on); CK(mch_read(p, &r, on)==0); for(int i=0;i<NCH;i++) CK(!on[i]); free(r);
    const char *own="CAT 0 Ma cua toi\n\nCODE 1 Rieng\n02000000 00000001\n\n"; write_atomic(p, own, (DWORD)strlen(own), TRUE); CK(mch_read(p, &r, on)==1); on[0]=TRUE; CK(mch_write(p, r, on)); free(r); toml_cheats(TRUE);
    memset(on, 0, sizeof on); CK(mch_read(p, &r, on)==1); CK(on[0] && !on[1]); CK(!strncmp(r, own, strlen(own)-1)); free(r); CK(cheats_active(rom)==2); toml_cheats(FALSE); CK(!cheats_active(rom));
}
static void t_cheats_locked(void){ fresh(); wchar_t p[MAXP+8]; mch_path(rom, p); write_atomic(p, "CAT 0 A\n", 8, TRUE); HANDLE h=CreateFileW(p, GENERIC_READ|GENERIC_WRITE, 0, NULL, OPEN_EXISTING, 0, NULL); BOOL on[NCH]; char *r; int k=mch_read(p, &r, on); free(r); CloseHandle(h); CK(k==-1); }

#define T(f) { #f, f }
static const struct { const char *n; void (*f)(void); } ALL[]={
    T(t_version_order), T(t_patch_ok), T(t_patch_plain), T(t_patch_corrupt), T(t_patch_truncated), T(t_patch_unknown_corrupt), T(t_patch_newer), T(t_wrong_region), T(t_bad_dump), T(t_not_game), T(t_no_rom), T(t_picks_right_rom),
    T(t_zip_deflate), T(t_zip_store), T(t_zip_corrupt), T(t_zip_truncated), T(t_zip_norom), T(t_no_space), T(t_output_tampered), T(t_output_reused), T(t_missing_patch), T(t_leftovers),
    T(t_save_states), T(t_atomic_keeps_old), T(t_upgrade_save), T(t_decline_save), T(t_import_dsv), T(t_import_junk), T(t_never_overwrite_save), T(t_corrupt_save_warns), T(t_backup_dedupe), T(t_backup_skips_blank), T(t_backup_rotation), T(t_backup_clock_back), T(t_backup_clock_hour), T(t_backup_same_second), T(t_quickload_needs_backup), T(t_offer_old_save_again), T(t_readonly_save), T(t_locked_save), T(t_patch_fuzz), T(t_zip_not_blocking), T(t_atomic_waits_for_lock),
    T(t_restore_ok), T(t_restore_bad_file), T(t_restore_needs_backup), T(t_backup_dir_blocked), T(t_restore_while_running), T(t_config_new), T(t_config_keeps), T(t_config_locked), T(t_cheats), T(t_cheats_locked),
};
int main(void){
    int ac; wchar_t **av=CommandLineToArgvW(GetCommandLineW(), &ac), cwd[MAXP]; if(ac<2) return 2;
    GetFullPathNameW(av[1], MAXP, fx, NULL); GetFullPathNameW(av[1], MAXP, cwd, NULL); join(root, cwd, L"Thử nghiệm Đường dẫn"); join(rom, root, OUT108); (void)game_loop; (void)launcher; (void)toast;
    msg_hook=hook; xz_crc32_init(); xz_crc64_init(); setvbuf(stdout, NULL, _IONBF, 0);
    for(int i=0;i<(int)(sizeof ALL/sizeof ALL[0]);i++){ why=NULL; ALL[i].f(); if(why){ nfail++; printf("FAIL %s: %s (dong %d)\n", ALL[i].n+2, why, whyl); for(int k=0;k<nsaid;k++){ char u[8192]; WideCharToMultiByte(CP_UTF8, 0, said[k], -1, u, sizeof u, NULL, NULL); printf("     hop thoai: %s\n", u); } } else { npass++; printf("PASS %s\n", ALL[i].n+2); } }
    rmtree(root); printf("%d PASS, %d FAIL\n", npass, nfail); return nfail?1:0;
}
