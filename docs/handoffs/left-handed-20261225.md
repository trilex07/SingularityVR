# Left-handed mode, 2026-12-25

Branch claude/left-handed-1225 on a051ee1e. Commit 2e1d9d76 was ported by hand, then completed.
Simulator trial done, see Evidence. No push, installation or headset run.

## Settings

| INI key ([Input]) | Default | Menu row | Applied |
|---|---|---|---|
| LeftHanded | 0 | VR Settings > Controller > LEFT HANDED | next start, the row shows *RESTART* |
| SwapSticks | 0 | VR Settings > Controller > SWAP STICKS | immediately |
| SimplePoseFallback | 0 | none | next start |

Both rows are in the full and in the short menu (SWAP STICKS was missing in the short one). LeftHanded stays
restart-based: OpenXR freezes the binding suggestions when the action set is attached.
The settings rows exist in English only, as before. Tutorial, footers and button prompts have Polish and English texts.

## Controls

| Action | Right-handed | Left-handed |
|---|---|---|
| Fire / laser click | right trigger | left trigger |
| Use, reload, holster, draw | right grip | left grip |
| Jump, menu select | right A | left X |
| Health, release magazine, menu back | right B | left Y |
| Impulse / aim | left trigger | right trigger |
| Age / renew | left X | right A |
| Pause | left Y | right B |
| Dash | left stick click | right stick click |
| Weapon wheel, anti-gravity | right stick click | left stick click |
| Menu | left menu | left menu |
| Move / turn | left / right stick | left / right stick |
| Recentre | both stick clicks | both stick clicks |

With ReloadControlLayout=1 the A and B roles change inside gameplay as before (A health, B magazine, stick up jump);
the left controller gets the same roles on X and Y. On Index the face buttons are A and B on both hands and menu is a
firm press on the left trackpad. menu/click is not mirrored: Touch has it only on the left controller and the runtime
reserves the right system button.

## Player report: healing and the TMD did nothing (installer issue 13)

Two defects in the old left-handed mode, both independent of the headset:

1. The TMD context required the weapon in the right controller. In left-handed mode it was never true, while the
   guard that reserves the two power buttons was, so impulse and age were blocked permanently.
2. Health moved to left Y but pause stayed on left Y. One press asked for both.

The face buttons now mirror as a complete set, so no pair collides.

Steam Frame: Valve documents XR_VALVE_frame_controller_interaction with the profile
/interaction_profiles/valve/frame_controller_valve (frame_controller before SteamVR 2.15.1). It is not in the pinned
1.1.63 headers nor in the current Khronos registry, so this build does not suggest it. SteamVR then emulates Touch:
the Touch menu button is View, the top Touch button (B or Y) is any of the three upper buttons of that hand.
Not documented: which button stands for the lower Touch button (A or X), and the emulated pose offsets.
Nobody ran this build on that hardware, so the report is explained by code reading and not confirmed by the player.

The third suggested profile, khr/generic_controller, was never valid here (audit SV-04). It is replaced by the
opt-in khr/simple_controller: poses, haptics, both triggers and menu only. It cannot carry the whole game.

## What follows the weapon hand

- One mapping: handedness.h for roles, xr_binding_profiles.h for every control. The game and the test read the same table.
- Gun pose, aim, laser, scope, menu ray and its click, adaptive trigger, shot haptics, the light XInput motor, weapon wheel.
- Manual reload of all four weapons: the spare comes from behind the right shoulder with the right hand. While the right
  hand holds a spare, its trigger is reserved (the old code reserved the wrong one).
- Body slots: gun holster on the left hip, knife on the right hip, heavy weapon behind the left shoulder.
- The weapon wheel uses the left stick, which is also the walking stick. Walking stops while the wheel is open (not with SwapSticks=1).
- Off hand: TMD hardware and its tracking checks, health plate, wrist equipment display (mirrored with readable text).
- Knife with the TMD glove: only the weapon hand may draw it, on either side.

## Glove poses

