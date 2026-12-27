// Tìm bản dịch, xác minh file, đọc ROM trong .zip và tạo file game Việt hoá.
#pragma once
#include "release.h" // sinh từ version.json: BASE_*, OUT_SIZE, RELEASES[]
#include "vcdiff.h"

// ---------- số phiên bản ----------
// Lấy các số sau "_v" trong tên file, ví dụ GSDD_VietHoa_v1.0.10 -> {1,0,10,0}. Không có thì toàn -1.
static void parse_version(const wchar_t *name, int v[4]){
    const wchar_t *p=NULL; for(const wchar_t *q=name; (q=wcsstr(q, L"_v")); q+=2) if(q[2]>=L'0' && q[2]<=L'9') p=q+2;
    for(int i=0;i<4;i++) v[i]=p?0:-1;
    for(int i=0;p && i<4;i++){
        int n=0; while(*p>=L'0' && *p<=L'9'){ if(n<100000) n=n*10+(*p-L'0'); p++; }
        v[i]=n; if(*p!=L'.' || p[1]<L'0' || p[1]>L'9') break;
        p++;
    }
}
static int cmp_version(const wchar_t *a, const wchar_t *b){ int x[4], y[4]; parse_version(a, x); parse_version(b, y); for(int i=0;i<4;i++) if(x[i]!=y[i]) return x[i]<y[i]?-1:1; return 0; }

// Chọn file .xdelta có số phiên bản cao nhất. Ngày sửa file chỉ dùng khi hai file cùng số phiên bản.
static BOOL pick_patch(wchar_t *best){
    wchar_t q[MAXP]; best[0]=0; join(q, root, L"*.xdelta"); WIN32_FIND_DATAW fd; ULONGLONG bt=0; HANDLE h=FindFirstFileW(q, &fd); if(h==INVALID_HANDLE_VALUE) return FALSE;
    do{
        const wchar_t *e=wcsrchr(fd.cFileName, L'.'); if((fd.dwFileAttributes&FILE_ATTRIBUTE_DIRECTORY) || !e || _wcsicmp(e, L".xdelta")) continue;
        ULONGLONG t=((ULONGLONG)fd.ftLastWriteTime.dwHighDateTime<<32)|fd.ftLastWriteTime.dwLowDateTime;
        int c=best[0]?cmp_version(fd.cFileName, base(best)):1;
        if(c>0 || (!c && t>bt)){ join(best, root, fd.cFileName); bt=t; }
    }while(FindNextFileW(h, &fd));
    FindClose(h); return best[0]!=0;
}
static const release *release_named(const wchar_t *file){ int v[4]; parse_version(file, v); if(v[0]<0) return NULL; for(int i=0;i<NRELEASES;i++) if(!cmp_version(file, RELEASES[i].tag)) return &RELEASES[i]; return NULL; }

// ---------- đọc ROM trong file zip ----------
#define U16(p) ((DWORD)(p)[0]|((DWORD)(p)[1]<<8))
#define U32(p) (U16(p)|(U16((p)+2)<<16))
static BOOL readat(HANDLE h, LONGLONG o, void *b, DWORD n){ LARGE_INTEGER l; l.QuadPart=o; DWORD g=0; return SetFilePointerEx(h, l, NULL, FILE_BEGIN) && ReadFile(h, b, n, &g, NULL) && g==n; }

