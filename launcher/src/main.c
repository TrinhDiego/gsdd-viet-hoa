// Launcher của bản Việt hoá Golden Sun: Dark Dawn. Tự tạo file game Việt hoá rồi mở bằng melonDS.
// Không chứa dữ liệu game.
#include "common.h"
#include "rom.h"
#include "save.h"
#include "config.h"
#include "cheat.h"
#include "ui.h"
#include "toast.h"

// ---------- tắt tiếng khi tua nhanh ----------
// Tắt tiếng riêng melonDS, giống kéo thanh của nó trong Volume Mixer.
static ISimpleAudioVolume *vol[8]; static int nvol;
static void vol_free(void){ for(int i=0;i<nvol;i++) ISimpleAudioVolume_Release(vol[i]); nvol=0; }
static void vol_find(DWORD pid){
    vol_free(); IMMDeviceEnumerator *en=NULL; IMMDeviceCollection *dc=NULL; UINT nd=0;
    if(FAILED(CoCreateInstance(&CLSID_MMDeviceEnumerator,NULL,CLSCTX_ALL,&IID_IMMDeviceEnumerator,(void**)&en))) return;
    if(SUCCEEDED(IMMDeviceEnumerator_EnumAudioEndpoints(en,eRender,DEVICE_STATE_ACTIVE,&dc))){
        IMMDeviceCollection_GetCount(dc,&nd);
        for(UINT i=0;i<nd;i++){
            IMMDevice *dv=NULL; IAudioSessionManager2 *mg=NULL; IAudioSessionEnumerator *se=NULL; int ns=0;
            if(FAILED(IMMDeviceCollection_Item(dc,i,&dv))) continue;
            if(SUCCEEDED(IMMDevice_Activate(dv,&IID_IAudioSessionManager2,CLSCTX_ALL,NULL,(void**)&mg))){
                if(SUCCEEDED(IAudioSessionManager2_GetSessionEnumerator(mg,&se))){
                    IAudioSessionEnumerator_GetCount(se,&ns);
                    for(int k=0;k<ns&&nvol<8;k++){
                        IAudioSessionControl *c=NULL; IAudioSessionControl2 *c2=NULL; DWORD p=0;
                        if(FAILED(IAudioSessionEnumerator_GetSession(se,k,&c))) continue;
                        if(SUCCEEDED(IAudioSessionControl_QueryInterface(c,&IID_IAudioSessionControl2,(void**)&c2))){
                            if(SUCCEEDED(IAudioSessionControl2_GetProcessId(c2,&p))&&p==pid&&SUCCEEDED(IAudioSessionControl2_QueryInterface(c2,&IID_ISimpleAudioVolume,(void**)&vol[nvol]))) nvol++;
                            IAudioSessionControl2_Release(c2); }
                        IAudioSessionControl_Release(c);
                    }
                    IAudioSessionEnumerator_Release(se); }
                IAudioSessionManager2_Release(mg); }
            IMMDevice_Release(dv);
        }
        IMMDeviceCollection_Release(dc); }
    IMMDeviceEnumerator_Release(en);
}
static void vol_mute(BOOL m){ for(int i=0;i<nvol;i++) ISimpleAudioVolume_SetMute(vol[i],m,NULL); }

