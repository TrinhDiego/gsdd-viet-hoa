// Giải mã patch xdelta3 (VCDIFF, nén phụ LZMA hoặc không nén). Mỗi đoạn đều được đối chiếu adler32.
#pragma once
#include "xz.h"
#include <zlib.h>
enum { VC_OK=0, VC_BADPATCH=1, VC_WRONGROM=2, VC_IO=3, VC_CANCEL=4, VC_NOROM=5, VC_NOSPACE=6, VC_BADOUT=7, VC_BADZIP=8 };
static int io_error(void){ DWORD e=GetLastError(); return e==ERROR_DISK_FULL||e==ERROR_HANDLE_DISK_FULL?VC_NOSPACE:VC_IO; }
typedef struct { BYTE op1,s1,m1,op2,s2,m2; } vcode; // op: 0 noop 1 add 2 run 3 copy
static vcode vt[256];
static void vc_table(void){
    int i=0; memset(vt,0,sizeof vt);
    vt[i++]=(vcode){2,0,0,0,0,0};
    for(int s=0;s<=17;s++) vt[i++]=(vcode){1,s,0,0,0,0};
    for(int m=0;m<9;m++){ vt[i++]=(vcode){3,0,m,0,0,0}; for(int s=4;s<=18;s++) vt[i++]=(vcode){3,s,m,0,0,0}; }
    for(int m=0;m<6;m++) for(int a=1;a<=4;a++) for(int s=4;s<=6;s++) vt[i++]=(vcode){1,a,0,3,s,m};
    for(int m=6;m<9;m++) for(int a=1;a<=4;a++) vt[i++]=(vcode){1,a,0,3,4,m};
    for(int m=0;m<9;m++) vt[i++]=(vcode){3,4,m,1,1,0};
}
typedef struct { const BYTE *p,*e; int bad; } rd;
static DWORD vint(rd *r){ DWORD v=0; for(int i=0;i<5;i++){ if(r->p>=r->e) break; BYTE b=*r->p++; if(v>>25) break; v=(v<<7)|(b&127); if(!(b&128)) return v; } r->bad=1; return 0; }
static int byte1(rd *r){ if(r->p>=r->e){ r->bad=1; return 0; } return *r->p++; }
#define VMAX (64u*1024*1024)       // cỡ tối đa của một đoạn
#define VTOTAL (512ull*1024*1024)  // cỡ tối đa của file ra, chặn patch hỏng ghi đầy ổ đĩa
// Lấy một phần của đoạn, giải nén LZMA nếu cần. Bộ giải nén giữ trạng thái qua các đoạn.
static BYTE *section(rd *r, DWORD len, int comp, struct xz_dec **x, DWORD *out){
    if((size_t)(r->e-r->p)<len){ r->bad=1; return NULL; }
    rd s={r->p,r->p+len,0}; r->p+=len; DWORD n=comp?vint(&s):len; if(s.bad||n>VMAX){ r->bad=1; return NULL; }
    BYTE *o=malloc((size_t)n+1); if(!o){ r->bad=1; return NULL; }
    if(!comp) memcpy(o,s.p,n);
    else {
        if(!*x) *x=xz_dec_init(XZ_DYNALLOC,VMAX);
        struct xz_buf b={ s.p,0,(size_t)(s.e-s.p),o,0,n }; int stall=0,err=0;
        while(*x&&b.out_pos<n&&stall<2){ size_t a=b.in_pos,c=b.out_pos; enum xz_ret q=xz_dec_run(*x,&b); if(q!=XZ_OK&&q!=XZ_UNSUPPORTED_CHECK&&q!=XZ_STREAM_END){ err=1; break; } stall=(a==b.in_pos&&c==b.out_pos)?stall+1:0; }
        // nạp nốt các byte đồng bộ còn lại của phần này
        for(int k=0;*x&&!err&&k<4&&b.in_pos<b.in_size;k++){ size_t a=b.in_pos; enum xz_ret q=xz_dec_run(*x,&b); if(q!=XZ_OK&&q!=XZ_UNSUPPORTED_CHECK&&q!=XZ_STREAM_END) err=1; if(err||a==b.in_pos) break; }
        if(err||b.out_pos!=n||b.in_pos!=b.in_size){ free(o); r->bad=1; return NULL; }
    }
    *out=n; return o;
}
static int vc_window(BYTE *t, DWORD tl, const BYTE *src, DWORD sl, rd D, rd I, rd A){
    DWORD near4[4]={0},same[768]={0},pos=0; int nn=0;
    while(pos<tl){
        vcode c=vt[byte1(&I)]; if(I.bad) return 0;
        for(int k=0;k<2;k++){
            int op=k?c.op2:c.op1,m=k?c.m2:c.m1; if(!op) continue;
            DWORD n=k?c.s2:c.s1; if(!n) n=vint(&I); if(I.bad||n>tl-pos) return 0;
            if(op==1){ if((size_t)(D.e-D.p)<n) return 0; memcpy(t+pos,D.p,n); D.p+=n; }
            else if(op==2){ int b=byte1(&D); if(D.bad) return 0; memset(t+pos,b,n); }
            else {
                DWORD here=sl+pos,a;
                if(m==0) a=vint(&A); else if(m==1) a=here-vint(&A); else if(m<6) a=near4[m-2]+vint(&A);
                else a=same[(m-6)*256+byte1(&A)];
                if(A.bad||a>=here) return 0;
                near4[nn]=a; nn=(nn+1)&3; same[a%768]=a;
                if(a<sl){ if(n>sl-a) return 0; memcpy(t+pos,src+a,n); }
                else { DWORD q=a-sl; for(DWORD i=0;i<n;i++) t[pos+i]=t[q+i]; }
            }
            pos+=n;
        }
    }
    return D.p==D.e&&I.p==I.e&&A.p==A.e;
}
static int vc_apply(const BYTE *patch, DWORD plen, HANDLE rom, HANDLE out, hasher *sum, volatile LONG *prog, LONG lo, volatile LONG *cancel){
    ULONGLONG total=0;
    rd r={patch,patch+plen,0}; struct xz_dec *x[3]={0}; int ret=VC_BADPATCH, lz=0; vc_table();
    if(plen<5||memcmp(patch,"\xD6\xC3\xC4\x00",4)) return VC_BADPATCH;
    r.p+=4; int hi=byte1(&r); if(hi&1){ if(byte1(&r)!=2) return VC_BADPATCH; lz=1; } if(hi&2) return VC_BADPATCH;
    if(hi&4){ DWORD n=vint(&r); if(r.bad||(size_t)(r.e-r.p)<n) return VC_BADPATCH; r.p+=n; }
    LARGE_INTEGER rs; if(!GetFileSizeEx(rom,&rs)) return VC_IO;
    BYTE *src=NULL,*t=NULL,*s[3]={0};
    while(r.p<r.e){
        if(*cancel){ ret=VC_CANCEL; goto end; }
        int wi=byte1(&r); DWORD sl=0,so=0; if(wi&2) goto end;
        if(wi&1){ sl=vint(&r); so=vint(&r); }
        vint(&r); DWORD tl=vint(&r); int di=byte1(&r); DWORD l[3],n[3]; for(int i=0;i<3;i++) l[i]=vint(&r);
        DWORD ad=0; if(wi&4) for(int i=0;i<4;i++) ad=(ad<<8)|byte1(&r);
        if(r.bad||sl>VMAX||tl>VMAX||(di&&!lz)||!(wi&4)||(total+=tl)>VTOTAL) goto end;
        for(int i=0;i<3;i++){ s[i]=section(&r,l[i],di>>i&1,&x[i],&n[i]); if(!s[i]) goto end; }
        src=malloc((size_t)sl+1); t=malloc((size_t)tl+1); if(!src||!t){ ret=VC_IO; goto end; }
        if((LONGLONG)so+sl>rs.QuadPart){ ret=VC_WRONGROM; goto end; }
        LARGE_INTEGER o; o.QuadPart=so; DWORD g=0;
        if(sl&&(!SetFilePointerEx(rom,o,NULL,FILE_BEGIN)||!ReadFile(rom,src,sl,&g,NULL)||g!=sl)){ ret=VC_IO; goto end; }
        if(!vc_window(t,tl,src,sl,(rd){s[0],s[0]+n[0],0},(rd){s[1],s[1]+n[1],0},(rd){s[2],s[2]+n[2],0})) goto end;
        if(adler32(1,t,tl)!=ad){ ret=VC_WRONGROM; goto end; }
        if(!WriteFile(out,t,tl,&g,NULL)||g!=tl){ ret=io_error(); goto end; }
        hash_add(sum,t,tl);
        free(src); free(t); src=t=NULL; for(int i=0;i<3;i++){ free(s[i]); s[i]=NULL; }
        *prog=lo+(LONG)((LONGLONG)(r.p-patch)*(1000-lo)/plen);
    }
    ret=VC_OK;
end:
    free(src); free(t); for(int i=0;i<3;i++){ free(s[i]); if(x[i]) xz_dec_end(x[i]); }
    return ret;
}
