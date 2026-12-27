// Nền tảng dùng chung: đường dẫn, hộp thoại, đọc/ghi file an toàn, băm SHA.
#pragma once
#define COBJMACROS
#define WIN32_LEAN_AND_MEAN
#define _WIN32_WINNT 0x0A00
#include <windows.h>
#include <bcrypt.h>
#include <commctrl.h>
#include <initguid.h>
#include <mmdeviceapi.h>
#include <audiopolicy.h>
#include <shellapi.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <wchar.h>

#define MAXP 2048
#define TITLE L"Golden Sun: Dark Dawn - Việt hoá"

static wchar_t root[MAXP]; // thư mục chứa launcher
typedef wchar_t fname[MAX_PATH];

static void join(wchar_t *o, const wchar_t *a, const wchar_t *b){ _snwprintf(o, MAXP-1, L"%ls\\%ls", a, b); o[MAXP-1]=0; }

// Khi giao diện đang mở, hộp thoại được vẽ trong cửa sổ launcher. Bộ kiểm thử cũng dùng móc này.
static int (*msg_hook)(UINT, const wchar_t*);
static int msg(UINT f, const wchar_t *fmt, ...){
    wchar_t b[4096]; va_list ap; va_start(ap, fmt); _vsnwprintf(b, 4095, fmt, ap); va_end(ap); b[4095]=0;
    if(msg_hook) return msg_hook(f, b);
    return MessageBoxW(NULL, b, TITLE, f|MB_SETFOREGROUND);
}

static BOOL isfile(const wchar_t *p){ DWORD a=GetFileAttributesW(p); return a!=INVALID_FILE_ATTRIBUTES && !(a&FILE_ATTRIBUTE_DIRECTORY); }

// Đọc trọn file. Mở ở chế độ chia sẻ đầy đủ để không bao giờ cản melonDS ghi save.
static BYTE *readall(const wchar_t *p, DWORD max, DWORD *len){
    *len=0;
    HANDLE h=CreateFileW(p, GENERIC_READ, FILE_SHARE_READ|FILE_SHARE_WRITE|FILE_SHARE_DELETE, NULL, OPEN_EXISTING, 0, NULL);
    if(h==INVALID_HANDLE_VALUE) return NULL;
    LARGE_INTEGER s; BYTE *b=NULL; DWORD r=0;
    if(GetFileSizeEx(h, &s) && s.QuadPart<=max && (b=malloc((size_t)s.QuadPart+1))){
        if(!ReadFile(h, b, (DWORD)s.QuadPart, &r, NULL) || r!=s.QuadPart){ free(b); b=NULL; r=0; }
    }
    CloseHandle(h); *len=r; return b;
}

// Ghi an toàn: ghi ra file tạm cạnh đích, đẩy xuống đĩa, đọc lại đối chiếu rồi mới thay thế.
// Nếu hỏng ở bất kỳ bước nào thì file cũ còn nguyên. replace=FALSE: không bao giờ đè file đã có.
static BOOL write_atomic(const wchar_t *p, const void *d, DWORD n, BOOL replace){
    wchar_t t[MAXP+8]; if(wcslen(p)>=MAXP) return FALSE;
    if(!replace && isfile(p)) return FALSE;
    wcscpy(t, p); wcscat(t, L".moi");
    HANDLE h=CreateFileW(t, GENERIC_WRITE, 0, NULL, CREATE_ALWAYS, FILE_ATTRIBUTE_NORMAL, NULL); if(h==INVALID_HANDLE_VALUE) return FALSE;
    DWORD w=0; BOOL ok=WriteFile(h, d, n, &w, NULL) && w==n && FlushFileBuffers(h); CloseHandle(h);
    if(ok){ DWORD m; BYTE *b=readall(t, n, &m); ok=b && m==n && !memcmp(b, d, n); free(b); }
    // Phần mềm diệt virus hoặc OneDrive có thể giữ file trong chốc lát: thử lại tối đa khoảng 1 giây.
    for(int k=0; ok && !MoveFileExW(t, p, MOVEFILE_WRITE_THROUGH|(replace?MOVEFILE_REPLACE_EXISTING:0)); k++){
        DWORD e=GetLastError(); if(k<10 && (e==ERROR_ACCESS_DENIED || e==ERROR_SHARING_VIOLATION)) Sleep(100); else ok=FALSE;
    }
    if(!ok) DeleteFileW(t);
    return ok;
}

// Dung lượng trống của ổ chứa launcher. test_free để bộ kiểm thử giả lập ổ đầy.
static ULONGLONG test_free;
static ULONGLONG disk_free(void){ ULARGE_INTEGER f; if(test_free) return test_free; return GetDiskFreeSpaceExW(root, &f, NULL, NULL)?f.QuadPart:~0ull; }

