#pragma once
#include "txvr_pad_labels.h"

namespace txvr::hints {
// For fixed-width bitmap panels. Name the physical side even when roles are swapped.
struct ShortNames {
    const char *first, *second, *trigger, *grip, *click;
};
inline ShortNames shortNames(Family family, bool right, bool pl=false) {
    if (family==Family::Sense) {
        if (right) return {pl?"KRZY\305\273YK":"CROSS", pl?"KO\305\201O":"CIRCLE", "R2","R1","R3"};
        return {pl?"KWADRAT":"SQUARE", pl?"TR\303\223JK\304\204T":"TRIANGLE", "L2","L1","L3"};
    }
    const bool index=family==Family::Index;
    if (right) return {index?"R A":"A",index?"R B":"B", "RT","RG",pl?"KLIK P":"R CLICK"};
    return {index?"L A":"X",index?"L B":"Y","LT","LG",pl?"KLIK L":"L CLICK"};
}
}