// Tìm file .nds đầu tiên (trên 1 MB) trong zip, giải nén ra dst và đối chiếu CRC32.
// VC_NOROM: zip lành nhưng không có ROM. VC_BADZIP: zip hỏng, thiếu, có mật khẩu hoặc không mở được.
static int zip_rom(const wchar_t *zp, const wchar_t *dst, volatile LONG *prog, volatile LONG *cancel){
    HANDLE o=INVALID_HANDLE_VALUE, h=CreateFileW(zp, GENERIC_READ, FILE_SHARE_READ, NULL, OPEN_EXISTING, 0, NULL); if(h==INVALID_HANDLE_VALUE) return VC_BADZIP;
    enum { B=1<<20 }; int ret=VC_BADZIP; BYTE *t=NULL, *cd=NULL, *in=malloc(B), *ou=malloc(B); LARGE_INTEGER z; z_stream s; int si=0; memset(&s, 0, sizeof s);
    if(!in || !ou || !GetFileSizeEx(h, &z) || z.QuadPart<22) goto end;
    DWORD tn=z.QuadPart>65557?65557:(DWORD)z.QuadPart; t=malloc(tn); if(!t || !readat(h, z.QuadPart-tn, t, tn)) goto end;
    int e=(int)tn-22; while(e>=0 && U32(t+e)!=0x06054b50) e--;
    if(e<0) goto end;
    DWORD cs=U32(t+e+12), co=U32(t+e+16), cnt=U16(t+e+10); if(!cnt) ret=VC_NOROM;
    if(!cs || cs>16*1024*1024) goto end;
    cd=malloc(cs); if(!cd || !readat(h, co, cd, cs)) goto end;
    DWORD i=0; BOOL odd=FALSE;
    for(DWORD c=0; i<cnt && c+46<=cs && U32(cd+c)==0x02014b50; i++){
        BYTE *q=cd+c; DWORD fl=U16(q+8), m=U16(q+10), crc=U32(q+16), cz=U32(q+20), us=U32(q+24), nl=U16(q+28), lo=U32(q+42);
        if(nl>cs-c-46) break;
        c+=46+nl+U16(q+30)+U16(q+32);
        if(nl<5 || _strnicmp((char*)q+46+nl-4, ".nds", 4) || us<ZIP_MIN || us>512u*1024*1024) continue;
        if((fl&1) || (m!=0 && m!=8)){ odd=TRUE; continue; }
        BYTE lh[30]; if(!readat(h, lo, lh, 30) || U32(lh)!=0x04034b50) goto end;
        LONGLONG p=(LONGLONG)lo+30+U16(lh+26)+U16(lh+28); DWORD left=cz, out=0, ck=0;
        o=CreateFileW(dst, GENERIC_WRITE, 0, NULL, CREATE_ALWAYS, FILE_ATTRIBUTE_NORMAL, NULL); if(o==INVALID_HANDLE_VALUE){ ret=io_error(); goto end; }
        if(m==8){ if(inflateInit2(&s, -15)!=Z_OK){ ret=VC_IO; goto end; } si=1; }
        int zr=Z_OK;
        while(out<us){
            if(*cancel){ ret=VC_CANCEL; goto end; }
            DWORD g, w;
            if(m==0){ g=left<B?left:B; if(!g || !readat(h, p, ou, g)) goto end; p+=g; left-=g; }
            else {
                if(!s.avail_in && left){ DWORD r=left<B?left:B; if(!readat(h, p, in, r)) goto end; p+=r; left-=r; s.next_in=in; s.avail_in=r; }
                s.next_out=ou; s.avail_out=B; zr=inflate(&s, Z_NO_FLUSH); g=B-s.avail_out;
                if((zr!=Z_OK && zr!=Z_STREAM_END) || (!g && !s.avail_in && !left)) goto end;
            }
            if(g>us-out) goto end;
            ck=crc32(ck, ou, g); if(g && (!WriteFile(o, ou, g, &w, NULL) || w!=g)){ ret=io_error(); goto end; }
            out+=g; *prog=(LONG)((LONGLONG)out*300/us); if(zr==Z_STREAM_END && out<us) goto end;
        }
        ret=ck==crc?VC_OK:VC_BADZIP; goto end;
    }
    if(i==cnt && !odd) ret=VC_NOROM;
end:
    if(si) inflateEnd(&s);
    if(o!=INVALID_HANDLE_VALUE) CloseHandle(o);
    CloseHandle(h); free(t); free(cd); free(in); free(ou); return ret;
}

// ---------- việc chạy nền ----------
static struct {
    volatile LONG prog, cancel; int ret; const BYTE *p; DWORD n; const wchar_t *rom, *tmp, *zip; const release *rel;
    char code[5];                 // mã game đọc trong ROM: BO5E, BO5P, BO5J...
    int input;                    // 1: ROM đầu vào khớp mã băm gốc, 0: không khớp
    char in1[65], in256[65], out256[65];
} job;
static void (*job_wait)(HANDLE);  // giao diện dùng để vẽ tiến độ trong lúc chờ

