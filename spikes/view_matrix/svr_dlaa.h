#pragma once
// Shared x86 NGX transport and per-eye DLAA window from PreSequelVR 73e44d5.
// Singularity presents BGRA SBS, even for full-frame DLAA. Only real stereo frames
// enter this pass. It has rotational pose guides but no native depth or jitter.
#include <atomic>
#include <wrl/client.h>
#include <d3d11.h>
#include <shlobj.h>
#include <windows.h>
#include <algorithm>
#include <array>
#include <cmath>
#include <cstdint>
#include <cstdio>
#include <cstring>
#include <string>
#include <thread>
#include "dlss/dlss_client.h"
#include "dlss/dlss_gpu.h"
#include "gaze_dlaa.h"

namespace svr_dlaa {

enum State : int { Off, Warmup, Ready, Failed };
inline std::atomic<int> state{Off}, area{42};
inline std::atomic<bool> enabled{}, highPreset{}, foveated{}, gazeActive{};
struct Eye {
    std::array<float,4> orientation{}, fov{};
    gaze_dlaa::Point center{};
};
struct Frame {
    Eye eyes[2]{};
    bool tracked{};
    std::int64_t time{};
};

namespace detail {
inline void RotVec(const std::array<float, 4>& q, float vx, float vy, float vz,
                   float& ox, float& oy, float& oz) noexcept {
    const float tx = 2.0f * (q[1] * vz - q[2] * vy);
    const float ty = 2.0f * (q[2] * vx - q[0] * vz);
    const float tz = 2.0f * (q[0] * vy - q[1] * vx);
    ox = vx + q[3] * tx + (q[1] * tz - q[2] * ty);
    oy = vy + q[3] * ty + (q[2] * tx - q[0] * tz);
    oz = vz + q[3] * tz + (q[0] * ty - q[1] * tx);
}

inline bool LocateHostExe(wchar_t outPath[MAX_PATH], wchar_t outDataDir[MAX_PATH]) noexcept {
    HMODULE self = nullptr;
    GetModuleHandleExW(GET_MODULE_HANDLE_EX_FLAG_FROM_ADDRESS | GET_MODULE_HANDLE_EX_FLAG_UNCHANGED_REFCOUNT,
                       reinterpret_cast<LPCWSTR>(&LocateHostExe), &self);
    wchar_t modDir[MAX_PATH]{};
    GetModuleFileNameW(self, modDir, MAX_PATH);
    if (wchar_t* sl = wcsrchr(modDir, L'\\')) *(sl + 1) = L'\0';

    if (!self || !modDir[0]) return false;
    if (_snwprintf_s(outPath, MAX_PATH, _TRUNCATE, L"%ssvr_dlss\\d2vr_dlss_host64.exe",modDir)<0 ||
        GetFileAttributesW(outPath)==INVALID_FILE_ATTRIBUTES) return false;
    wchar_t localApp[MAX_PATH]{};
    if (FAILED(SHGetFolderPathW(nullptr,CSIDL_LOCAL_APPDATA,nullptr,SHGFP_TYPE_CURRENT,localApp)))return false;
    if (_snwprintf_s(outDataDir,MAX_PATH,_TRUNCATE,L"%s\\SingularityVR-DLAA",localApp)<0)return false;
    return CreateDirectoryW(outDataDir,nullptr)||GetLastError()==ERROR_ALREADY_EXISTS;
}
} // namespace detail

class EyeDlaa {
public:
    using Locator = decltype(&detail::LocateHostExe);
    explicit EyeDlaa(Locator locate=&detail::LocateHostExe) noexcept : locate_(locate) {}
    ~EyeDlaa() { Close(); }
    EyeDlaa(const EyeDlaa&) = delete;
    EyeDlaa& operator=(const EyeDlaa&) = delete;

