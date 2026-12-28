#pragma once
// Left-handed play: the original animation poses the right hand on the gun and the
// left hand in the TMD gauntlet. A glove that only changes controllers keeps the pose
// of the other job. Here each glove takes the live pose of its partner, mirrored.
//
// The reference skeleton is symmetric about component X = 0, so a partner skin matrix
// is reflected once in bind space and once about a plane in the world. Two reflections
// are a proper rotation: triangle winding and the vertex data stay as they are.
#include "singularity_bind_reference.h"
#include "handedness.h"
#include <cmath>
#include <cstring>

namespace mirroredglove {
using armbind::Mat;
using armik::V;

struct Plane { V point{}, normal{}; };

inline constexpr unsigned kPairs[][2] = {
    {6,48},{7,49},{8,50},{9,51},{10,70},{11,71},{12,72},{14,82},{15,83},{16,84},
    {17,73},{18,74},{19,75},{20,76},{21,77},{22,78},{23,79},{24,80},{25,81},{26,85},{47,86}};

// -1 = not a glove bone. The right hand has no pinky cup; the cup stays rigid with the wrist.
// 27 is the cuff placeholder of the glove without the TMD.
inline int Side(unsigned bone) {
    if (bone == 13u || bone == 27u) return 0;
    for (const auto& p : kPairs) { if (bone == p[0]) return 0; if (bone == p[1]) return 1; }
    return -1;
}
inline int Partner(unsigned bone) {
    if (bone == 13u) return 51;
    if (bone == 27u) return 85;
    for (const auto& p : kPairs) { if (bone == p[0]) return (int)p[1]; if (bone == p[1]) return (int)p[0]; }
    return -1;
}
inline int Slot(const unsigned* map, int slots, unsigned bone) {
    for (int i = 0; i < slots; ++i) if (map[i] == bone) return i;
    return -1;
}
// The partner may be missing from a section: 27 and 26 share the left forearm, 50 and 85 the right one.
inline int SourceSlot(const unsigned* map, int slots, unsigned bone) {
    const int partner = Partner(bone);
    if (partner < 0) return -1;
    int slot = Slot(map, slots, (unsigned)partner);
    if (slot < 0 && (partner == 26 || partner == 8)) slot = Slot(map, slots, 27u);
    if (slot < 0 && partner == 8) slot = Slot(map, slots, 26u);
    return slot;
}
inline bool World(const Mat& bind, const float skin[3][4], const float local[4][4],
                  const float target[4][4], Mat& out) {
    Mat joint, chain, result;
    if (!armbind::CurrentJoint(bind, skin, joint)) return false;
    skeletal::Multiply(chain.m, local, target);
    skeletal::Multiply(result.m, joint.m, chain.m);
    if (!armbind::Finite(result)) return false;
    out = result; return true;
}
inline bool Axis(const Mat& m, unsigned row, V& out) {
    return armik::Unit({m.m[row][0], m.m[row][1], m.m[row][2]}, out);
}
// The hardware keeps its place, so the glove shares its wrist and back of the hand;
// only thumb and little finger change sides (local Z of the wrist bone).
inline bool WornPlane(const Mat& wristBind, const float skin[3][4], const float local[4][4],
                      const float target[4][4], Plane& out) {
    Mat wrist; Plane p;
    if (!World(wristBind, skin, local, target, wrist) || !Axis(wrist, 2, p.normal)) return false;
    p.point = armbind::Position(wrist); out = p; return true;
}
// A free hand: the lateral axis of the controller, through the wrist that is already on it.
inline bool FreePlane(const Mat& wristBind, const float skin[3][4], const float local[4][4],
                      const float target[4][4], Plane& out) {
    Mat wrist, chain; Plane p;
    if (!World(wristBind, skin, local, target, wrist)) return false;
    skeletal::Multiply(chain.m, local, target);
    if (!Axis(chain, 0, p.normal)) return false;
    p.point = armbind::Position(wrist); out = p; return true;
}
// The gun: its lateral axis is component X. With an authored reference wrist the axis is
// carried by the wrist, so it follows the gun through an animation as well. The plane runs
// through the middle of the fingers that wrap the grip.
inline bool GripPlane(const Mat* bind, const unsigned* map, int slots, const float (*skins)[4],
                      const float local[4][4], const float target[4][4], const Mat* reference, Plane& out) {
    static constexpr unsigned fingers[] = {76, 77, 78, 73, 74, 75};
    Plane p; Mat joint;
    for (unsigned bone : fingers) {
        const int slot = Slot(map, slots, bone);
        if (slot < 0 || !World(bind[bone], skins + slot * 3, local, target, joint)) return false;
        p.point = p.point + armbind::Position(joint) * (1.f / 6.f);
    }
    Mat frame;
    if (reference) {
        const int slot = Slot(map, slots, 51u); Mat inverse;
        if (slot < 0 || !World(bind[51], skins + slot * 3, local, target, joint) ||
            !skeletal::Inverse(inverse.m, reference->m)) return false;
        skeletal::Multiply(frame.m, inverse.m, joint.m);
    } else skeletal::Multiply(frame.m, local, target);
    if (!Axis(frame, 0, p.normal)) return false;
    out = p; return true;
}
// Row-vector reflection, applied after the controller target.
inline void Reflect(float m[4][4], const Plane& p) {
    for (int r = 0; r < 4; ++r) {
        const float w = m[r][3];
        const float d = 2.f * ((m[r][0] - w * p.point.x) * p.normal.x + (m[r][1] - w * p.point.y) * p.normal.y +
                               (m[r][2] - w * p.point.z) * p.normal.z);
        m[r][0] -= d * p.normal.x; m[r][1] -= d * p.normal.y; m[r][2] -= d * p.normal.z;
    }
}
// Transactional: on any failure the palette keeps the glove it already had.
inline bool Apply(int side, const unsigned* map, int slots, const float (*saved)[4], float (*changed)[4],
                  const float local[4][4], const float base[4][4], const float target[4][4], const Plane& plane) {
    if (slots <= 0 || slots > 45 || (side != 0 && side != 1)) return false;
    float reflected[4][4], delta[4][4], unused[4][4], staged[45][3][4];
    std::memcpy(reflected, target, sizeof(reflected));
    Reflect(reflected, plane);
    if (!skeletal::LocalDeltaPair(delta, unused, local, base, reflected, reflected)) return false;
    for (int b = 0; b < slots; ++b) {
        if (Side(map[b]) != side) continue;
        const int source = SourceSlot(map, slots, map[b]);
        if (source < 0) return false;
        float skin[3][4];
        std::memcpy(skin, saved + source * 3, sizeof(skin));
        for (auto& row : skin) row[0] = -row[0];   // bind space X
        skeletal::TransformBone(staged[b], skin, delta);
        for (const auto& row : staged[b]) for (float v : row) if (!std::isfinite(v)) return false;
    }
    for (int b = 0; b < slots; ++b)
        if (Side(map[b]) == side) std::memcpy(changed + b * 3, staged[b], sizeof(staged[b]));
    return true;
}
}
