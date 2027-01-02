## 2027-01-02 | Core 0.41.0 | SV-04 controller labels

d3d9.cpp reads interaction profiles after successful synchronization on
the XR owner. Localization reads an atomic copy. SV-04 remains DONE.
Touch and Index suggestions and the optional simple fallback are unchanged.
The binding contract and controller guide passed offline. Session recovery
(SV-03), waits (SV-06/07) and build policy (SV-09) are separate open items.

## 2027-01-02 | Core 0.28.0 | OpenXR startup

Use the registered 32-bit Virtual Desktop Streamer runtime if the known
default is idle and no running compositor takes priority. Preserve an
external XR_RUNTIME_JSON. Log only the alternate manifest filename.
The x86 loader test passed with a delayed fake headset. Recovery after
instance loss remains separate. Headset and in-game validation pending.

# Audit fixes and open problems, 2026-12-24

Source audit of `codex/steam-fg-dlaa-1212` at `25f971daa`. Line numbers refer to that commit; the quoted line is the anchor once they move.
Found by reading the code. No MSVC build, game launch or headset run was done.

## Before you edit or merge

1. Search this file for the files you change.
2. READY: the fix is a commit on `audit/open-fixes-20261224`. Merge that branch or cherry-pick the commit, then run the check shown in the item.
3. ELSEWHERE: the fix exists on another branch and has to be ported.
4. OPEN: not fixed. If your change touches this place, fix it or say in the handoff why not. Do not rewrite the line unaware of it.
5. HYPOTHESIS: confirm the problem before changing code.
6. After the work, set the status to DONE with the commit hash, in the same commit. Never delete a row.

The rules in the project guide still apply: one behavioural change per build, dedicated branch, no higher evidence level than was run.

## Overview

| ID | Priority | Status | Problem |
|---|---|---|---|
| SV-01 | P1 | DONE | Frame generation stayed off after STOPPING then READY |
| SV-02 | P1 | DONE | A failed right-eye swapchain leaves a half-created state |
| SV-03 | P1 | OPEN | PumpXR handles only READY and STOPPING |
| SV-04 | P2 | DONE | Invalid controller profile khr/generic_controller |
| SV-05 | P2 | DONE | The menu trace logs every alternating draw from the render thread |
| SV-06 | P2 | OPEN | Infinite wait on the game thread, and release after a failed wait |
| SV-07 | P2 | OPEN | Busy spin on the GPU fence for up to 100 ms |
| SV-08 | P2 | OPEN | No frame-generation pause during fast head rotation |
| SV-09 | P2 | OPEN | build.ps1 succeeds without TXRFG and has a machine-specific fallback path |

P1: the player loses VR or a feature until a restart. P2: stutter, possible crash or silent degradation. P3: upkeep.

## Items

### SV-01: Frame generation stayed off after STOPPING then READY

P1, DONE in 78326ae7. MSVC x86, pinned TXRFG: the restart case fails on the old header and passes on this one.

```text
spikes/view_matrix/txfg_xr_runtime.h:299  void Close() noexcept {
```

- Change: Included, see the 2026-12-24 entry in STATUS.md.
- Done when: MSVC x86 build and test-txfg-d3d11-bridge against the pinned TXRFG.
- Check that the fix is present: `git grep -n "keep the Configure binding" -- spikes/view_matrix/txfg_xr_runtime.h`

### SV-02: A failed right-eye swapchain leaves a half-created state

P1, DONE in 7968d8bf. Ported from be2f06fb. Its fixture passes on this base.

```text
spikes/view_matrix/d3d9.cpp:5716  bool EnsureSwapchain(UINT w, UINT h) {
spikes/view_matrix/d3d9.cpp:5717  if (g_swapchain[0] != XR_NULL_HANDLE && w == g_scWidth && h == g_scHeight) return true;
```

- Change: Port PR #91 (be2f06fb) with its test. It conflicts here in d3d9.cpp and STATUS.md: resolve by hand and keep both intents.
- Done when: The PR #91 test passes on this base.

### SV-03: PumpXR handles only READY and STOPPING

P1, OPEN

```text
spikes/view_matrix/d3d9.cpp:5139  void PumpXR() {
```

- Change: On EXITING, LOSS_PENDING or INSTANCE_LOSS_PENDING: stop the presenter, release swapchains, spaces, session and, for instance loss, the instance. Then retry creation with a growing delay. Clear the permanent-failure flag only after a successful restart. EXITING requested by the mod itself must not restart.
- Done when: Simulator: end the session from the runtime side, start it again, and stereo returns without restarting the game. Normal shutdown still exits cleanly.

### SV-04: Invalid controller profile khr/generic_controller