    ID3D11Texture2D* Apply(
        ID3D11Device* device,
        ID3D11DeviceContext* context,
        ID3D11Texture2D* source,
        unsigned sbsW,
        unsigned sbsH,
        const Frame& pred) noexcept {
        const bool havePred=pred.time>0;
        const bool en = enabled.load(std::memory_order_relaxed);
        if (!en) {
            gazeActive.store(false);
            if (state.load(std::memory_order_relaxed) == Failed) {
                state.store(Off, std::memory_order_release);
            }
            hist_[0].valid = hist_[1].valid = false;
            return source;
        }
        if (!device || !context || !source || sbsW < 128u || (sbsW & 1u) != 0u || sbsH < 64u) {
            return source;
        }

        const int curState = state.load(std::memory_order_acquire);
        if (curState == Failed || guidesFailed_) return source;

        const unsigned eyeW = sbsW / 2u;
        const unsigned eyeH = sbsH;
        const int wantPreset = highPreset.load(std::memory_order_relaxed) ? 11 : 6; // 11 = K (High), 6 = F (Low)

        if (curState == Warmup) return source;
        const ULONGLONG nowMs = GetTickCount64();
        // Keep the existing feature alive while the user holds the area button.
        const int requested = foveated.load() ? std::clamp(area.load(),20,60) : 0;
        if (pendingArea_ != requested) { pendingArea_=requested; changedAt_=nowMs; }
        if (curState == Off || nowMs-changedAt_ >= 350) activeArea_=requested;
        const bool cropped = activeArea_ != 0;
        const bool tracked = cropped && havePred && pred.tracked;
        gazeActive.store(tracked);
        gaze_dlaa::Window roi[2]{};
        for (int e=0;e<2;++e) {
            if (!cropped) { roi[e].w=eyeW; roi[e].h=eyeH; continue; }
            const auto center=tracked ? pred.eyes[e].center : gaze_dlaa::Point{};
            roi[e]=gaze_dlaa::Place(eyeW,eyeH,center,hist_[e].window,!hist_[e].valid,activeArea_);
        }
        if (curState == Off || !client_.running() || builtEyeW_ != roi[0].w || builtEyeH_ != roi[0].h || builtPreset_ != wantPreset) {
            hist_[0].valid=hist_[1].valid=false;
            StartAsyncBuild(device, roi[0].w, roi[0].h, wantPreset);
            return source;
        }

        D3D11_TEXTURE2D_DESC td{};
        source->GetDesc(&td);
        if(td.Width!=sbsW || td.Height!=sbsH || td.SampleDesc.Count!=1 ||
           td.Format!=DXGI_FORMAT_B8G8R8A8_UNORM)return source;
        // A shared D3D9 surface need not expose an SRV. Take one owned snapshot.
        if(!snapshot_ || snapshotW_!=sbsW || snapshotH_!=sbsH){
            snapshot_.Reset(); scene_.Reset();
            td.MiscFlags=td.CPUAccessFlags=0;td.Usage=D3D11_USAGE_DEFAULT;
            td.BindFlags=D3D11_BIND_SHADER_RESOURCE;
            if(FAILED(device->CreateTexture2D(&td,nullptr,&snapshot_))||
               FAILED(device->CreateShaderResourceView(snapshot_.Get(),nullptr,&scene_))){
                snapshot_.Reset();state.store(Failed);return source;
            }
            snapshotW_=sbsW;snapshotH_=sbsH;
        }
        context->CopyResource(snapshot_.Get(),source);
        auto* srcTex=snapshot_.Get();

        if (!EnsureGuides(device)) {
            guidesFailed_ = true;
            state.store(Failed, std::memory_order_release);
            return source;
        }

        d2vr::dlss::GuideParams gp[2]{};
        std::array<float, 4> curQ[2]{{0.0f, 0.0f, 0.0f, 1.0f}, {0.0f, 0.0f, 0.0f, 1.0f}};
        float tanH[2]{1.0f, 1.0f};
        float tanV[2]{1.0f, 1.0f};
        for (int e = 0; e < 2; ++e) {
            ID3D11Texture2D* dstColor = client_.color_input_texture(e);
            if (!dstColor) {
                return source;
            }
            const auto& box=roi[e];
            const UINT x=static_cast<UINT>(e)*eyeW+box.x;
            const D3D11_BOX eyeBox{x,box.y,0u,x+box.w,box.y+box.h,1u};
            context->CopySubresourceRegion(dstColor, 0, 0, 0, 0, srcTex, 0, &eyeBox);

            if (havePred) {
                const auto& pe = pred.eyes[e];
                curQ[e] = pe.orientation;
                const float wTan = std::tan(pe.fov[1]) - std::tan(pe.fov[0]);
                const float hTan = std::tan(pe.fov[2]) - std::tan(pe.fov[3]);
                if (std::isfinite(wTan) && wTan > 0.2f) tanH[e] = 0.5f * wTan;
                if (std::isfinite(hTan) && hTan > 0.2f) tanV[e] = 0.5f * hTan;
            }

            gp[e].w=box.w; gp[e].h=box.h;
            gp[e].fullW=eyeW; gp[e].fullH=eyeH;
            gp[e].originX=box.x; gp[e].originY=box.y;
            gp[e].deltaX=box.dx; gp[e].deltaY=box.dy;
            gp[e].tanH = tanH[e];
            gp[e].tanV = tanV[e];
            gp[e].prevTanH = hist_[e].valid ? hist_[e].tanH : tanH[e];
            gp[e].prevTanV = hist_[e].valid ? hist_[e].tanV : tanV[e];
            gp[e].historyValid = !box.reset && hist_[e].valid && havePred && (nowMs - hist_[e].tickMs < 250ULL);
            gp[e].historyValid = gp[e].historyValid && pred.time>hist_[e].poseTime;
            if (gp[e].historyValid) {
                float fp[3]{}, rp[3]{}, up[3]{}, fc[3]{}, rc[3]{}, uc[3]{};
                detail::RotVec(hist_[e].q, 0.0f, 0.0f, -1.0f, fp[0], fp[1], fp[2]);
                detail::RotVec(hist_[e].q, 1.0f, 0.0f,  0.0f, rp[0], rp[1], rp[2]);
                detail::RotVec(hist_[e].q, 0.0f, 1.0f,  0.0f, up[0], up[1], up[2]);
                detail::RotVec(curQ[e],    0.0f, 0.0f, -1.0f, fc[0], fc[1], fc[2]);
                detail::RotVec(curQ[e],    1.0f, 0.0f,  0.0f, rc[0], rc[1], rc[2]);
                detail::RotVec(curQ[e],    0.0f, 1.0f,  0.0f, uc[0], uc[1], uc[2]);
                auto dot3 = [](const float a[3], const float b[3]) noexcept {
                    return a[0] * b[0] + a[1] * b[1] + a[2] * b[2];
                };
                gp[e].prevFromCur.m[0][0] = dot3(fp, fc); gp[e].prevFromCur.m[0][1] = dot3(fp, rc); gp[e].prevFromCur.m[0][2] = dot3(fp, uc);
                gp[e].prevFromCur.m[1][0] = dot3(rp, fc); gp[e].prevFromCur.m[1][1] = dot3(rp, rc); gp[e].prevFromCur.m[1][2] = dot3(rp, uc);
                gp[e].prevFromCur.m[2][0] = dot3(up, fc); gp[e].prevFromCur.m[2][1] = dot3(up, rc); gp[e].prevFromCur.m[2][2] = dot3(up, uc);
            }
        }

        char why[256]{};
        d2vr::dlss::EyeInputs in[2]{};
        for (int e = 0; e < 2; ++e) {
            in[e].color = client_.color_input_texture(e);
            in[e].reset = !gp[e].historyValid;
            in[e].mvSign = 1.0f;
            in[e].frameTimeMs = gp[e].historyValid ? static_cast<float>((std::max<ULONGLONG>)(1ULL, nowMs - hist_[e].tickMs)) : 11.1f;
            in[e].fovY = 2.0f * std::atan(tanV[e] * (float(roi[e].h)/eyeH));
            in[e].metersPerUnit = 1.0f;
        }

        for (int e = 0; e < 2; ++e) {
            if (!guides_.run(device, context, gp[e], why, sizeof(why))) return source;
            in[e].depth = guides_.depth();
            in[e].motion = guides_.motion();
            if (!client_.stage_guides(context,e,in[e])) return source;
        }
        if (!client_.evaluate_pair(context,in,why,sizeof(why))) {
            state.store(Failed, std::memory_order_release);
            return source;
        }

        if (!EnsureOutSbs(device,eyeW,eyeH,td.Format)) return source;
        {
            if ((!outRtv_ && FAILED(device->CreateRenderTargetView(outSbs_,nullptr,&outRtv_))) ||
                !guides_.compose(context,outRtv_,scene_.Get(),client_.output(0),client_.output(1),gp,in[0].jitterX,in[0].jitterY)) {
                state.store(Failed,std::memory_order_release);
                return source;
            }
        }
        for (int e=0;e<2;++e) {
            hist_[e].window=roi[e];
            hist_[e].valid = havePred;
            hist_[e].poseTime = pred.time;
            hist_[e].q = curQ[e];
            hist_[e].tanH = tanH[e];
            hist_[e].tanV = tanV[e];
            hist_[e].tickMs = nowMs;
        }
        return outSbs_;
    }

