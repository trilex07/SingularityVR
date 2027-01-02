#include "../profile_panel.h"
#include "../settings_panel.h"
#include <cassert>
#include <cstdio>
#include <filesystem>

int main(){
    using namespace profilepanel;
    namespace fs=std::filesystem;
    wchar_t tmp[MAX_PATH]{},root[MAX_PATH]{};
    assert(GetTempPathW(MAX_PATH,tmp) && GetTempFileNameW(tmp,L"sgp",0,root));
    assert(DeleteFileW(root) && CreateDirectoryW(root,nullptr) && !_wputenv_s(L"LOCALAPPDATA",root));
    const fs::path dir(root),file=dir/L"SingularityVR.ini",shared=dir/L"TrilexVRCore";
    assert(WritePrivateProfileStringW(L"Render",L"TestScale",L"127",file.c_str()));
    assert(txvr::controls::write(txvr::controls::File::Profile,"TXC1:11"));
    const auto headset=txeye::Device::Quest;
    auto& slot=txeye::consent::slots[unsigned(headset)];
    assert(slot.prepare(L"Singularity",headset));
    slot.state.store(txeye::consent::Choice::Pending);
    txeye::panel::current.store(headset);
    bool left=false,swap=false;
    const auto apply=[&](bool a,bool b){left=a;swap=b;};
    Offer p;p.init();assert(p.pending());p.publish(false);
    assert(!p.visible());
    const unsigned eye=p.paint.load();
    assert(!strcmp(Card{eye}.row(2),"Meta Quest Pro"));
    p.drawn.store(eye);
    assert(p.visible() && p.answer(false,file.c_str(),apply));
    assert(slot.read()==txeye::consent::Choice::Local && p.draining && !left && !swap);
    p.hide();p.publish(false);
    p.drawn.store(eye);assert(!p.visible());
    p.drawn.store(p.paint.load());assert(p.visible());
    assert(Card{p.paint.load()}.controls() && (p.paint.load()&Card::Restart));
    assert(!p.input.step(true,0,1,true,false));
    assert(!p.input.step(true,0,1,false,false));
    assert(!p.input.step(true,-1,1,false,false));
    assert(p.input.step(true,0,1,false,true)==false);
    assert(!p.input.step(true,0,1,false,false));
    assert(p.input.step(true,0,1,true,false)==true);
    HANDLE lock=CreateFileW(file.c_str(),GENERIC_READ,FILE_SHARE_READ,nullptr,OPEN_EXISTING,0,nullptr);
    assert(lock!=INVALID_HANDLE_VALUE);
    assert(!p.answer(true,file.c_str(),apply) && !left && !swap && p.shared.pending());
    p.publish(false);assert(p.paint.load()&Card::Error);
    assert(CloseHandle(lock));
    assert(p.answer(true,file.c_str(),apply) && left && swap && !p.pending());
    assert(GetPrivateProfileIntW(L"Input",L"LeftHanded",0,file.c_str())==1);
    assert(GetPrivateProfileIntW(L"Input",L"SwapSticks",0,file.c_str())==1);
    assert(GetPrivateProfileIntW(L"Render",L"TestScale",0,file.c_str())==127);
    Offer next;next.init();assert(!next.pending());
    for(unsigned flags=0;flags<16;++flags){
        const Card c{Card::Controls|(flags<<4)};
        for(int i=0;i<Rows;++i)assert(strlen(c.row(i))<=Columns);
    }
    for(bool dup:{false,true})for(int h:{1080,2160,2688}){
        const auto l=settingspanel::Make(dup?3840:1920,h,dup,Rows,Columns-2,Columns);
        for(int r:{Yes,No})assert(settingspanel::RowAt(l,h,.5f,float(l.y+l.line*(2+r)+4*l.px)/h)==r);
    }
    assert(DeleteFileW(slot.file) && fs::remove(file));
    assert(fs::remove(shared/L"Controls.ini") && fs::remove(shared/L"Controls.txt"));
    assert(fs::remove(shared) && fs::remove(dir));
    puts("Singularity profile menu: stale draw, hand restart, ray/stick, failed save, restart PASS");
}
