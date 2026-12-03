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
