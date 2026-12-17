#define NOMINMAX
#include <windows.h>
#include <commctrl.h>
#include <mfapi.h>
#include <mfplay.h>
#include <shellapi.h>
#include <filesystem>
#include <algorithm>
#include "edit.hpp"
using std::wstring;
namespace fs=std::filesystem;
struct Preset {const wchar_t* name; int w,h;};
constexpr Preset presets[]={ {L"原比例 · 不拉伸",0,0},{L"16:9   1920 × 1080",1920,1080},{L"16:9   1280 × 720",1280,720},{L"4:3   1440 × 1080",1440,1080},{L"16:10   1920 × 1200",1920,1200},{L"1:1   1080 × 1080",1080,1080},{L"9:16   1080 × 1920",1080,1920}};
HWND root,ui[20];
HFONT font;
IMFPMediaPlayer* player=nullptr;
Edit edit{0};
Ms length=0,pos=0;
SIZE nativeSize{16,9};
fs::path source,output;
HANDLE job=nullptr;
int preset=0;
ULONGLONG seekUntil=0;
void label(int id,const wstring& text){SetWindowTextW(ui[id],text.c_str());}
void selection(){label(10,L"入点   "+stamp(edit.start())+L"      出点   "+stamp(edit.end())+L"      选段   "+stamp(edit.duration()));}
void clockText(){label(11,stamp(pos)+L"  /  "+stamp(length));}
void layout(){
    RECT r;GetClientRect(root,&r);
    int w=r.right,h=r.bottom,y=h-170;
    if(w<700||h<360)return;
    auto move=[](int id,int x,int y,int w,int h){MoveWindow(ui[id],x,y,w,h,TRUE);};
    auto p=presets[preset];
    double ratio=p.w?double(p.w)/p.h:double(nativeSize.cx)/nativeSize.cy;
    int vw=std::min(w-40,int((y-24)*ratio+.5)),vh=int(vw/ratio+.5);
    move(13,(w-vw)/2,(y-vh)/2,vw,vh);
    if(player)player->UpdateVideo();
    move(9,16,y,w-32,30);move(11,22,y+35,274,26);move(10,300,y+35,w-310,26);
    int x=20;
    for(int i:{1,2,6,3,4,8}){move(i,x,y+70,86,35);x+=91;}
    move(5,x+3,y+71,190,280);move(7,w-131,y+69,110,38);move(12,22,y+123,w-44,32);
}
void seek(Ms t){
    if(!player)return;
    pos=std::clamp(t,0LL,length);
    PROPVARIANT v{};v.vt=VT_I8;v.hVal.QuadPart=pos*10000;
    if(FAILED(player->SetPosition(GUID_NULL,&v)))label(12,L"无法跳转到这个位置");
    seekUntil=GetTickCount64()+180;
    clockText();SendMessage(ui[9],TBM_SETPOS,TRUE,pos);
}
void releasePlayer(){
    if(player){player->Shutdown();player->Release();player=nullptr;}
}
void openClip(fs::path path){
    if(job)return;
    releasePlayer();source=fs::absolute(path);length=pos=0;edit=Edit(0);selection();clockText();
    SetWindowText(root,(source.filename().wstring()+L"  —  AgCut").c_str());
    HRESULT hr=MFPCreateMediaPlayer(source.c_str(),FALSE,(MFP_CREATION_OPTIONS)0,nullptr,ui[13],&player);
    if(FAILED(hr)){releasePlayer();label(12,L"无法打开视频，请检查格式。");return;}
    seekUntil=GetTickCount64()+8000;
    label(12,L"正在读取视频…");
}
void ready(){
    PROPVARIANT v{};SIZE size{},ar{};
    HRESULT d=player->GetDuration(GUID_NULL,&v);
    HRESULT s=player?player->GetNativeVideoSize(&size,&ar):E_FAIL;
    if(FAILED(d)||FAILED(s)||v.hVal.QuadPart<10000||size.cy<=0){
        if(GetTickCount64()<seekUntil)return;
        wchar_t error[256];swprintf(error,256,L"无法预览：时长 %08lx 尺寸 %08lx",d,s);
        releasePlayer();label(12,error);return;
    }
    length=v.hVal.QuadPart/10000;edit=Edit(length);
    nativeSize=ar.cx>0&&ar.cy>0?ar:size;
    player->SetAspectRatioMode(0);
    SendMessage(ui[9],TBM_SETRANGEMAX,TRUE,length);layout();selection();seek(0);
    label(12,std::to_wstring(size.cx)+L" × "+std::to_wstring(size.cy)+L"    ·    空格播放    左右微调    I / O 标记    非原比例将拉伸铺满");
}
void exportClip(){
    if(job||!length)return;
    auto p=presets[preset];
    for(int n=1;;++n){
        output=source.parent_path()/(source.stem().wstring()+L"_AgCut_"+std::to_wstring(n)+L".mp4");
        if(GetFileAttributesW(output.c_str())==INVALID_FILE_ATTRIBUTES)break;
    }
    wstring args=L"ffmpeg.exe -nostdin -n -ss "+stamp(edit.start())+L" -i \""+source.wstring()+L"\" -t "+stamp(edit.duration())+L" -map 0:v:0 -map 0:a:0? ";
    if(p.w)args+=L"-vf "+stretch(p.w,p.h);
    args+=L" -c:v libx264 -preset fast -crf 18 -pix_fmt yuv420p -c:a aac -b:a 192k -movflags +faststart \""+output.wstring()+L"\"";
    STARTUPINFO si{};si.cb=sizeof(si);PROCESS_INFORMATION pi{};
    wchar_t exe[32768];DWORD count=SearchPathW(nullptr,L"ffmpeg.exe",nullptr,32768,exe,nullptr);
    if(!count||count>=32768||!CreateProcessW(exe,args.data(),nullptr,nullptr,FALSE,CREATE_NO_WINDOW,nullptr,nullptr,&si,&pi)){
        label(12,L"无法启动 FFmpeg，请检查 PATH。");return;
    }
    CloseHandle(pi.hThread);job=pi.hProcess;
    for(int i:{1,3,4,5,7,8})EnableWindow(ui[i],FALSE);
    label(12,L"正在导出到原视频目录，请稍候…");
}
void tick(){
    if(job&&WaitForSingleObject(job,0)==WAIT_OBJECT_0){
        DWORD code=1;GetExitCodeProcess(job,&code);CloseHandle(job);job=nullptr;
        for(int i:{1,3,4,5,7,8})EnableWindow(ui[i],TRUE);
        label(12,code?L"导出失败，请检查磁盘空间、编码格式和目录权限。":L"完成    ·    "+output.wstring());
    }
    if(player&&!length)ready();
    if(!length||GetTickCount64()<seekUntil)return;
    PROPVARIANT v{};
    if(SUCCEEDED(player->GetPosition(GUID_NULL,&v))){
        pos=std::clamp(v.hVal.QuadPart/10000,0LL,length);clockText();
        SendMessage(ui[9],TBM_SETPOS,TRUE,pos);
    }
    MFP_MEDIAPLAYER_STATE state{};player->GetState(&state);
    label(2,state==MFP_MEDIAPLAYER_STATE_PLAYING?L"暂停":L"播放");
}
void action(int id){
    if(!IsWindowEnabled(ui[id]))return;
    if(id==1){
        wchar_t path[32768]{};OPENFILENAME dialog{};dialog.lStructSize=sizeof(dialog);dialog.hwndOwner=root;dialog.lpstrFile=path;dialog.nMaxFile=32768;
        dialog.lpstrFilter=L"视频\0*.mp4;*.mov;*.mkv;*.avi;*.wmv;*.m4v;*.webm\0所有文件\0*.*\0";dialog.Flags=OFN_FILEMUSTEXIST|OFN_NOCHANGEDIR;
        if(GetOpenFileName(&dialog))openClip(path);
    }
    if(!length)return;
    switch(id){
    case 2:{MFP_MEDIAPLAYER_STATE state{};player->GetState(&state);
        if(state==MFP_MEDIAPLAYER_STATE_PLAYING)player->Pause();else{if(pos>=length)seek(0);player->Play();}break;}
    case 3:if(!edit.markIn(pos))MessageBeep(MB_ICONWARNING);break;
    case 4:if(!edit.markOut(pos))MessageBeep(MB_ICONWARNING);break;
    case 6:seek(pos+1000);break;
    case 7:exportClip();break;
    case 8:edit=Edit(length);break;
    }
    selection();
}
LRESULT CALLBACK events(HWND hwnd,UINT msg,WPARAM w,LPARAM l){
    switch(msg){
    case WM_GETMINMAXINFO:reinterpret_cast<MINMAXINFO*>(l)->ptMinTrackSize={940,550};return 0;
    case WM_SIZE:if(ui[13])layout();return 0;
    case WM_TIMER:tick();return 0;
    case WM_DROPFILES:{auto drop=(HDROP)w;wchar_t path[32768]{};DragQueryFile(drop,0,path,32768);DragFinish(drop);openClip(path);return 0;}
    case WM_COMMAND:
        if(LOWORD(w)==5&&HIWORD(w)==CBN_SELCHANGE){preset=SendMessage(ui[5],CB_GETCURSEL,0,0);layout();}
        else if(HIWORD(w)==BN_CLICKED)action(LOWORD(w));
        return 0;
    case WM_HSCROLL:if(length)seek(SendMessage(ui[9],TBM_GETPOS,0,0));return 0;
    case WM_CLOSE:if(job){MessageBox(hwnd,L"请等待导出结束后再关闭。",L"AgCut",MB_OK);return 0;}break;
    case WM_DESTROY:releasePlayer();PostQuitMessage(0);return 0;
    }
    return DefWindowProc(hwnd,msg,w,l);
}
int WINAPI wWinMain(HINSTANCE instance,HINSTANCE,PWSTR,int show){
    CoInitializeEx(nullptr,COINIT_APARTMENTTHREADED);MFStartup(MF_VERSION);InitCommonControls();
    WNDCLASS wc{};wc.lpfnWndProc=events;wc.hInstance=instance;wc.lpszClassName=L"AgCutWindow";wc.hCursor=LoadCursor(nullptr,IDC_ARROW);wc.hbrBackground=GetSysColorBrush(COLOR_BTNFACE);RegisterClass(&wc);
    root=CreateWindow(wc.lpszClassName,L"AgCut",WS_OVERLAPPEDWINDOW|WS_CLIPCHILDREN,CW_USEDEFAULT,CW_USEDEFAULT,1060,740,nullptr,nullptr,instance,nullptr);
    font=CreateFont(-16,0,0,0,400,0,0,0,DEFAULT_CHARSET,0,0,CLEARTYPE_QUALITY,0,L"Microsoft YaHei UI");
    auto add=[&](int i,LPCWSTR type,LPCWSTR title,DWORD style=0){
        ui[i]=CreateWindow(type,title,WS_VISIBLE|WS_CHILD|style,0,0,1,1,root,(HMENU)(INT_PTR)i,instance,nullptr);
        SendMessage(ui[i],WM_SETFONT,(WPARAM)font,TRUE);
    };
    add(1,L"BUTTON",L"打开");add(2,L"BUTTON",L"播放");add(3,L"BUTTON",L"入点 I");add(4,L"BUTTON",L"出点 O");
    add(5,L"COMBOBOX",L"",CBS_DROPDOWNLIST);for(auto p:presets)SendMessage(ui[5],CB_ADDSTRING,0,(LPARAM)p.name);SendMessage(ui[5],CB_SETCURSEL,0,0);
    add(6,L"BUTTON",L"+1 秒");add(7,L"BUTTON",L"导出 MP4",BS_DEFPUSHBUTTON);add(8,L"BUTTON",L"重置");
    add(9,TRACKBAR_CLASS,L"",TBS_NOTICKS);add(10,L"STATIC",L"");add(11,L"STATIC",L"");add(12,L"STATIC",L"拖入视频或点击打开    ·    选择比例即可实时拉伸",SS_PATHELLIPSIS);add(13,L"STATIC",L"",SS_BLACKRECT);
    DragAcceptFiles(root,TRUE);layout();ShowWindow(root,show);SetTimer(root,1,50,nullptr);
    int argc;auto argv=CommandLineToArgvW(GetCommandLineW(),&argc);if(argc>1)openClip(argv[1]);LocalFree(argv);
    MSG m{};while(GetMessage(&m,nullptr,0,0)>0){
        if(m.message==WM_KEYDOWN&&!SendMessage(ui[5],CB_GETDROPPEDSTATE,0,0)){
            if(m.wParam==VK_SPACE||m.wParam=='I'||m.wParam=='O'){if(!(m.lParam&(1<<30)))action(m.wParam==VK_SPACE?2:m.wParam=='I'?3:4);continue;}
            if(m.wParam==VK_LEFT||m.wParam==VK_RIGHT){seek(pos+(m.wParam==VK_LEFT?-100:100));continue;}
        }
        TranslateMessage(&m);DispatchMessage(&m);
    }
    DeleteObject(font);MFShutdown();CoUninitialize();return 0;
}