// Băm một file. sha1 có thể NULL. Tiến độ chạy từ lo đến hi (phần nghìn).
static int hash_file(const wchar_t *p, char *sha1, char *sha2, LONG lo, LONG hi){
    HANDLE h=CreateFileW(p, GENERIC_READ, FILE_SHARE_READ, NULL, OPEN_EXISTING, FILE_FLAG_SEQUENTIAL_SCAN, NULL); if(h==INVALID_HANDLE_VALUE) return VC_IO;
    enum { B=1<<20 }; BYTE *b=malloc(B); hasher a={0}, c={0}; LARGE_INTEGER z; LONGLONG k=0; int ret=VC_IO; DWORD g=0;
    if(b && GetFileSizeEx(h, &z) && (!sha1 || hash_open(&a, BCRYPT_SHA1_ALGORITHM)) && hash_open(&c, BCRYPT_SHA256_ALGORITHM)){
        for(;;){ if(job.cancel){ ret=VC_CANCEL; break; } if(!ReadFile(h, b, B, &g, NULL)) break; if(!g){ ret=k==z.QuadPart?VC_OK:VC_IO; break; } if(sha1) hash_add(&a, b, g); hash_add(&c, b, g); k+=g; job.prog=lo+(LONG)(k*(hi-lo)/z.QuadPart); }
    }
    char tmp[65]; hash_end(&a, sha1?sha1:tmp); hash_end(&c, sha2); free(b); CloseHandle(h); return ret;
}

static int patch_job(void){
    LONG lo=0;
    if(job.zip){ int r=zip_rom(job.zip, job.rom, &job.prog, &job.cancel); if(r!=VC_OK) return r; lo=300; }
    HANDLE a=CreateFileW(job.rom, GENERIC_READ, FILE_SHARE_READ, NULL, OPEN_EXISTING, FILE_FLAG_SEQUENTIAL_SCAN, NULL); if(a==INVALID_HANDLE_VALUE) return VC_IO;
    BYTE hd[16]={0}; LARGE_INTEGER z; BOOL ok=GetFileSizeEx(a, &z) && readat(a, 0, hd, 16); if(ok) memcpy(job.code, hd+12, 4);
    if(!ok || z.QuadPart!=BASE_SIZE || memcmp(job.code, BASE_CODE, 4)){ CloseHandle(a); return VC_WRONGROM; }
    // ROM đầu vào: đối chiếu mã băm của bản gốc.
    int r=hash_file(job.rom, job.in1, job.in256, lo, lo+(1000-lo)/3); if(r!=VC_OK){ CloseHandle(a); return r; }
    job.input=!strcmp(job.in1, BASE_SHA1) && (!BASE_SHA256[0] || !strcmp(job.in256, BASE_SHA256));
    HANDLE b=CreateFileW(job.tmp, GENERIC_WRITE, 0, NULL, CREATE_ALWAYS, FILE_ATTRIBUTE_NORMAL, NULL); if(b==INVALID_HANDLE_VALUE){ r=io_error(); CloseHandle(a); return r; }
    // Mỗi đoạn được đối chiếu adler32, cả file ra được đối chiếu SHA-256.
    hasher out={0}; if(!hash_open(&out, BCRYPT_SHA256_ALGORITHM)) r=VC_IO;
    else r=vc_apply(job.p, job.n, a, b, &out, &job.prog, lo+(1000-lo)/3, &job.cancel);
    hash_end(&out, job.out256);
    if(r==VC_OK && !FlushFileBuffers(b)) r=io_error();
    CloseHandle(a); CloseHandle(b);
    if(r==VC_OK && job.rel && strcmp(job.out256, job.rel->out)) r=VC_BADOUT;
    return r;
}
static DWORD WINAPI job_patch(LPVOID x){ (void)x; job.ret=patch_job(); if(job.ret!=VC_OK) DeleteFileW(job.tmp); if(job.zip) DeleteFileW(job.rom); return 0; } // chỉ xoá bản tạm vừa giải nén, file zip còn nguyên
static DWORD WINAPI job_hash(LPVOID x){ (void)x; job.ret=hash_file(job.rom, NULL, job.out256, 0, 1000); return 0; }
static int run_job(LPTHREAD_START_ROUTINE fn){
    HANDLE t=CreateThread(NULL, 0, fn, NULL, 0, NULL); if(!t) return VC_IO;
    if(job_wait) job_wait(t);
    WaitForSingleObject(t, INFINITE); CloseHandle(t); return job.ret;
}

