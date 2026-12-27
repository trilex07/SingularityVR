# Player feedback 2026-12-28: TMD hand, two-handed grip, laser, scope

Branch `claude/player-feedback-1228`, base 3cdf8e65 (public bHaptics source).
State: host tests PASS, simulator and headset NOT RUN, not published.

## Regression in the public bHaptics releases

20261226-vest and 20261227-native were built from b41dd597, before ab4ea652.
They lost the laser styles (Beam/Thin/Dot), the laser stereo projection fix
(b32c4dc0) and the Centurion first-pickup fix (11e2c89c). Merged back here.
The bHaptics branches of the other mods contain their last public source.

## Fixes that never reached a public build

The public profile has TrackedGripWrist=1. On 2026-11-10 the owner reported the
same symptoms on PSVR2: head movement moves the hands and the rifle, the support
hand does not steer. The fixes stayed on an unattended-audit branch:

| Source | Behaviour | INI key (default 1) |
|---|---|---|
| 8ed2a66a | right wrist and gun keep the tracked pose in a two-handed grip | Input/TrackedGripSupportContinuity |
| e59c88d4 | head pitch no longer leaks into hands and gun with the TMD | none |
| 93942107 | support hand steers Valkyrie, Volk, Kasimov with the TMD | Input/TrackedSupportAim |
| 41774a41 | Valkyrie attachment stays on the gun, not on the TMD hand | Render/TmdValkyrieAttachmentOwnerFix |

8ed2a66a alone FAILED in the headset on 2026-11-10; ship the set together.
Source defaults were 0; they are 1 here because player INIs have no such keys.

## Laser

The minimal settings page has a laser row (OFF/BEAM/THIN/DOT). The beam is
hidden while the gun is holstered or not in hand. On public builds the only way
to turn it off is `[Render] LaserSight=0`: the menu has no row and the hold-A
toggle is disabled by ReloadControlLayout=1.

## Host tests

test-dual-weapon-tmd.ps1 -SkipOled, test-laser-sight, test_settings_panel.py;
test-tracked-support-aim.py 1161/0 failures; test-tracked-view-caller.py 24+144/0;
test-tmd-render-owner.py 77/0 (fixture stubs extended for the world depth quad).

## Open

- Right-handed, TMD owned, gun holstered or another state refused by
  dualaction::Eligible: the left glove uses the older unanchored pose. A visible
  jump is expected from the code, not measured. Not changed.
- With the TMD raised, Valkyrie and Volk do not use their authored support pose
  for the left hand (UseWeaponAuthoredPair). Not changed.
- Scope: no defect identified from the report; ask the player for details.
- Simulator A/B: public DLL against this DLL, same save (tmd.sav), right-handed.
  Head pitch +/-20 with fixed controllers; support hand moved sideways; grip and
  release on Valkyrie, Volk, Kasimov; laser with the gun holstered; laser row.
