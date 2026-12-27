#pragma once

namespace lasersight {
enum Style { Beam, Thin, Dot };

constexpr Style ReadStyle(int value) {
    return value == Thin ? Thin : value == Dot ? Dot : Beam;
}

constexpr int StepMode(bool enabled, Style style, int direction) {
    const int current = enabled ? 1 + style : 0;
    return (current + (direction < 0 ? 3 : 1)) % 4;
}

// The sight belongs to a gun in the hand, never to a holstered or hidden one.
constexpr bool WeaponReady(bool presented, bool holstered) {
    return presented && !holstered;
}

constexpr float BeamHalfWidth(float eyeWidth, Style style) {
    const float width = eyeWidth * .0015f + .5f;
    return style == Thin ? width * .5f : width;
}

// Keep the full marker inside its own eye in the packed stereo backbuffer.
constexpr bool DotFits(float x, float y, float radius, float left, float top,
                       float right, float bottom) {
    return x - radius >= left && x + radius <= right &&
        y - radius >= top && y + radius <= bottom;
}
}
