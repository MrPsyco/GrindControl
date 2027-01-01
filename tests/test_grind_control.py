import math
import os
import re
import sys
import unittest

ROOT = os.path.abspath(os.path.join(os.path.dirname(__file__), ".."))
sys.path.insert(0, os.path.join(ROOT, "scripts"))

import build_web_ui  # noqa: E402


def c_clamp(v, lo, hi):
    if not math.isfinite(v):
        return lo
    return max(lo, min(hi, v))


def c_round_tenth(v):
    if not math.isfinite(v):
        return 0.0
    x = v * 10.0
    r = math.floor(x + 0.5) if x >= 0 else math.ceil(x - 0.5)
    return r / 10.0


def counts_per_dial_unit(ring_teeth, pulley_teeth, units_per_rev, invert_dir):
    if (
        not math.isfinite(ring_teeth)
        or not math.isfinite(pulley_teeth)
        or not math.isfinite(units_per_rev)
        or ring_teeth <= 0
        or pulley_teeth <= 0
        or units_per_rev <= 0
    ):
        return 0.0
    sign = -1.0 if invert_dir else 1.0
    return sign * (65536.0 * (ring_teeth / pulley_teeth)) / units_per_rev


def burr_gap_um(dial, pitch_mm, units_per_rev):
    if (
        not math.isfinite(dial)
        or not math.isfinite(pitch_mm)
        or not math.isfinite(units_per_rev)
        or pitch_mm <= 0
        or units_per_rev <= 0
    ):
        return 0.0
    pos = max(0.0, dial)
    return (pos / units_per_rev) * pitch_mm * 1000.0


def counts_to_dial(total_counts, zero_offset, counts_per_unit, min_dial=0.0, max_dial=90.0):
    if not math.isfinite(counts_per_unit) or abs(counts_per_unit) < 1e-6:
        return c_clamp(min_dial, min_dial, max_dial)
    return c_clamp((total_counts - zero_offset) / counts_per_unit, min_dial, max_dial)


def dial_to_target_counts(zero_offset, dial, counts_per_unit):
    if not math.isfinite(dial) or not math.isfinite(counts_per_unit):
        return zero_offset
    prod = dial * counts_per_unit
    rounded = math.floor(prod + 0.5) if prod >= 0 else math.ceil(prod - 0.5)
    return zero_offset + int(rounded)


def delta_counts_to_pulses(delta_counts, microsteps_per_rev):
    if microsteps_per_rev <= 0:
        return 0
    val = delta_counts * (microsteps_per_rev / 65536.0)
    return int(math.floor(val + 0.5) if val >= 0 else math.ceil(val - 0.5))


def recover_position(
    saved_dial,
    saved_enc_ang,
    saved_zero_cnt,
    saved_last_cnt,
    saved_enc_valid,
    saved_has_zero_cnt,
    cur_enc_ang,
    cur_total_cnt,
    counts_per_unit,
    min_s=0.0,
    max_s=90.0,
):
    cnt_diff = abs(cur_total_cnt - saved_last_cnt)
    servo_has_carry = cur_total_cnt < 0 or cur_total_cnt >= 65536
    saved_had_carry = saved_last_cnt < 0 or saved_last_cnt >= 65536
    carry_reset = saved_had_carry and not servo_has_carry
    single_jump = (not saved_had_carry) and (not servo_has_carry) and (cnt_diff >= 16384)
    can_multi = (
        saved_has_zero_cnt
        and not carry_reset
        and not single_jump
        and cnt_diff < 500000
        and math.isfinite(counts_per_unit)
        and abs(counts_per_unit) >= 1e-6
    )
    if can_multi:
        dial = c_clamp(c_round_tenth((cur_total_cnt - saved_zero_cnt) / counts_per_unit), min_s, max_s)
        return dial, saved_zero_cnt, True

    recovered = c_clamp(saved_dial, min_s, max_s)
    if saved_enc_valid and math.isfinite(counts_per_unit) and abs(counts_per_unit) >= 1e-6:
        diff = int(cur_enc_ang) - int(saved_enc_ang)
        if diff > 32767:
            diff -= 65536
        if diff < -32768:
            diff += 65536
        if abs(diff) < 16384:
            recovered = c_clamp(c_round_tenth(recovered + (diff / counts_per_unit)), min_s, max_s)
    zero_cnt = cur_total_cnt - round(recovered * counts_per_unit)
    return recovered, zero_cnt, False