// ---------- xác minh file game đã Việt hoá ----------
// Kết quả được ghi nhớ theo tên, dung lượng, ngày sửa, để lần sau vào game ngay không phải băm lại 256 MB.
static BOOL stamp_of(const wchar_t *p, char *o, int cap){
    WIN32_FILE_ATTRIBUTE_DATA d; if(!GetFileAttributesExW(p, GetFileExInfoStandard, &d)) return FALSE;
    char nm[600]; if(!WideCharToMultiByte(CP_UTF8, 0, base(p), -1, nm, sizeof nm, NULL, NULL)) return FALSE;
    return snprintf(o, cap, "%s|%lu:%lu|%lu:%lu\n", nm, d.nFileSizeHigh, d.nFileSizeLow, d.ftLastWriteTime.dwHighDateTime, d.ftLastWriteTime.dwLowDateTime)<cap;
}
static void stamp_path(wchar_t *p){ join(p, root, L"melonDS\\portable\\game.ok"); }
static void stamp_save(const wchar_t *p){ char s[800]; wchar_t f[MAXP]; stamp_path(f); if(stamp_of(p, s, sizeof s)) write_atomic(f, s, (DWORD)strlen(s), TRUE); }
static int check_out(const wchar_t *p, const release *rel){
    if(!rel) return VC_OK; // bản dịch mới hơn launcher: đã đối chiếu adler32 lúc tạo, không có SHA-256 để so
    char s[800]; wchar_t f[MAXP]; stamp_path(f); DWORD n; BYTE *b=readall(f, 4096, &n);
    BOOL same=b && stamp_of(p, s, sizeof s) && n==strlen(s) && !memcmp(b, s, n); free(b); if(same) return VC_OK;
    memset(&job, 0, sizeof job); job.rom=p; int r=run_job(job_hash); if(r!=VC_OK) return r;
    if(strcmp(job.out256, rel->out)) return VC_BADOUT;
    stamp_save(p); return VC_OK;
}

