#include "../laser_sight.h"
#include <cassert>
#include <cstdio>

int main() {
    using namespace lasersight;
    assert(ReadStyle(-1) == Beam && ReadStyle(3) == Beam);
    assert(ReadStyle(0) == Beam && ReadStyle(1) == Thin && ReadStyle(2) == Dot);
    assert(StepMode(false, Dot, 1) == 1 && StepMode(false, Beam, -1) == 3);
    for (int mode = 1; mode <= 3; ++mode) {
        assert(StepMode(true, ReadStyle(mode - 1), 1) == (mode + 1) % 4);
        assert(StepMode(true, ReadStyle(mode - 1), -1) == mode - 1);
    }
    const float widths[] = {640, 1280, 2232};
    for (const float eyeWidth : widths)
        assert(BeamHalfWidth(eyeWidth, Beam) == BeamHalfWidth(eyeWidth, Thin) * 2);

    assert(DotFits(320, 360, 2, 0, 0, 640, 720));
    assert(DotFits(960, 360, 2, 640, 0, 1280, 720));
    assert(!DotFits(639, 360, 2, 0, 0, 640, 720));
    assert(!DotFits(641, 360, 2, 640, 0, 1280, 720));
    assert(!DotFits(960, 719, 2, 640, 0, 1280, 720));
    assert(WeaponReady(true, false));
    assert(!WeaponReady(true, true) && !WeaponReady(false, false) && !WeaponReady(false, true));
    std::puts("PASS laser sight: style defaults, menu wrap, thin beam, stereo dot bounds");
}