The original animation has a right hand on the gun and a left hand in the TMD gauntlet. A glove that only changes controllers
keeps the pose of its old job. mirrored_glove.h gives each glove the live pose of its partner, reflected in bind space
(the reference skeleton is symmetric) and again about a plane in the world: the gun's lateral plane, the wrist inside the
gauntlet, or the controller. Two reflections are a proper rotation, so no mesh is turned inside out and no asset changes.
If a partner bone, tracking or a finite matrix is missing, the palette keeps the earlier glove.
The two-handed hold uses the mirror image of the authored pair when the right-handed game would use that pair. A carried
magazine or speedloader uses the left-wrist mount with its palm offset negated.

## Still right-handed

- Gun and gauntlet meshes: bolts, ejection ports and sights are the original right-handed ones.
- TmdSupportGauntlet hardware is hidden while the left-handed player supports the gun with the TMD hand; the glove sleeve
  ends in a stump there. Right-handed play shows the gauntlet.
- Sniper rifle support and the glove without the TMD while it carries a magazine keep the unmirrored right-hand pose.
- Cinematics and native hand animations keep the original hands.

## Evidence

Host: test-mirrored-glove (all glove bones, two sections, five gun references, determinant, gauntlet wrist, magazine mounts,
rejected input), the test-dual-weapon-tmd.ps1 suite, carry, polish and reload tests, x86 build.
tools/reload/test_tracked_cylinder_wiring.py has one failure that is older than this branch.

xrsim, 2026-12-25, Touch profile, real game, both eyes inspected. This is simulator evidence, not headset acceptance.

Right-handed (LeftHanded=0): start, menu, gun, TMD, fire, impulse, two-handed hold and manual reload as before; repeated with the final build.

Left-handed (LeftHanded=1):
- Log shows LEFT-HANDED and all mirrored bindings; no binding suggestion failed.
- Menu ray and click on the left controller. Gun on the left controller, TMD on the right, each moves alone.
- Left trigger fires; bullet holes appear where the left hand aims.
- Right trigger impulse and right A age reach the TMD (age had no valid target). The heal button reaches the heal routine with
  both layouts (Y, or X with ReloadControlLayout=1) and does not pause; it answered "already at full health", so a real heal
  was not seen. Right B pauses.
- Manual reload of the assault rifle: eject, spare from behind the right shoulder, insert, 18 to 38 rounds. With
  ReloadControlLayout=0 the left grip reloads.
- Weapon wheel opens on the left stick click and the left hand selects. All four guns were held with one and two hands.
- The settings row shows *RESTART*; SwapSticks works at once: right stick walks, left stick turns.
- First run found the gloves in the wrong pose (right hand across the gauntlet, left hand open beside the grip, spare magazine
  on the back of the hand, support hand in front of the fore-end). Fixed and seen fixed.

Seen in both modes and in the earlier build, not changed here:
- After loading a save the world is one wide mono picture split across both eyes until a shot is fired (sometimes an
  impulse and a shot). The log says TRUE STEREO is ON but NOTHING was split.
- After a TMD power the hand stays raised and manual reload stays blocked until the next shot.

Not covered: headset, holster, knife and heavy slots, a heal with damage taken, reload of the other three guns, laser line
(not visible in these captures in either mode), haptics, other controller profiles.

## One simulator run

1. Copy a lab installation, not the player's. Use the built d3d9.dll and the repository INI with LeftHanded=1, SwapSticks=0.
2. Start with the simulator on the Touch profile. The log must show "LEFT-HANDED" and, for each profile,
   "mirrored binding" lines with no xrSuggestInteractionProfileBindings failure.
3. Main menu: the ray starts at the left controller; left trigger and X select, Y goes back, right B does nothing harmful.
4. Load a save with the TMD and a damaged player. Left Y (or X with ReloadControlLayout=1) heals and does not pause; right B pauses.
5. Right trigger impulse, right A age. Both must act; earlier both were blocked.
6. Fire with the left trigger. Take a screenshot with a wall target: muzzle, laser and hit on one line, both eyes.
7. Left stick click opens the wheel; left grip at the left hip stores and draws the gun.
8. Reload with a spare from behind the right shoulder.
9. Repeat 3 to 7 with LeftHanded=0 and compare with the previous build.

## Headset checks

Everything in the simulator run, plus: gun angle in the left palm, both wrists while rolling, the wrist display facing the
eye and readable on the right wrist, haptics side, adaptive trigger side, and on Steam Frame which button heals and which ages.
