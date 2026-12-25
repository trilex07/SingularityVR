# Singularity VR player feedback, 2026-12-03

The reported weapon sight had a fixed-width beam. The Display row now cycles
through Off, Beam, Thin and Dot. Thin uses half of the original beam width.
Dot uses the projected endpoint of the existing aim ray and omits the beam.
The existing enable flag still controls visibility and the hold-A toggle
preserves the selected style. Profiles without `Render/LaserSightStyle`
use the original Beam.

## Verification

- Base `92179b03`, candidate `d3f23549`.
- `spikes/view_matrix/build.ps1` built Win32 PE32 with `/O2`.
  SHA-256 `57C7B6D556B7963F936D2E903FF4690411DFBE19073C2485F7E6675C45A4045F`.
- MSVC x86 `/O2 /W4 /std:c++17` test of `test-laser-sight.cpp` passed the
  defaults, settings navigation, half-width and per-eye marker bounds checks.
- L2 passed. Live rendering in the game remains unverified.

## Simulator startup blocker

The private OpenXR and Documents harness used the same sight source with the
process-local simulator and isolated checkpoint hooks from `2ad00a69` and
`bfc04689`. Its DLL SHA-256 is
`BF3E630D4F07E222D60031835806B4E7CA1E798925579DCFF391A373C7EC3912`.
Steam launched AppID 42670 with `-windowed -ResX=1280 -ResY=720`.

- Candidate PID 29720 and the formerly working simulator control
  PID 47044 both exited with `0xc0000005` before a fresh XR session.
  Windows recorded offsets `0x000340e8` and `0x007cdde6` for both.
- Candidate retry PID 30028 also exited with `0xc0000005` before XR
  when the game resolved a temporary local copy of the NVIDIA-signed
  x86 PhysX loader.
- The Steam DLL, INI, executable and original player profile matched their
  preflight hashes after the tests. The Quest 2 hands, weapon tracking and
  resolution report remains open.

The three simulator receipts, startup logs and rollback checks are in
`C:/Users/Trilex/vr-mods/SingularityVR-player-feedback-simulator-20261203`
in the `simulator-20261203`, `simulator-control-20261203` and
`simulator-physx-20261203` directories.

## Restored Steam campaign data

The Steam app manifest showed AppID 42670 installed, but the live game was
missing `RvGame/CookedPC`. The two official depot downloads used manifest
`2843213203039743973` for depot 42671 and `8898920507974856770` for depot
42672. The restore added 2061 missing files and checked each against its
Steam depot SHA-256. It preserved the existing executable, DLL, INI, and
player profile. The restored campaign package `RvGame/CookedPC/RvGame.xxx`
has SHA-256 `4153C4889C90635069ED226D918CDB76BE618F46B1BAEA152AC10CFFDF59E9EF`.
See `restore-missing-steam-data.ps1` and `missing-data-restored.json` in the
simulator worktree.

PID 46700 reached OpenXR FOCUSED and loaded the Research Facility checkpoint,
with two eye views and native rifle/arm meshes. PID 43908 confirmed the
sight returned at its camera gate even during armed stereo gameplay
(`gate=5 on=1 gun=11387 dup=1 cameraSlots=1`). The late overlay had no live
shader-camera slot left after the game's final passes.

Commit `b32c4dc0` saves the locked projection from a successful stereo
world draw for the same frame's sight overlay. It checks the device,
frame and gameplay presentation and clears the sample on device reset.
The production build SHA-256 is
`19FB5D09BCA97D22468EE448258211AFC132029BC740F662AF879594A23FC3E1`.
The simulator build used the same fix with the private fixture hooks and
bounded sight diagnostics. Its SHA-256 is
`504678FB1545924FB8FD3F6CA102E6CA94E9D13256F99B0CEBA1E75D36712C4B`.
The existing laser-sight CPU test passed again on MSVC x86.

### Dot simulator result

PID 40200 used `run-laser-simulator.ps1 -RestoredData -Diagnostic -Style 2`
and `intro-latch-armed-load.ps1`. The latter selected the Research Facility
slot and verified the rifle and both arm meshes. The session was FOCUSED,
submitted a two-view projection, and logged `DrawPrimitiveUP` success
(`hr=00000000`) for the dot in both eyes. The same armed stereo capture
before the fix (PID 43908) had no pixels with R >= 240, G <= 65 and B <= 65.
The corrected capture had a compact 8-pixel cluster on the left and a
4-pixel cluster on the right under this threshold. The SBS capture
`intro-latch-armed-40200_sbs.png` is in the simulator worktree under
`simulator-projection-style-2-20261203/visual`, SHA-256
`3570286AEF9AA62174850D33037A4FA66BB3FF5DD1FC0F3C970E900057C804CF`.
The original profile and executable, DLL and INI were checked again
after exit. Physical headset alignment and the player's Quest 2 report
remain open.

### Thin simulator result

PID 13804 ran the same replay with `-Style 1`. Its FOCUSED session submitted
two eye views. The left capture had 376 red pixels along the thin beam and
the right capture had 308, using the same RGB threshold as the Dot test.
See `simulator-projection-style-1-20261203/visual/intro-latch-armed-13804_sbs.png`
in the simulator worktree, SHA-256
`47D128F794255E0E4ADB5800A37795F9FA28704A813CB3B717F00F450CA3BF3C`.
The original profile and executable, DLL and INI were checked again
after exit. An earlier Thin run aborted before the checkpoint with
`0xc0000409` at `ucrtbase.dll+0x2da71`. The abort did not recur in the
corrected candidate run.