// ---------- trong lúc game chạy ----------
// Tắt tiếng khi giữ Space, chặn bấm nhầm F1-F8, và sao lưu mỗi khi người chơi lưu game.
static void notice(HWND *t, DWORD *t0, const wchar_t *s){ if(*t) DestroyWindow(*t); *t=toast(s); *t0=0; } // hiện khi cửa sổ game ở phía trước
static void game_loop(HANDLE proc, DWORD pid, int cheats, const wchar_t *rom){
    BOOL com=SUCCEEDED(CoInitializeEx(NULL,COINIT_MULTITHREADED));
    DWORD t0=0,up=0,look=0,last=0,hold=0,seen=0,chg=0; BOOL muted=FALSE,ready=FALSE,hk=FALSE,told=FALSE; HWND tst=NULL; int lk=0; MSG m; wchar_t sv[MAXP+8]; save_path(rom,sv);
    WIN32_FILE_ATTRIBUTE_DATA f; FILETIME done={0,0},cur={0,0}; if(GetFileAttributesExW(sv,GetFileExInfoStandard,&f)) done=cur=f.ftLastWriteTime;
    if(cheats){ wchar_t s[64]; _snwprintf(s,63,L"Đang bật %d cheat",cheats); s[63]=0; notice(&tst,&t0,s); }
    while(WaitForSingleObject(proc,10)==WAIT_TIMEOUT){
        // F1-F8 (mở bản lưu nhanh) chỉ có tác dụng khi bấm nhanh hai lần, vì mở bản cũ sẽ ghi đè save mới. Shift+F1-F8 để lưu thì không đổi.
        while(PeekMessageW(&m,NULL,0,0,PM_REMOVE)) if(m.message!=WM_HOTKEY) DispatchMessageW(&m); else if(hk){
            int k=(int)m.wParam;
            if(k==lk&&m.time-last<700){
                lk=0; if(!keep_before_load(rom)){ notice(&tst,&t0,L"Chưa sao lưu được save nên chưa mở bản lưu nhanh"); continue; }
                for(int i=1;i<=8;i++) UnregisterHotKey(NULL,i);
                hk=FALSE; hold=GetTickCount(); lk=0; INPUT in[2]; memset(in,0,sizeof in);
                in[0].type=in[1].type=INPUT_KEYBOARD; in[0].ki.wVk=in[1].ki.wVk=VK_F1+k-1; in[0].ki.wScan=in[1].ki.wScan=MapVirtualKeyW(VK_F1+k-1,MAPVK_VK_TO_VSC); in[1].ki.dwFlags=KEYEVENTF_KEYUP; SendInput(2,in,sizeof in[0]);
            } else { lk=k; last=m.time; }
        }
        DWORD now=GetTickCount(),fp=0; GetWindowThreadProcessId(GetForegroundWindow(),&fp);
        if(tst){ if(!t0&&fp==pid){ t0=now; ShowWindow(tst,SW_SHOWNOACTIVATE); SetWindowPos(tst,HWND_TOPMOST,0,0,0,0,SWP_NOMOVE|SWP_NOSIZE|SWP_NOACTIVATE); } if(t0&&now-t0>5000){ DestroyWindow(tst); tst=NULL; } }
        BOOL want=fp==pid&&now-hold>300;
        if(want!=hk){ for(int i=1;i<=8;i++) if(want) RegisterHotKey(NULL,i,MOD_NOREPEAT,VK_F1+i-1); else UnregisterHotKey(NULL,i); hk=want; }
        if(com){
            BOOL ff=fp==pid&&(GetAsyncKeyState(VK_SPACE)&0x8000);
            if(!ready&&now-look>1000){ look=now; vol_find(pid); if(nvol){ ready=TRUE; vol_mute(FALSE); } } // gỡ tắt tiếng còn sót từ lần trước
            if(ff){ up=now; if(!muted){ vol_find(pid); vol_mute(TRUE); muted=TRUE; } }
            else if(muted&&now-up>150){ vol_mute(FALSE); muted=FALSE; }
        }
        // File save vừa đổi và đã yên ít nhất 2 giây: giữ lại một bản.
        if(now-seen>1000){
            seen=now; if(GetFileAttributesExW(sv,GetFileExInfoStandard,&f)){
                if(CompareFileTime(&f.ftLastWriteTime,&cur)){ cur=f.ftLastWriteTime; chg=now; }
                else if(CompareFileTime(&cur,&done)&&now-chg>=2000){
                    if(backup(rom)!=BK_FAIL){ done=cur; told=FALSE; }
                    else { seen=now; if(!told){ told=TRUE; notice(&tst,&t0,L"Không sao lưu được save, kiểm tra ổ đĩa còn chỗ"); } }
                }
            }
        }
    }
    if(tst) DestroyWindow(tst);
    if(hk) for(int i=1;i<=8;i++) UnregisterHotKey(NULL,i);
    if(com){ if(muted) vol_mute(FALSE); vol_free(); CoUninitialize(); }
}

// Dọn file tạm của chính launcher nếu lần trước bị tắt ngang.
static void clean_temp(void){
    static const wchar_t *const T[]={L"~rom_tam.tmp",L"~chep_tam.tmp",L"~ghi_thu.tmp"}; wchar_t p[MAXP],q[MAXP]; for(int i=0;i<3;i++){ join(p,root,T[i]); DeleteFileW(p); }
    join(q,root,L"GSDD_VietHoa*.tmp"); WIN32_FIND_DATAW fd; HANDLE h=FindFirstFileW(q,&fd); if(h==INVALID_HANDLE_VALUE) return;
    do{ join(p,root,fd.cFileName); DeleteFileW(p); }while(FindNextFileW(h,&fd));
    FindClose(h);
}