P2, DONE in the commit "Bind every control from one table in both hand layouts". khr/simple_controller replaces it, opt-in with
Input/SimplePoseFallback=1. test-xr-binding-profiles checks every path against the registry component list. No runtime was asked to accept it.

```text
spikes/view_matrix/d3d9.cpp:11084  { "/interaction_profiles/khr/generic_controller", TouchBindingPath,
```

- Change: Port khr/simple_controller from codex/local-source-20261218 (bdca3d2f). Check that every binding path exists in that profile.
- Done when: xrSuggestInteractionProfileBindings succeeds for it.

### SV-05: The menu trace logs every alternating draw from the render thread

P2, DONE in c0d92afb. Header ported, x86 build only. No menu session was run.

```text
spikes/view_matrix/menu_mono_trace.h:14  static int seenBack = -1;
```

- Change: Port the version from codex/local-source-20261218 (bdca3d2f).
- Done when: A menu session logs each state once.

### SV-06: Infinite wait on the game thread, and release after a failed wait

P2, OPEN

```text
spikes/view_matrix/d3d9.cpp:14177  wi.timeout = XR_INFINITE_DURATION;
spikes/view_matrix/d3d9.cpp:14260  xrReleaseSwapchainImage(g_swapchain[1], &ri);
spikes/view_matrix/d3d9.cpp:14430  xrReleaseSwapchainImage(g_swapchain[filled], &ri);
```

- Change: Release the image only after a successful wait. On timeout or error keep the acquisition and retry the wait later; never acquire a second image meanwhile. Use a finite timeout.
- Done when: No release call follows a failed wait.

### SV-07: Busy spin on the GPU fence for up to 100 ms

P2, OPEN

```text
spikes/view_matrix/d3d9.cpp:6375  while (g_gpuFence->GetData(&done, sizeof(done), D3DGETDATA_FLUSH) == S_FALSE) {
spikes/view_matrix/d3d9.cpp:6418  while (g_gpuFence->GetData(&done, sizeof(done), D3DGETDATA_FLUSH) == S_FALSE) {
```

- Change: Pause with a timer, as gpu_query_pause.h does in TheDarkness2VR.
- Done when: The wait no longer occupies a full core.

### SV-08: No frame-generation pause during fast head rotation

P2, OPEN

```text
spikes/view_matrix/txfg_xr_runtime.h:120  bool TrySubstituteSynthetic(std::int64_t displayTimeNs, XrFrameEndInfo& end, float& outGpuMs) noexcept {
```

- Change: Port the fast-turn gate from TheDarkness2VR src/txfg_xr_runtime.h (headTurnCooldown_).
- Done when: A unit test covers the gate, and synthesis resumes after the turn.

### SV-09: build.ps1 succeeds without TXRFG and has a machine-specific fallback path

P2, OPEN

```text
spikes/view_matrix/build.ps1:57  (machine path)
spikes/view_matrix/build.ps1:67  if (Test-Path $txfgLib) {
```

- Change: Fail when txfg.lib is missing, unless an explicit switch is given. Remove the fallback path.
- Done when: A build without the library exits with an error.
2026-12-28 support change in d3d9.cpp only affects the fore-end transform. SV-01 stays fixed. XR lifecycle items unchanged.
2026-12-28 Kasimov follow-up only switches the raised TMD support target. No XR changes.
2026-12-28 input and menu pass changes the menu layer and input gates only. No XR lifecycle or swapchain retry changes.
2026-12-28 valid19 restored the game with protected_changed empty. The native Age activation succeeded with grip held. Physical headset acceptance remains open.
2026-12-30 v20 extends LOCAL menu presentation only. No XR lifecycle or swapchain changes. Tests cover held Age retries and exact sleeve slots.

2027-01-02 Core profile review for d3d9.cpp. SV-01 and SV-02 retain the restart and swapchain fixes.
SV-04 retains the existing binding tables and simple controller opt-in (x86 registry fixture passed).
SV-05 retains bounded trace logging. The new list runs on menu input, with no disk access from drawing.
SV-03, SV-06 and SV-07 stay open. The change does not edit PumpXR, swapchain acquisition, waits, release
or GPU fences. SV-08 and SV-09 stay open. This build requires evidence of the pinned TXRFG link.

2027-01-02 Core 0.27.0 review. The Katorga display page saves RenderScale on
close. The native source bypasses NIS when larger than its output. No change
to the SV-01/02 restart and allocation handling, SV-04 bindings or SV-05 trace.
SV-03 and SV-06 through SV-09 stay open. Runtime limits use a read-only system
query. No new waits, release calls or changes to build.ps1.