def plan_backlash(current_measured, target, backlash_units, max_setting):
    if not math.isfinite(current_measured) or not math.isfinite(target) or not math.isfinite(backlash_units) or backlash_units < 0.05:
        return False, target
    raw_over = c_round_tenth(target + backlash_units)
    over = min(max_setting, raw_over)
    if target > current_measured + 0.04 and over > target + 0.05:
        return True, over
    return False, target


class TestWebUiGenerator(unittest.TestCase):
    def test_generate_and_validate_html(self):
        size = build_web_ui.build_web_ui_header(ROOT)
        self.assertGreater(size, 30000)

        header_path = os.path.join(ROOT, "include", "web_ui_html.h")
        with open(header_path, "r", encoding="utf-8") as f:
            header_text = f.read()

        m = re.search(r'R"rawliteral\((.*)\)rawliteral"', header_text, re.DOTALL)
        self.assertIsNotNone(m, "rawliteral block missing")
        html = m.group(1)

        self.assertIn("<title>Grind Control</title>", html)
        self.assertIn("Grind <span>Control</span>", html)
        self.assertIn("Grind Size Chart &amp; Burr Gap", html)

        # Visible HTML must not contain grinder-specific CF64V strings
        html_no_js = re.sub(r"<script>.*</script>", "", html, flags=re.DOTALL)
        self.assertIsNone(re.search(r"cf64v", html_no_js, re.I), "CF64V found in visible HTML")
        # Ensure renderProfiles uses safe data-id delegation instead of inline onclick string interpolation
        self.assertNotIn("onclick=\"selectProfile(", html)
        self.assertIn('data-action="select"', html)

        # Verify all expected DOM IDs exist
        required_ids = [
            "hdrModeTag", "btnLangToggle", "dialSlider", "manualGrind", "methodTags", "grindTableBody",
            "profileList", "modalBg", "btnModalDelete",
            "motorSpeed", "backlashUnits", "pitchMm", "maxScale",
            "detMech", "mechRingTeeth", "mechPulleyTeeth", "mechUnitsPerRev", "chkInvertDir", "mechRatioPill", "btnSaveMech",
            "detDisplayPrev", "fbCanvas", "detGmConn", "gmCountPill", "gmStatusLine", "gmHost", "chkSyncToGm",
            "detOta", "fwVerPill", "otaChannel", "otaRepo", "btnSaveOtaRepo",
            "btnOtaCheck", "btnOtaGithubInstall", "otaGithubInfo",
            "otaFile", "btnOtaUpload", "otaProg", "otaFill", "otaStatus",
            "detWifiDiag", "wifiSsidPill", "wifiStatusLine", "diagIp", "diagUptime", "diagHeap", "diagDesync", "diagEofs", "diagGm",
        ]
        for dom_id in required_ids:
            self.assertIn(f'id="{dom_id}"', html, f"Missing id={dom_id}")

        # Verify English default and DE/EN I18N key parity
        self.assertIn('<html lang="en">', html)
        js_match = re.search(r"<script>(.*)</script>", html, flags=re.DOTALL)
        self.assertIsNotNone(js_match, "script block missing")
        js = js_match.group(1)
        i18n_match = re.search(r"const I18N = \{\s*en:\s*\{(.*?)\n  \},\s*de:\s*\{(.*?)\n  \}\s*\};", js, flags=re.DOTALL)
        self.assertIsNotNone(i18n_match, "I18N en/de blocks missing")
        en_keys = set(re.findall(r"^\s*([A-Za-z0-9_]+)\s*:", i18n_match.group(1), flags=re.MULTILINE))
        de_keys = set(re.findall(r"^\s*([A-Za-z0-9_]+)\s*:", i18n_match.group(2), flags=re.MULTILINE))
        self.assertGreater(len(en_keys), 100, "I18N dictionary unexpectedly small")
        self.assertEqual(en_keys, de_keys, f"I18N mismatch: en-de={en_keys - de_keys}, de-en={de_keys - en_keys}")

        # Ensure every data-i18n* attribute references a valid I18N key
        for attr in ("data-i18n", "data-i18n-ph", "data-i18n-title", "data-i18n-aria"):
            for key in re.findall(rf'{attr}="([^"]+)"', html_no_js):
                self.assertIn(key, en_keys, f"Missing I18N key '{key}' for {attr}")

        # Verify Settings card ordering
        tab_settings = html[html.index('id="tab-settings"'):]
        order_markers = [
            "Motor &amp; Calibration",
            'id="detMech"',
            'id="detDisplayPrev"',
            'id="detGmConn"',
            'id="detOta"',
            'id="detWifiDiag"',
        ]
        positions = [tab_settings.index(marker) for marker in order_markers]
        self.assertEqual(positions, sorted(positions), f"Settings card order mismatch: {positions}")