    void Close() noexcept {
        JoinWorker();
        snapshot_.Reset();scene_.Reset();
        ReleaseResources();
        guides_.shutdown();
        guidesReady_ = false;
        guidesFailed_ = false;
        client_.stop();
        builtEyeW_ = builtEyeH_ = 0;
        builtPreset_ = -1;
        state.store(Off, std::memory_order_release);

    }

private:
    Microsoft::WRL::ComPtr<ID3D11Texture2D> snapshot_;
    Microsoft::WRL::ComPtr<ID3D11ShaderResourceView> scene_;
    unsigned snapshotW_{},snapshotH_{};
    Locator locate_;
    int activeArea_{}, pendingArea_{};
    ULONGLONG changedAt_{};
    ID3D11RenderTargetView* outRtv_{};
    struct EyeHistory {
        gaze_dlaa::Window window{};
        std::int64_t poseTime{};
        bool valid{false};
        std::array<float, 4> q{0.0f, 0.0f, 0.0f, 1.0f};
        float tanH{1.0f}, tanV{1.0f};
        ULONGLONG tickMs{0};
    };

    void JoinWorker() noexcept {
        if (worker_.joinable()) worker_.join();
    }

    void ReleaseResources() noexcept {
        for (int e = 0; e < 2; ++e) {
            hist_[e] = EyeHistory{};
        }
        if (outRtv_) { outRtv_->Release(); outRtv_=nullptr; }
        if (outSbs_) { outSbs_->Release(); outSbs_ = nullptr; }
        outSbsW_ = outSbsH_ = 0;
        outSbsFmt_ = DXGI_FORMAT_UNKNOWN;
    }

