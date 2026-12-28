#pragma once
// Bounded logging for GFx menu render targets (class 2/3). One line per
// (menuClass, backbuffer, rtW x rtH) tuple per process.

#include "pause_menu_space.h"

namespace menumono {

// compose: 0=single full-width, 1=canvas c5 per-eye
// Pure dedupe: remembers every distinct tuple seen (not just the last one).
// 2026-11-07: the previous version kept only the LAST tuple, so the frontend's
// alternating draws (compose 0/1, 1280x720 vs 512x512 targets) logged on nearly
// every draw - 11945 lines in one xrsim menu session, half of the whole log,
// written from the render path. kMaxSeen bounds both memory and output.
struct TraceKey { int menuClass, back, compose; unsigned w, h; };
constexpr int kMaxSeen = 16;
inline bool FirstSighting(TraceKey (&seen)[kMaxSeen], int& count, const TraceKey& k) {
    for (int i = 0; i < count; ++i)
        if (seen[i].menuClass == k.menuClass && seen[i].back == k.back &&
            seen[i].compose == k.compose && seen[i].w == k.w && seen[i].h == k.h)
            return false;
    if (count >= kMaxSeen) return false;   // table full: stay silent rather than spam
    seen[count++] = k;
    return true;
}

// compose: 0=single full-width, 1=canvas c5 per-eye
inline void NoteDraw(int menuClass, bool backbuffer, unsigned rtW, unsigned rtH,
                     unsigned srcW, const float c5[16], int compose) {
    if (menuClass != 2 && menuClass != 3) return;
    static TraceKey seen[kMaxSeen];
    static int count = 0;
    if (!FirstSighting(seen, count, TraceKey{menuClass, backbuffer ? 1 : 0, compose, rtW, rtH}))
        return;
    const bool canvas = pausemenuspace::IsPauseCanvasOrtho(c5);
    Log("menu-mono trace: class=%d target=%s %ux%u sceneW=%u canvasOrtho=%d compose=%d "
        "c5 sx=%.4g ty=%.4g (first sighting %d/%d)",
        menuClass, backbuffer ? "backbuffer" : "offscreen", rtW, rtH, srcW, canvas ? 1 : 0,
        compose, c5[0], c5[13], count, kMaxSeen);
}

}  // namespace menumono
