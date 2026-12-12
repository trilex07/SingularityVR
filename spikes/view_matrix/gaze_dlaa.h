#pragma once
#include <algorithm>
#include <array>
#include <cmath>
#include <cstdint>

namespace gaze_dlaa {
struct Point { float u = .5f, v = .5f; };
struct Window {
    uint32_t x{}, y{}, w{}, h{};
    float dx{}, dy{};
    bool reset{};
};

// Area is a percentage of one eye, independent of the VRS ring radius.
// Round down to four pixels. Keep the same dimensions while moving gaze.
inline Window Place(uint32_t w, uint32_t h, Point p, Window previous, bool reset, int area = 42) noexcept {
    const double scale = std::sqrt(std::clamp(area, 20, 60) * .01);
    const auto extent = [scale](uint32_t size) { return static_cast<uint32_t>(size * scale) & ~3u; };
    const auto origin = [](float uv, uint32_t size, uint32_t span) {
        const float u = std::isfinite(uv) ? std::clamp(uv, 0.f, 1.f) : .5f;
        return static_cast<uint32_t>(std::clamp(std::round(u * size - .5f * span), 0.f,
                                                static_cast<float>(size - span)));
    };
    Window r{};
    r.w = extent(w);
    r.h = extent(h);
    r.x = origin(p.u, w, r.w);
    r.y = origin(p.v, h, r.h);
    // Previous minus current in window coordinates adds current minus previous origin.
    const float dx = static_cast<float>(r.x) - previous.x;
    const float dy = static_cast<float>(r.y) - previous.y;
    r.reset = reset || previous.w != r.w || previous.h != r.h ||
              std::abs(dx) > r.w * .25f || std::abs(dy) > r.h * .25f;
    if (!r.reset) { r.dx = dx; r.dy = dy; }
    return r;
}

} // namespace gaze_dlaa
