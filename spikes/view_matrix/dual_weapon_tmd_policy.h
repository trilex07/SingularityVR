#pragma once
#include <cstdint>

// Presentation/input ownership only. Never changes native HANDS state or powers.
namespace dualtmd {
inline bool Context(bool enabled, bool vr, bool gameplay, bool owned,
                    bool nativeHands, bool menu, bool paused, bool supportedLayout) {
    return enabled && vr && gameplay && owned && !nativeHands && !menu && !paused && supportedLayout;
}
inline bool Weapon(bool nativeWeapon, bool context, bool equipped, int hands, bool knownUnarmed) {
    // During the intro, mPlayerHandsStatus can keep the cinematic weapon
    // pose after Pawn.Weapon has already become null.
    return !knownUnarmed && (nativeWeapon || (context && equipped && hands == 1));
}
inline bool MeleeWindow(bool context, bool knifeHeld) { return !context || knifeHeld; }

// The native HANDS_TMD animation does not place the left wrist at the weapon's
// authored fore-end. A Grip can be accepted while the physical hand is still
// behind/below the gun; using that inter-controller vector as barrel direction
// folds the weapon toward the body. Keep the right controller's measured aim in
// this one state. HANDS_WEAPON retains the accepted two-hand direction policy.
// A pistol is held with both hands side by side. The line between them points
// across the barrel, so the second hand only steadies it.
inline bool UseSupportAimVector(bool twoHand, bool dualContext, int hands, bool pistol = false) {
    return twoHand && !pistol && !(dualContext && hands == 1);
}

// The native TMD mesh has three exact material sections. In dual presentation
// its bones are independently retargeted to the tracked wrists; it must not
// also inherit the camera-space ride selected for the right-hand gun.
inline bool NativeTmdSection(unsigned verts, unsigned first, unsigned triangles) {
    return ((verts == 7444u || verts == 2626u) && first == 0u && triangles == 4402u) ||
           ((verts == 7444u || verts == 4818u || verts == 4781u) && first == 13206u && triangles == 7704u) ||
           ((verts == 7444u || verts == 37u) && first == 36318u && triangles == 17u);
}
inline bool IndependentTmdOwnsPose(bool dualContext, bool independentHands,
                                   bool scene, bool shadow, bool foreground,
                                   unsigned verts, unsigned first, unsigned triangles) {
    return dualContext && independentHands && scene && !shadow && foreground &&
           NativeTmdSection(verts, first, triangles);
}

// The holster rule leaves arm-role draws on their native path so the hip pivot
// cannot drag them. The raised TMD's own socket parts share those roles; they
// belong to the off hand whether or not the gun is stored. The nine-vertex
// Valkyrie part belongs to the gun and keeps the stored-weapon rule.
inline bool HolsteredTmdPartRides(bool feature, bool raised, bool offHandValid,
                                  unsigned verts) {
    return feature && raised && offHandValid && verts != 0u && verts != 9u;
}

// The authored two-hand pair belongs to the weapon-hands animation. In
// HANDS_TMD the same material-0 glove starts in the TMD pose instead; a rigid
// copy of the gun-hand delta cannot put it on the weapon fore-end. The pistol
// has no fore-end and retains its accepted close-support policy.
inline bool UseWeaponAuthoredPair(bool authored, bool dualContext,
                                  int hands, long gunVerts) {
    return authored && !(dualContext && hands == 1 && gunVerts != 5799);
}

// The raised-TMD gun is drawn from its last weapon-hands pose, advanced by the
// raw controller (dual_tmd_weapon_pose.h). Its fore-end must use the same basis.
inline bool ForeEndFollowsRawController(bool gunPose, bool dualContext, int hands) {
    return gunPose && dualContext && hands == 1;
}

// The material-1 draw is the original 6527-face device plus 1177 arm faces.
// A missed foreground latch must not submit all 7704 faces in focused dual
// gameplay merely because the replacement/palette route was unavailable.
inline bool GuardMixedTmdSection(bool feature, bool dualContext, bool gameplay,
                                 bool scene, bool shadow, bool animated,
                                 bool originalShader, unsigned minIndex,
                                 unsigned verts, unsigned first, unsigned triangles) {
    return feature && dualContext && gameplay && scene && !shadow && !animated &&
           originalShader && minIndex == 2626u &&
           (verts == 4818u || verts == 4781u) &&
           first == 13206u && triangles == 7704u;
}

// Release-to-rearm: releasing support with L2/Square still down must not fire.
// Ret 1 is the native not-ready / no-target result. Only re-arm a held
// button after that specific response. A success, unknown result, lack of
// energy or cooldown must never trigger a second cast from the same press.
struct AgeHold {
    bool held=false,rejected=false,terminal=false;
    std::uint64_t started=0,edge=0,gap=0;
    bool Update(bool down,int response,std::uint64_t now){
        if(!down){*this={};return false;}
        if(!held){held=true;started=edge=now;return true;}
        if(response>=0){
            if(response==1&&!terminal)rejected=true;
            else {terminal=true;rejected=false;}
        }
        if(gap){
            if(terminal||now-gap<85)return false;
            gap=0;edge=now;rejected=false;
        }else if(!terminal&&rejected&&now-edge>=230&&now-started<2300){
            gap=now;return false;
        }
        return true;
    }
};
struct PowerLatch {
    bool blocked=false;
    bool Update(bool enabled, bool reserved, bool down) {
        if(!enabled){blocked=false;return down;}
        if(reserved){blocked=down;return false;}
        if(!down)blocked=false;
        return down&&!blocked;
    }
};

// A bounded pre-hide census. Values are draw-signature evidence, NOT proof of
// resource identity or pixels. No allocation, clock calls or GPU readbacks.
struct Census {
    struct Row { std::uint32_t raw=0,passed=0,gunRide=0,nativeHands=0; } rows[3][2]{};
    unsigned frames=0, notes=0;
    static constexpr unsigned FrameBudget=5400, NoteBudget=12;
    bool Active()const{return frames<FrameBudget && notes<NoteBudget;}
    void Add(int hands,bool hardware,bool passed,bool gunRide,bool nativeHands) {
        if(!Active()||hands<0||hands>2)return;
        auto& r=rows[hands][hardware?1:0];
        if(!passed){++r.raw;if(nativeHands)++r.nativeHands;}
        else {++r.passed;if(gunRide)++r.gunRide;}
    }
    void Clear(){for(auto& group:rows)for(auto& r:group)r={};}
};
}
