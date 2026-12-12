// Offline x86 benchmark. Run in an isolated folder beside the matching helper and runtime.
#include "../svr_dlaa.h"
#include <wrl/client.h>
#include <chrono>
#include <vector>

using Microsoft::WRL::ComPtr;
namespace aa=svr_dlaa;
using Clock=std::chrono::steady_clock;
static bool Locate(wchar_t* host,wchar_t* dir) noexcept {
    return GetFullPathNameW(L"d2vr_dlss_host64.exe",MAX_PATH,host,nullptr)>0 &&
           GetCurrentDirectoryW(MAX_PATH,dir)>0 && GetFileAttributesW(host)!=INVALID_FILE_ATTRIBUTES;
}
int main(){
    constexpr UINT w=960,h=1080;
    ComPtr<ID3D11Device> dev;
    ComPtr<ID3D11DeviceContext> ctx;
    if(FAILED(D3D11CreateDevice(nullptr,D3D_DRIVER_TYPE_HARDWARE,nullptr,0,nullptr,0,
              D3D11_SDK_VERSION,&dev,nullptr,&ctx)))return 1;
    std::vector<unsigned> pixels(2*w*h);
    for(UINT y=0;y<h;++y)for(UINT x=0;x<2*w;++x)
        pixels[y*w*2+x]=0xff000000u|((x<w?40u:210u)<<16)|((30+180*y/h)<<8)|(30+180*(x%w)/w);
    D3D11_TEXTURE2D_DESC desc{};
    desc.Width=2*w;desc.Height=h;desc.Format=DXGI_FORMAT_B8G8R8A8_UNORM;
    desc.SampleDesc.Count=desc.MipLevels=desc.ArraySize=1;desc.BindFlags=D3D11_BIND_SHADER_RESOURCE;
    D3D11_SUBRESOURCE_DATA init{pixels.data(),8*w,0};
    ComPtr<ID3D11Texture2D> tex,stage;
    ComPtr<ID3D11ShaderResourceView> source;
    if(FAILED(dev->CreateTexture2D(&desc,&init,&tex))||FAILED(dev->CreateShaderResourceView(tex.Get(),nullptr,&source)))return 2;
    desc.Format=DXGI_FORMAT_B8G8R8A8_UNORM;desc.BindFlags=0;desc.Usage=D3D11_USAGE_STAGING;desc.CPUAccessFlags=D3D11_CPU_ACCESS_READ;
    if(FAILED(dev->CreateTexture2D(&desc,nullptr,&stage)))return 3;
    ComPtr<ID3D11Query> query;
    D3D11_QUERY_DESC qd{D3D11_QUERY_EVENT,0};
    if(FAILED(dev->CreateQuery(&qd,&query)))return 4;
    auto drain=[&](){
        ctx->End(query.Get());ctx->Flush();
        const auto limit=GetTickCount64()+5000;
        HRESULT hr;
        while((hr=ctx->GetData(query.Get(),nullptr,0,0))==S_FALSE&&GetTickCount64()<limit)Sleep(0);
        return hr==S_OK;
    };
    aa::Frame pred{};
    pred.time=1000000000;
    for(int e=0;e<2;++e){
        pred.eyes[e].orientation={0,0,0,1};
        pred.eyes[e].fov={e?-.78f:-.85f,e?.85f:.78f,.8f,-.8f};
    }
    aa::enabled=true;
    aa::EyeDlaa pass(Locate);
    ID3D11Texture2D* result=nullptr;
    auto frame=[&](int n){
        pred.time+=11111111;
        const float a=.19f*std::sin(n*.06f);
        pred.tracked=n!=75;
        pred.eyes[0].center={.4f+a,.5f};
        pred.eyes[1].center={.6f+a,.5f};
        result=pass.Apply(dev.Get(),ctx.Get(),tex.Get(),w*2,h,pred);
        return result&&result!=tex.Get();
    };
    for(bool high:{true,false})for(int area:{0,20,42,60,0}){
        aa::highPreset=high;aa::foveated=area!=0;aa::area=area;
        if(!frame(0)&&aa::state==aa::Failed)return 5;
        Sleep(370); // settle the live control before measuring
        const auto deadline=GetTickCount64()+15000;
        while(!frame(0)){
            if(aa::state==aa::Failed||GetTickCount64()>deadline)return 6;
            Sleep(5);
        }
        Clock::time_point start{};
        for(int n=-12;n<64;++n){
            if(!n){if(!drain())return 7;start=Clock::now();}
            if(!frame(n)||aa::gazeActive.load()!=(area!=0))return 8;
        }
        if(!drain())return 9;
        const auto ms=std::chrono::duration<double,std::milli>(Clock::now()-start).count()/64;
        int bad=0;
        for(int n:{63,75}){
            if(n==75&&(!frame(n)||aa::gazeActive.load()))return 10;
            ctx->CopyResource(stage.Get(),result);
            D3D11_MAPPED_SUBRESOURCE map{};
            if(FAILED(ctx->Map(stage.Get(),0,D3D11_MAP_READ,0,&map)))return 11;
            for(UINT y=1;y<h;y+=53)for(UINT e=0;e<2;++e)for(UINT x=0;x<w;x+=37){
                auto* pixel=static_cast<unsigned char*>(map.pData)+map.RowPitch*y+4*(e*w+x);
                if(std::abs(pixel[2]-(e?210:40))>15||std::abs(pixel[1]-int(30+180*y/h))>15||
                   std::abs(pixel[0]-int(30+180*x/w))>15)++bad;
            }
            ctx->Unmap(stage.Get(),0);
        }
        std::printf("preset=%s area=%d pair_ms=%.4f bad=%d\n",high?"K":"F",area,ms,bad);
        std::fflush(stdout);
        if(bad)return 12;
    }
    return 0;
}