class TestGrinderMath(unittest.TestCase):
    def test_mechanics_ratios_and_guards(self):
        cf_c = counts_per_dial_unit(110.0, 20.0, 120.0, True)
        self.assertAlmostEqual(cf_c, -3003.7333333, places=4)
        df_c = counts_per_dial_unit(96.0, 16.0, 100.0, False)
        self.assertAlmostEqual(df_c, 3932.16, places=4)
        self.assertEqual(counts_per_dial_unit(110.0, 0.0, 120.0, True), 0.0)
        self.assertEqual(counts_per_dial_unit(110.0, 20.0, float("nan"), True), 0.0)

    def test_burr_gap_um(self):
        self.assertAlmostEqual(burr_gap_um(20.0, 0.75, 120.0), 125.0, places=3)
        self.assertAlmostEqual(burr_gap_um(25.0, 1.0, 100.0), 250.0, places=3)
        self.assertEqual(burr_gap_um(20.0, 0.75, 0.0), 0.0)
        self.assertEqual(burr_gap_um(20.0, -0.5, 120.0), 0.0)
        self.assertEqual(burr_gap_um(float("nan"), 0.75, 120.0), 0.0)

    def test_counts_and_pulses_conversions(self):
        c = counts_per_dial_unit(110.0, 20.0, 120.0, True)
        self.assertEqual(counts_to_dial(0, 0, 0.0), 0.0)
        self.assertAlmostEqual(counts_to_dial(-30037, 0, c), 10.0, places=2)
        t_cnt = dial_to_target_counts(-1000, 25.5, c)
        self.assertAlmostEqual(counts_to_dial(t_cnt, -1000, c), 25.5, places=3)
        self.assertEqual(delta_counts_to_pulses(65536, 3200), 3200)
        self.assertEqual(delta_counts_to_pulses(-32768, 3200), -1600)
        self.assertEqual(delta_counts_to_pulses(1000, 0), 0)

    def test_multi_turn_soft_reboot_recovery(self):
        c = counts_per_dial_unit(110.0, 20.0, 120.0, True)
        zero = -10000
        # 25.5 units away from zero
        cnt = zero + round(25.5 * c)
        dial, z_out, multi = recover_position(
            25.5, cnt & 0xFFFF, zero, cnt, True, True, cnt & 0xFFFF, cnt, c
        )
        self.assertTrue(multi)
        self.assertEqual(z_out, zero)
        self.assertAlmostEqual(dial, 25.5, places=1)

    def test_power_cycle_carry_reset_recovery(self):
        c = counts_per_dial_unit(110.0, 20.0, 120.0, True)
        # Before power loss: multi-turn counts -15975 (carry != 0), enc_ang = 49561
        # After power loss: carry reset to 0, enc_ang stayed 49561 -> currentTotalCounts = 49561
        dial, z_out, multi = recover_position(
            25.7, 49561, 61200, -15975, True, True, 49561, 49561, c
        )
        self.assertFalse(multi)
        self.assertAlmostEqual(dial, 25.7, places=1)
        self.assertEqual(z_out, 49561 - round(25.7 * c))

    def test_16bit_wrap_around_on_cold_boot(self):
        c = counts_per_dial_unit(110.0, 20.0, 120.0, True)
        # Motor drifted -1500 counts across 0 -> wrapped from 500 to 64536 (-1500 counts -> +0.5 units for inverted dir)
        dial, _, multi = recover_position(
            20.0, 500, 0, 500, True, True, 64536, 64536, c
        )
        self.assertFalse(multi)
        self.assertAlmostEqual(dial, 20.5, places=1)

    def test_legacy_nvs_without_zero_ok(self):
        c = counts_per_dial_unit(110.0, 20.0, 120.0, True)
        dial, _, multi = recover_position(
            18.3, 0, 0, 0, False, False, 12345, 12345, c
        )
        self.assertFalse(multi)
        self.assertAlmostEqual(dial, 18.3, places=1)

    def test_backlash_planning_and_clamp(self):
        self.assertEqual(plan_backlash(20.0, 25.5, 0.8, 90.0), (True, 26.3))
        self.assertEqual(plan_backlash(25.5, 20.0, 0.8, 90.0), (False, 20.0))
        self.assertEqual(plan_backlash(88.0, 89.6, 0.8, 90.0), (True, 90.0))
        self.assertEqual(plan_backlash(89.5, 90.0, 0.8, 90.0), (False, 90.0))