#ifndef GSDD_TEST
int WINAPI WinMain(HINSTANCE a,HINSTANCE b,LPSTR c,int d){
    (void)a;(void)b;(void)c;(void)d; SetDefaultDllDirectories(LOAD_LIBRARY_SEARCH_SYSTEM32);
    DWORD n=GetModuleFileNameW(NULL,root,MAXP); if(!n||n>=190){ root[0]=0; msg(MB_ICONERROR,L"Đường dẫn tới thư mục này quá dài. Hãy chép nó ra Desktop rồi mở lại."); return 1; }
    *wcsrchr(root,L'\\')=0; SetCurrentDirectoryW(root);
    HANDLE mx=CreateMutexW(NULL,TRUE,L"GSDD_VH_Launcher"); if(mx&&GetLastError()==ERROR_ALREADY_EXISTS){
        HWND o=FindWindowW(L"gsddlauncher",NULL); if(o){ ShowWindow(o,SW_RESTORE); SetForegroundWindow(o); }
        else msg(MB_ICONINFORMATION,L"Game đang chạy.\n\nMuốn đổi kiểu màn hình, cheat hoặc save, hãy lưu và tắt game trước.");
        return 0; }
    clean_temp(); wchar_t t[MAXP]; join(t,root,L"~ghi_thu.tmp");
    if(!write_atomic(t,"x",1,TRUE)){ msg(MB_ICONERROR,L"Không ghi được vào thư mục này:\n%ls\n\nHãy giải nén ra Desktop hoặc ổ D: rồi mở lại. Đừng chạy ngay trong file zip.",root); return 1; }
    DeleteFileW(t);
    wchar_t rom[MAXP]=L"",exe[MAXP]; join(exe,root,L"melonDS\\melonDS.exe");
    if(!isfile(exe)){ msg(MB_ICONERROR,L"Thiếu file melonDS\\melonDS.exe.\n\nHãy giải nén lại toàn bộ thư mục từ file zip."); return 1; }
    if(game_running()){ msg(MB_ICONINFORMATION,L"melonDS trong thư mục này đang chạy.\n\nHãy lưu và tắt game trước, để tránh ghi đè save."); return 0; }
    xz_crc32_init(); xz_crc64_init();
    if(!ensure_config()){ msg(MB_ICONERROR,L"Không đọc hoặc ghi được cài đặt:\nmelonDS\\portable\\melonDS.toml\n\nHãy đóng chương trình đang mở file này rồi thử lại."); return 1; }
    if(!launcher(rom)) return 0;
    int nc=cheats_active(rom); static wchar_t cmd[MAXP*3]; const wchar_t *name=base(rom);
    for(const wchar_t *q=name;*q;q++) if(*q>126){ msg(MB_ICONWARNING,L"Tên file game có dấu nên melonDS không mở được:\n%ls\n\nHãy đổi tên file thành không dấu rồi mở lại.",name); return 1; }
    // Truyền tên file tương đối: melonDS không mở được đường dẫn đầy đủ có dấu tiếng Việt.
    _snwprintf(cmd,MAXP*3-1,L"\"%ls\" -f \"%ls\"",exe,name);
    STARTUPINFOW si={sizeof si}; PROCESS_INFORMATION pi;
    if(!CreateProcessW(exe,cmd,NULL,NULL,FALSE,0,NULL,root,&si,&pi)){ msg(MB_ICONERROR,L"Không mở được melonDS (lỗi %lu).\n\nHãy giải nén lại bộ cài từ file zip rồi thử lại.",GetLastError()); return 1; }
    CloseHandle(pi.hThread); game_loop(pi.hProcess,pi.dwProcessId,nc,rom); CloseHandle(pi.hProcess);
    n=(DWORD)backup(rom);
    if(n==BK_FAIL) msg(MB_ICONWARNING,L"Chưa sao lưu được save của lần chơi này.\n\nSave chính vẫn nằm trong thư mục Save. Hãy kiểm tra ổ đĩa còn chỗ trống, và chép thư mục Save ra chỗ khác cho chắc.");
    else if(n==BK_BAD) msg(MB_ICONWARNING,L"File save có vẻ đã hỏng sau lần chơi này.\n\nHãy mở lại launcher, vào \"Save và sao lưu\" để khôi phục bản gần nhất.");
    return 0;
}
#endif
