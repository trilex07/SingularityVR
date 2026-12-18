// L1: menu-mono trace dedupe must stay bounded when draws alternate tuples.
#include <cassert>
#include <cstdio>
static int g_lines = 0;
static void Log(const char*, ...) { ++g_lines; }
#include "../menu_mono_trace.h"
int main() {
    float c5[16]{};
    for (int frame = 0; frame < 1000; ++frame) {
        menumono::NoteDraw(2, false, 1280, 720, 1280, c5, 1);
        menumono::NoteDraw(2, false, 1280, 720, 1280, c5, 0);
        menumono::NoteDraw(2, false, 512, 512, 1280, c5, 0);
    }
    assert(g_lines == 3);                       // was 3000 with last-tuple-only memory
    menumono::NoteDraw(3, true, 1280, 720, 1280, c5, 1);
    assert(g_lines == 4);
    menumono::NoteDraw(1, true, 1280, 720, 1280, c5, 1);   // other classes never log
    assert(g_lines == 4);
    for (unsigned w = 1; w < 100; ++w) menumono::NoteDraw(2, true, w, w, 1280, c5, 0);
    assert(g_lines == menumono::kMaxSeen);      // hard cap
    std::puts("PASS menu-mono trace bounded: alternating tuples log once, cap holds");
    return 0;
}
