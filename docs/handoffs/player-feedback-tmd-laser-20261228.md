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

## Two-handed grip, also without the TMD

The old rule pointed the barrel along the line from the gun hand to the support
hand. Hands on a pistol sit side by side, so the pistol turned sideways; long
guns jumped to the line at the moment of the grip and could fold backwards when
the hands were close.

- `trackedgrip::SupportLine` stores the yaw/pitch offset between barrel and hand
  line at the grip, so gripping changes nothing and only later movement steers.
  Capture needs hands at least 0.10 m apart and roughly along the barrel; the
  steering fades out between 0.10 and 0.05 m.
- The Centurion keeps the aim of the gun hand (`UseSupportAimVector` pistol).
- `Input/TrackedSupportAim=0` restores the old policy for every gun.

## Left hand with the gun holstered (`Input/TmdHolsterWrist`, default 1)

- `dualaction::Eligible` dropped the tracked pose of BOTH hands as soon as the
  gun was stored. Now only the gun hand leaves it.
- The TMD's socket parts (729, 843, 251, 207, 118 vertices) share the extra-arm
  role, so the holster rule in `FgRidesGun` left them at the camera while the
  hand moved. `dualtmd::HolsteredTmdPartRides` keeps them on the off hand.

## Host tests

test-dual-weapon-tmd.ps1 -SkipOled exit 0 (includes test-support-line 421/0),
test-tracked-support-aim.py 1165/0, test-tracked-view-caller.py 24+144/0,
test-tmd-render-owner.py 82/0, test-laser-sight, test_settings_panel.py.

## Simulator, right-handed, tmd.sav

New DLL: grip on Valkyrie does not move the barrel, a 8 cm sideways move of the
support hand steers it, release returns to the gun hand; the pistol does not turn;
no beam with the gun stored; laser row present. First run showed the detached TMD
core with a stored gun, fixed afterwards (second bullet above).

## Open

- With the TMD raised, Valkyrie and Volk do not use their authored support pose
  for the left hand (UseWeaponAuthoredPair). Not changed.
- While a magazine is carried the left hand uses the other pose. Not changed.
- Scope: no defect identified from the report; ask the player for details.
- No headset test.