class TestFirmwareConfigVersion(unittest.TestCase):
    def test_version_under_1_0_and_universal_names(self):
        cfg_path = os.path.join(ROOT, "include", "config.h")
        with open(cfg_path, "r", encoding="utf-8") as f:
            cfg = f.read()
        m = re.search(r'#define\s+GRINDCONTROL_FW_VERSION\s+"v(\d+)\.(\d+)\.(\d+)"', cfg)
        self.assertIsNotNone(m, "GRINDCONTROL_FW_VERSION macro missing")
        self.assertEqual(int(m.group(1)), 0, "Firmware major version must remain < 1.0 until approved")
        self.assertIn('GRINDCONTROL_FW_VERSION "v0.9.8"', cfg)
        self.assertIn('DEFAULT_GAGGIMATE_HOST = "gaggimate.local"', cfg)
        self.assertNotIn("192.168.", cfg)
        self.assertIn('DEFAULT_GITHUB_REPO = "MrPsyco/GrindControl"', cfg)
        self.assertIn('DEFAULT_OTA_CHANNEL = "stable"', cfg)
        self.assertIn('MDNS_HOSTNAME = "grindcontrol"', cfg)
        self.assertIn('SETUP_AP_SSID = "GrindControl-Setup"', cfg)

        pio_path = os.path.join(ROOT, "platformio.ini")
        with open(pio_path, "r", encoding="utf-8") as f:
            pio = f.read()
        self.assertNotIn("192.168.", pio)
        self.assertNotIn("COM3", pio)

        lic_path = os.path.join(ROOT, "LICENSE")
        self.assertTrue(os.path.isfile(lic_path), "LICENSE missing")
        with open(lic_path, "r", encoding="utf-8") as f:
            self.assertIn("GNU GENERAL PUBLIC LICENSE", f.read())

        wf_page = os.path.join(ROOT, "webflasher", "index.html")
        self.assertTrue(os.path.isfile(wf_page), "webflasher/index.html missing")
        with open(wf_page, "r", encoding="utf-8") as f:
            wf_html = f.read()
        for expected in ["esp-web-tools", "manifest-stable.json", "manifest-nightly.json"]:
            self.assertIn(expected, wf_html)

        for rel in [
            os.path.join("docs", "wiring.svg"),
            os.path.join("docs", "assembly.md"),
            os.path.join("docs", "other-grinders.md"),
            os.path.join("docs", "images", "hero-cf64v.jpg"),
            os.path.join("docs", "images", "demo.webp"),
            os.path.join("docs", "images", "webui-grinder.png"),
            os.path.join("docs", "images", "webui-settings.png"),
        ]:
            self.assertTrue(os.path.isfile(os.path.join(ROOT, rel)), f"Missing doc asset: {rel}")

    def test_github_release_workflow_and_ota_security(self):
        wf_path = os.path.join(ROOT, ".github", "workflows", "release.yml")
        self.assertTrue(os.path.isfile(wf_path), "GitHub Actions workflow missing")
        with open(wf_path, "r", encoding="utf-8") as f:
            wf = f.read()
        for expected in [
            "manifest.json", "sha256", "stable", "nightly", "GRINDCONTROL_FW_VERSION",
            "merge_factory_bin.py", "firmware-factory.bin", "gh-pages",
        ]:
            self.assertIn(expected, wf)

        ota_cpp = os.path.join(ROOT, "src", "github_ota.cpp")
        with open(ota_cpp, "r", encoding="utf-8") as f:
            ota = f.read()
        self.assertIn("esp_crt_bundle_attach", ota)
        self.assertIn("mbedtls_sha256_finish", ota)
        self.assertIn("https://objects.githubusercontent.com/", ota)
        self.assertIn("https://release-assets.githubusercontent.com/", ota)
        self.assertNotIn("setInsecure", ota)

    def test_repo_and_url_validation_rules(self):
        def sanitize_repo(raw):
            s = raw.strip()
            if s.startswith("https://github.com/"):
                s = s[19:]
            elif s.startswith("http://github.com/"):
                s = s[18:]
            s = s.rstrip("/")
            if s.endswith(".git"):
                s = s[:-4]
            s = s.rstrip("/")
            if len(s) < 3 or len(s) > 80 or ".." in s:
                return None
            parts = s.split("/")
            if len(parts) != 2 or not parts[0] or not parts[1]:
                return None
            if not all(re.match(r"^[A-Za-z0-9._-]+$", p) for p in parts):
                return None
            return s

        def is_trusted_url(url):
            if not url or len(url) > 512 or any(c <= " " or c in "\"'" for c in url):
                return False
            return (
                url.startswith("https://github.com/")
                or url.startswith("https://objects.githubusercontent.com/")
                or url.startswith("https://release-assets.githubusercontent.com/")
            )

        self.assertEqual(sanitize_repo("https://github.com/MrPsyco/GrindControl.git"), "MrPsyco/GrindControl")
        self.assertEqual(sanitize_repo("MrPsyco/GrindControl/"), "MrPsyco/GrindControl")
        self.assertIsNone(sanitize_repo("MrPsyco/../evil"))
        self.assertIsNone(sanitize_repo("onlyowner"))
        self.assertIsNone(sanitize_repo("a/b/c"))
        self.assertTrue(is_trusted_url("https://github.com/MrPsyco/GrindControl/releases/download/v0.9.6/firmware.bin"))
        self.assertTrue(is_trusted_url("https://objects.githubusercontent.com/github-production-release-asset/foo.bin"))
        self.assertFalse(is_trusted_url("http://github.com/MrPsyco/GrindControl/firmware.bin"))
        self.assertFalse(is_trusted_url("https://evil.example.com/firmware.bin"))


if __name__ == "__main__":
    unittest.main()