// ---------- tạo file game ----------
#define NEED_ROM L"Cần bản Golden Sun - Dark Dawn (USA) (En,Es), dung lượng 256 MB, chưa patch gì."
static const wchar_t *why_wrong(void){
    if(!strcmp(job.code, "BO5P")) return L"Đây là bản châu Âu.";
    if(!strcmp(job.code, "BO5J")) return L"Đây là bản Nhật.";
    if(!strcmp(job.code, "BO5E")) return L"Đúng game, nhưng file đã bị patch hoặc sao chép thiếu.";
    return L"Đây không phải Golden Sun: Dark Dawn.";
}
// Trả về TRUE nếu rom[] là file game có thể mở.
static BOOL find_game(wchar_t *rom){
    wchar_t pf[MAXP], st[MAXP], out[MAXP+8], tmp[MAXP+8]; ULONGLONG t=0; int s=0; WIN32_FIND_DATAW fd; HANDLE h;
    if(!pick_patch(pf)){ // không có bản dịch: mở file game đang có
        newest(root, L"*.nds", TRUE, rom, &t, &s); if(s) return TRUE;
        msg(MB_ICONWARNING, L"Thiếu file bản dịch (.xdelta).\n\nHãy giải nén lại toàn bộ thư mục từ file zip."); return FALSE;
    }
    const release *rel=release_named(base(pf)); BOOL bad=FALSE;
    stem_of(pf, st); ascii_name(st); join(out, root, st); wcscpy(tmp, out); wcscat(out, L".nds"); wcscat(tmp, L".tmp");
    if(isfile(out)){
        int r=check_out(out, rel); if(r==VC_OK){ wcscpy(rom, out); return TRUE; }
        if(r==VC_CANCEL) return FALSE;
        if(r==VC_IO){ msg(MB_ICONERROR, L"Không đọc được file game:\n%ls\n\nHãy đóng chương trình đang dùng file này rồi thử lại.", base(out)); return FALSE; }
        bad=TRUE; // file bị thay đổi hoặc hỏng: tạo lại từ ROM gốc
    }
    // Bản dịch: đối chiếu SHA-256.
    DWORD n; BYTE *p=readall(pf, 64*1024*1024, &n); if(!p){ msg(MB_ICONERROR, L"Không đọc được file bản dịch:\n%ls", base(pf)); return FALSE; }
    char sh[65]; sha256(p, n, sh); BOOL match=FALSE; for(int i=0;i<NRELEASES;i++) if(!strcmp(sh, RELEASES[i].patch)){ rel=&RELEASES[i]; match=TRUE; }
    if(rel && !match){ free(p); msg(MB_ICONERROR, L"File bản dịch bị hỏng hoặc tải thiếu:\n%ls\n\nHãy tải lại từ trang chính thức.", base(pf)); return FALSE; }

    int ret=VC_NOROM; BOOL seen=FALSE, small=FALSE; wchar_t q[MAXP], r[MAXP], ex[MAXP+8]; fname zbad={0}; char code[5]="";
    // Thử các file .nds trước, sau đó tới ROM trong file .zip.
    for(int zip=0; zip<2 && ret!=VC_OK && ret!=VC_CANCEL && ret!=VC_BADPATCH && ret!=VC_NOSPACE && ret!=VC_IO; zip++){
        join(q, root, zip?L"*.zip":L"*.nds"); h=FindFirstFileW(q, &fd); if(h==INVALID_HANDLE_VALUE) continue;
        do{
            if((fd.dwFileAttributes&FILE_ATTRIBUTE_DIRECTORY) || !_wcsnicmp(fd.cFileName, L"GSDD_VietHoa", 12)) continue; // bỏ qua file do launcher tạo và bộ cài
            join(r, root, fd.cFileName); if(disk_free()<(ULONGLONG)OUT_SIZE*(zip?2:1)+16*1024*1024){ small=TRUE; break; }
            memset(&job, 0, sizeof job); job.p=p; job.n=n; job.tmp=tmp; job.rel=rel; job.rom=r; if(zip){ join(ex, root, L"~rom_tam.tmp"); job.rom=ex; job.zip=r; }
            int k=run_job(job_patch); if(k==VC_BADZIP) wcscpy(zbad, fd.cFileName); else if(k!=VC_NOROM){ ret=k; seen=TRUE; memcpy(code, job.code, 5); }
        }while((ret==VC_NOROM || ret==VC_WRONGROM || ret==VC_BADOUT) && FindNextFileW(h, &fd));
        FindClose(h);
    }
    free(p); memcpy(job.code, code, 5);
    if(ret==VC_OK){
        if(MoveFileExW(tmp, out, MOVEFILE_REPLACE_EXISTING|MOVEFILE_WRITE_THROUGH)){ if(rel) stamp_save(out); wcscpy(rom, out); return TRUE; }
        DeleteFileW(tmp); ret=VC_IO;
    }
    if(ret==VC_CANCEL) return FALSE;
    if(small || ret==VC_NOSPACE){ msg(MB_ICONERROR, L"Ổ đĩa không đủ chỗ trống.\n\nCần khoảng 300 MB, hoặc 550 MB nếu file game còn nằm trong .zip. Dọn bớt rồi bấm Chơi ngay."); return FALSE; }
    if(ret==VC_IO){ msg(MB_ICONERROR, L"Không tạo được file game Việt hoá vì lỗi đọc hoặc ghi ổ đĩa.\n\nHãy thử chép cả thư mục sang chỗ khác, ví dụ Desktop, rồi mở lại."); return FALSE; }
    if(ret==VC_BADPATCH){ msg(MB_ICONERROR, L"File bản dịch bị hỏng:\n%ls\n\nHãy tải lại từ trang chính thức.", base(pf)); return FALSE; }
    if(seen){ msg(MB_ICONWARNING, L"File game chưa đúng nên chưa Việt hoá được.\n\n%ls\n\n" NEED_ROM, why_wrong()); return FALSE; }
    if(zbad[0]){ msg(MB_ICONWARNING, L"Không lấy được game từ file zip:\n%ls\n\nFile zip bị hỏng, chép thiếu, có mật khẩu hoặc đang được chương trình khác dùng. Hãy tự giải nén để lấy file .nds, rồi kéo thả file đó vào đây.", zbad); return FALSE; }
    if(bad){ msg(MB_ICONWARNING, L"File game Việt hoá bị thay đổi hoặc hỏng:\n%ls\n\nHãy đặt lại file game gốc vào thư mục này rồi bấm Chơi ngay, launcher sẽ tạo lại. Save của bạn không bị ảnh hưởng.", base(out)); return FALSE; }
    if(has(L"*.7z") || has(L"*.rar")) msg(MB_ICONINFORMATION, L"File game đang nằm trong file .7z hoặc .rar.\n\nHãy giải nén để lấy file .nds, đặt cạnh launcher rồi thử lại.");
    else msg(MB_ICONINFORMATION, L"Chưa thấy file game.\n\nHãy kéo thả file game gốc (.nds hoặc .zip) vào cửa sổ này.\n\n" NEED_ROM);
    return FALSE;
}
