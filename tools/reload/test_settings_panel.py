"""Integration wiring guards complement the executable layout/input tests."""
import unittest
from pathlib import Path

ROOT = Path(__file__).resolve().parents[2]
SOURCE = (ROOT / "spikes/view_matrix/d3d9.cpp").read_text(encoding="utf-8")
OVERLAY = (ROOT / "spikes/view_matrix/vr_menu_overlay.h").read_text(encoding="utf-8")


class SettingsPanelTests(unittest.TestCase):
    def test_aggregate_trigger_and_weapon_hand_selection(self):
        self.assertIn("ReadPanelTrigger(g_actFire, pollOff)", SOURCE)
        self.assertIn("ReadPanelTrigger(g_actAltFire, pollOff)", SOURCE)
        # g_actFire is the weapon-hand trigger in both layouts and the menu ray
        # leaves the same controller, so neither may name a physical side.
        self.assertIn("panelPointerHeld = panelRt > 0.5f || getBool(g_actUiSelect)", SOURCE)
        self.assertIn("UpdateVrUiPointer(rt,true);", SOURCE)
        overlay = (ROOT / "spikes/view_matrix/vr_menu_overlay.h").read_text(encoding="utf-8")
        self.assertIn("VrUiRotate(g_handAimOrientation[AimHand()],{0,0,-1})", overlay)
        self.assertNotIn("g_handLastPos[1]", overlay)
        self.assertIn("panelClick.Update(true, panelPointerHeld)", SOURCE)
        self.assertIn("panelClick.Update(false, false)", SOURCE)

    def test_shared_measured_backbuffer_layout(self):
        self.assertEqual(SOURCE.count("settingspanel::Make("), 2)
        self.assertIn("(int)panelDesc.Width,(int)panelDesc.Height", SOURCE)
        self.assertIn("width=(int)Rd(g_panelBackW),height=(int)Rd(g_panelBackH)", SOURCE)
        self.assertIn("dev->SetViewport(&panelOldVp)", SOURCE)
        self.assertIn("settingspanel::RowAt(layout,height,screenU,screenV)", SOURCE)
        self.assertIn("VrUiProjectEye(eye,A,a)", OVERLAY)  # beam starts in physical space
        self.assertIn("VrUiProjectPointerPoint(eye,B,b)", OVERLAY)
        self.assertIn("VrUiProjectPointerPoint(eye,point,projected)", OVERLAY)
        self.assertIn("if(!Rd(g_panelOpen))return VrUiProjectEye", OVERLAY)

    def test_minimal_settings_do_not_save_hidden_calibration(self):
        self.assertIn("kMinimalRoot[]", SOURCE)
        self.assertIn("kMinimalControls[]", SOURCE)
        self.assertIn("page != 0 && page != 1 && page != 10 && page != 11", SOURCE)
        self.assertIn("PanelSaveRow(PanelIdForPage(page, i), path)", SOURCE)

    def test_optional_hint_gate_does_not_change_fsm(self):
        start = SOURCE.index("static void DrawNextReloadHint(IDirect3DDevice9* dev)")
        self.assertIn("if (!Rd(g_reloadHintsEnabled)) return;", SOURCE[start:start + 180])
        self.assertIn('WritePrivateProfileStringA("Input", "ReloadHints", v, path)', SOURCE)
        self.assertIn('GetPrivateProfileIntA("Input","ReloadHints",0,path)', SOURCE)
        self.assertIn('GetPrivateProfileIntA("Render","VrSettingsMinimal",0,path)', SOURCE)

    def test_session_only_test_preserves_exact_ini_restore_lease(self):
        save = SOURCE[SOURCE.index("void PanelSave() {"):SOURCE.index("void PanelRowText(")]
        self.assertLess(save.index("if (g_vrSettingsSessionOnly)"), save.index("IniPath(path)"))
        self.assertIn('GetPrivateProfileIntA("Diagnostic","VrSettingsSessionOnly",0,path)', SOURCE)
        config = (ROOT / "tools/reload/prepare_vr_settings_rifle_test.ps1").read_text(encoding="utf-8")
        self.assertIn("$targets['Diagnostic/VrSettingsSessionOnly']='1'", config)

    def test_tmd_help_matches_shipped_sense_actions(self):
        # Paths are checked action by action in test-xr-binding-profiles.cpp.
        for action, key in (("impulse", "Impulse"), ("ageyoung", "AgeYoung")):
            self.assertRegex(SOURCE, r'xrbind::Path\("%s"\),\s+"%s"' % (action, key))
        # test-controller-guide.cpp verifies actual left/right Sense and Index names.
        self.assertIn("const auto off=GuideLayout().off(pl);", SOURCE)
        self.assertIn('"%s  IMPULSE",off.trigger', SOURCE)
        self.assertIn('"%s  AGE / RENOVATE",off.first', SOURCE)
        self.assertIn('"%s  GRAVITY",off.grip', SOURCE)
        self.assertIn('case PR_TMD_HELP_IMPULSE: case PR_TMD_HELP_AGE: case PR_TMD_HELP_RULES:', SOURCE)

    def test_handedness_rows_are_reachable_in_both_menus(self):
        full = SOURCE[SOURCE.index("const uint8_t kPageRows["):SOURCE.index("const char* kPageName[")]
        minimal = SOURCE[SOURCE.index("const int kMinimalControls[]"):SOURCE.index("inline int PanelCountForPage")]
        for rows in (full, minimal):
            self.assertIn("PR_LEFTHAND", rows)
            self.assertIn("PR_SWAPSTICKS", rows)
            self.assertIn("PR_LASER", rows)
        # Bindings freeze at attach: the menu edits the pending value only.
        self.assertIn("(g_leftHandedPending != g_leftHanded) ? \"  *RESTART*\"", SOURCE)
        self.assertIn('GetPrivateProfileIntA("Input", "LeftHanded", 0, path)', SOURCE)
        self.assertIn('GetPrivateProfileIntA("Input", "SwapSticks", 0, path)', SOURCE)

    def test_controls_come_from_the_shared_binding_table(self):
        table = (ROOT / "spikes/view_matrix/xr_binding_profiles.h").read_text(encoding="utf-8")
        suggest = SOURCE[SOURCE.index("} fixed[] = {"):SOURCE.index("const char* hp[2]")]
        import re
        used = set(re.findall(r'xrbind::Path\("(\w+)"\)', SOURCE)) | set(re.findall(r'\{ g_act\w+, "(\w+)" \}', suggest))
        self.assertEqual(used, set(re.findall(r'^    \{"(\w+)",', table, re.M)))
        self.assertNotIn("khr/generic_controller\",", SOURCE)

    def test_centurion_probe_does_not_write_a_new_shot_direction(self):
        start = SOURCE.index('if(g_centurionAimProbe&&am==11')
        end = SOURCE.index('if(g_sniperOpticalAccuracy)NativeScopeShotReceipt', start)
        audit = SOURCE[start:end]
        self.assertIn('Rd(g_gunVerts)==5799', audit)
        self.assertIn('LegacyGunAimDir(expected)', audit)
        self.assertIn('BuildGunC(C)', audit)
        self.assertIn('spread/recoil NOT removed', audit)
        self.assertNotIn('RotateTrace(', audit)
        self.assertNotIn('weapontrace::Align(', audit)
        self.assertIn('GetPrivateProfileIntA("Diagnostic","CenturionAimProbe",0,path)', SOURCE)


if __name__ == "__main__":
    unittest.main()