// ---------- băm (dùng CNG của Windows) ----------
typedef struct { BCRYPT_ALG_HANDLE a; BCRYPT_HASH_HANDLE h; DWORD n; } hasher;
static BOOL hash_open(hasher *x, const wchar_t *alg){
    memset(x, 0, sizeof *x); DWORD g;
    return !BCryptOpenAlgorithmProvider(&x->a, alg, NULL, 0) && !BCryptGetProperty(x->a, BCRYPT_HASH_LENGTH, (BYTE*)&x->n, sizeof x->n, &g, 0) && x->n<=32 && !BCryptCreateHash(x->a, &x->h, NULL, 0, NULL, 0, 0);
}
static void hash_add(hasher *x, const void *d, DWORD n){ if(x->h) BCryptHashData(x->h, (BYTE*)d, n, 0); }
static void hash_end(hasher *x, char hex[65]){
    BYTE b[32]; hex[0]=0;
    if(x->h){ if(!BCryptFinishHash(x->h, b, x->n, 0)) for(DWORD i=0;i<x->n;i++) sprintf(hex+2*i, "%02x", b[i]); BCryptDestroyHash(x->h); }
    if(x->a) BCryptCloseAlgorithmProvider(x->a, 0);
    memset(x, 0, sizeof *x);
}
static void sha256(const void *d, DWORD n, char hex[65]){ hasher x; hex[0]=0; if(hash_open(&x, BCRYPT_SHA256_ALGORITHM)) hash_add(&x, d, n); hash_end(&x, hex); }

// ---------- tìm file ----------
// Quét dir\pat, giữ file có ngày sửa mới nhất. rom=TRUE: ưu tiên file mang mã game BO5*.
static void newest(const wchar_t *dir, const wchar_t *pat, BOOL rom, wchar_t *best, ULONGLONG *bt, int *bs){
    wchar_t q[MAXP]; join(q, dir, pat); WIN32_FIND_DATAW fd; HANDLE h=FindFirstFileW(q, &fd); if(h==INVALID_HANDLE_VALUE) return;
    do{
        if(fd.dwFileAttributes&FILE_ATTRIBUTE_DIRECTORY) continue;
        const wchar_t *e=wcsrchr(fd.cFileName, L'.'); if(!e || _wcsicmp(e, wcsrchr(pat, L'.'))) continue;
        wchar_t p[MAXP]; join(p, dir, fd.cFileName); int s=1;
        if(rom){
            BYTE hd[16]={0}; DWORD r=0; HANDLE f=CreateFileW(p, GENERIC_READ, FILE_SHARE_READ, NULL, OPEN_EXISTING, 0, NULL);
            if(f==INVALID_HANDLE_VALUE) continue;
            ReadFile(f, hd, 16, &r, NULL); CloseHandle(f); if(r<16) continue;
            if(!memcmp(hd+12, "BO5", 3)) s=2;
        }
        ULONGLONG t=((ULONGLONG)fd.ftLastWriteTime.dwHighDateTime<<32)|fd.ftLastWriteTime.dwLowDateTime;
        if(s>*bs || (s==*bs && t>*bt)){ *bs=s; *bt=t; wcscpy(best, p); }
    }while(FindNextFileW(h, &fd));
    FindClose(h);
}
static BOOL has(const wchar_t *pat){ wchar_t q[MAXP]; join(q, root, pat); WIN32_FIND_DATAW fd; HANDLE h=FindFirstFileW(q, &fd); if(h==INVALID_HANDLE_VALUE) return FALSE; FindClose(h); return TRUE; }
static const wchar_t *base(const wchar_t *p){ const wchar_t *s=wcsrchr(p, L'\\'); return s?s+1:p; }
static void stem_of(const wchar_t *p, wchar_t *o){ wcscpy(o, base(p)); wchar_t *e=wcsrchr(o, L'.'); if(e) *e=0; }
// melonDS không mở được tên file có dấu, nên file sinh ra luôn dùng tên không dấu.
static void ascii_name(wchar_t *s){ for(;*s;s++) if(*s>126) *s=L'_'; }

// melonDS trong thư mục này có đang chạy không (Windows không cho mở exe đang chạy để ghi).
static BOOL game_running(void){
    wchar_t p[MAXP]; join(p, root, L"melonDS\\melonDS.exe");
    HANDLE h=CreateFileW(p, GENERIC_WRITE, FILE_SHARE_READ|FILE_SHARE_WRITE|FILE_SHARE_DELETE, NULL, OPEN_EXISTING, 0, NULL);
    if(h!=INVALID_HANDLE_VALUE){ CloseHandle(h); return FALSE; }
    return GetLastError()==ERROR_SHARING_VIOLATION;
}