    bool EnsureGuides(ID3D11Device* device) noexcept {
        if (guidesReady_) return true;
        char why[256]{};
        if (!guides_.init(device, why, sizeof(why))) return false;
        guidesReady_ = true;
        return true;
    }

    bool EnsureOutSbs(ID3D11Device* device, unsigned eyeW, unsigned eyeH, DXGI_FORMAT fmt) noexcept {
        if (outSbs_ && outSbsW_ == eyeW && outSbsH_ == eyeH && outSbsFmt_ == fmt) {
            return true;
        }
        ReleaseResources();
        D3D11_TEXTURE2D_DESC td{};
        td.Width = eyeW * 2u;
        td.Height = eyeH;
        td.MipLevels = 1;
        td.ArraySize = 1;
        td.Format = fmt;
        td.SampleDesc.Count = 1;
        td.Usage = D3D11_USAGE_DEFAULT;
        td.BindFlags = D3D11_BIND_SHADER_RESOURCE | D3D11_BIND_RENDER_TARGET;
        if (FAILED(device->CreateTexture2D(&td, nullptr, &outSbs_)) || !outSbs_) {
            if (outSbs_) { outSbs_->Release(); outSbs_ = nullptr; }
            outSbsW_ = outSbsH_ = 0;
            outSbsFmt_ = DXGI_FORMAT_UNKNOWN;
            return false;
        }
        outSbsW_ = eyeW;
        outSbsH_ = eyeH;
        outSbsFmt_ = fmt;
        return true;
    }

    void StartAsyncBuild(ID3D11Device* device, unsigned eyeW, unsigned eyeH, int preset) noexcept {
        JoinWorker();
        wchar_t hostExe[MAX_PATH]{}, dataDir[MAX_PATH]{};
        if (!locate_(hostExe, dataDir)) {
            state.store(Failed, std::memory_order_release);
            return;
        }
        device->AddRef();
        state.store(Warmup, std::memory_order_release);
        std::wstring hostStr(hostExe);
        std::wstring dataStr(dataDir);
        worker_ = std::thread([this, device, eyeW, eyeH, preset, hostStr, dataStr]() noexcept {
            char why[256]{};
            bool ok = true;
            if (!client_.running()) {
                d2vr::dlss::StartParams sp{};
                sp.hostExe = hostStr.c_str();
                sp.dataDir = dataStr.c_str();
                sp.backend = 0;
                ok = client_.start(device, sp, why, sizeof(why));
            }
            if (ok) ok = client_.build(0, eyeW, eyeH, eyeW, eyeH, DXGI_FORMAT_B8G8R8A8_UNORM, preset, why, sizeof(why));
            if (ok) ok = client_.build(1, eyeW, eyeH, eyeW, eyeH, DXGI_FORMAT_B8G8R8A8_UNORM, preset, why, sizeof(why));
            device->Release();
            if (!ok) {
                state.store(Failed, std::memory_order_release);
                return;
            }
            builtEyeW_ = eyeW;
            builtEyeH_ = eyeH;
            builtPreset_ = preset;
            state.store(Ready, std::memory_order_release);
        });
    }

    d2vr::dlss::Client client_;
    d2vr::dlss::GuideGpu guides_;
    bool guidesReady_{false};
    bool guidesFailed_{false};
    std::thread worker_;
    unsigned builtEyeW_{0}, builtEyeH_{0};
    int builtPreset_{-1};
    ID3D11Texture2D* outSbs_{};
    unsigned outSbsW_{0}, outSbsH_{0};
    DXGI_FORMAT outSbsFmt_{DXGI_FORMAT_UNKNOWN};
    EyeHistory hist_[2]{};
};

} // namespace svr_dlaa
