# Centurion first pickup, December 4, 2026

## Player evidence

- `view_matrix_2026-12-03_23-39-52.log` SHA-256 `11B0F9C5E0F7073E6D4A38674D6A2F3683DA86F81B71EA9B0C5F3F9272D64C34`.
- Player `SingularityVR.ini` SHA-256 `D36D3BDE464DE1DAD7327D2E533391432D3E4A4BA98EB6830129DDB536CC895C`.
- Centurion enters `Pawn.Weapon` as `ARPistol` (5519). The model is drawn,
  but HD route reports `active=0 moved=0 witness=0 resources=0 cylinderReplay=0`
  (5525). Twelve haptics samples show `verts=0 armed=0` for the same object.
  The manual reload path requires the 5799-vertex model latch. The native
  `ReloadFinished` hook recorded three entries. Both controller poses
  remained valid in this section. The supplied video shows overlapping hands.
- After the foreground boundary opens early, the log reports an oversize
  shadow/reflection span (788) and repeatedly hits the 32-entry census cap.
  That log exhausts the stock census budget before the pickup. Per-pass
  counts after pickup are therefore unknown.

## Candidate

The indexed foreground census used to accept any draw after the depth clear,
including offscreen targets and shadow shaders. Use the same scene-target and
non-shadow filter as the existing first-person matcher, so those draws
cannot consume the signature budget or become evidence for a weapon latch.
The scene mode, frame boundary, saturation and gun/arms stability gates
still apply. If the clean census remains full or never contains the
Centurion, this candidate does not address the remaining gate.

- Production build `spikes/view_matrix/build.ps1`, Win32 /O2, SHA-256
  `69855D1622B1C07DFBA2F67E82F82E90C25BCF160DBEBF8522EF56C4991C8AE4`.
- MSVC x86 /O2 checks passed for scene mode/census filtering, foreground
  boundary, Centurion reload, visual follow-up and tracked cylinder.
- Process-local simulator diagnostic baseline SHA-256
  `BBCE318BB845A5A2FD11DE29B782339799D52F060E43B0DCC6044667D4048618`.
  Candidate with the same diagnostics SHA-256
  `26F8B7634F7E3430CC18E2FDCB2A60DEEB64376F106E96474516377E99C37AA1`.

## Simulator replay

Use the lab worktree `SingularityVR-player-feedback-simulator-20261203`
and `run-centurion-player-simulator.ps1 -Trial baseline -ExpectedDllHash <SHA>`,
then repeat with `-Trial candidate` on a fresh isolated fixture.
It checks the player's INI hash and stages an exact copy, with the original
1920×1080 launch dimensions. The simulator diagnostic logs the Centurion
draw, census size, foreground gates and native hand mode independently
of gun recognition. The Workers' District checkpoint loader is
`intro-latch-load.ps1` under the existing temporary simulator lab.
Record the first pickup and compare a two-eye capture before and during
a reload against a capture after completion. Check ammo acknowledgement
and look for overlapping native/VR hands in the submitted images.

Runtime pending while the shared VR lab is reserved by `bl3-trial-164`.
No Steam files, active profile or OpenXR registration were changed by this task.
