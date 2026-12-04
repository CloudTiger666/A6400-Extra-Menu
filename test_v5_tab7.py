"""Host-only unit tests for V5.3.0 Tab 7 open-source tooling and tables."""
from pathlib import Path
import importlib.util
import struct
import tempfile
import unittest

REPO_ROOT = Path(__file__).resolve().parent
V5_ROOT = REPO_ROOT / "v5-tab7"


def load_module(name: str, path: Path):
    spec = importlib.util.spec_from_file_location(name, str(path))
    mod = importlib.util.module_from_spec(spec)
    assert spec and spec.loader
    spec.loader.exec_module(mod)
    return mod


class V5Tab7Tests(unittest.TestCase):
    def test_v5_tree_layout_and_required_files(self):
        required = [
            "mlv2/core_qemu.c",
            "mlv2/mlv2.h",
            "mlv2/mlv2_sys.h",
            "mlv2/mlv2_guard.c",
            "mlv2/package.py",
            "mods/film_sim_tab7.c",
            "mods/sd_raw_reader.h",
            "mods/film_sim_tab7_data.h",
            "mods/sd_lut_pack.c",
            "mods/shutter_sound.c",
            "mods/perf_fix.c",
            "mods/display_cal.c",
            "mods/cine422.c",
            "mods/safe_reset.c",
            "mods/rear_lcd_60fps.c",
            "mods/wifi_5ghz.c",
            "mods/mods_tab_look_qemu.c",
            "tools/build_tab7.sh",
            "tools/pack_mod_v2.py",
            "tools/gen_data.py",
            "tools/make_tab_icon_zh.py",
            "tools/cube2a6400.py",
            "tools/reset_stock_isp.c",
            "tools/freekb.c",
            "tools/build_color_reset_pkg.py",
            "tools/build_v5_packages.py",
        ]
        for rel in required:
            self.assertTrue((V5_ROOT / rel).is_file(), f"missing {rel}")

    def test_pack_mod_v2_helpers_and_submenu(self):
        pm = load_module("pack_mod_v2", V5_ROOT / "tools" / "pack_mod_v2.py")
        self.assertEqual(pm.fnv1a_32(b""), 0x811C9DC5)
        tmpl, fix = pm.thumb_abs_template(0x15BB5318, 0x25, 12)
        self.assertEqual(len(tmpl), 12)
        self.assertEqual(fix, 8)
        sub = pm.pack_submenu_table([("LUT 快捷鍵", 0, ["長按 MENU", "長按 C1"])], 0, 8, 0x41)
        magic, n_items, bss_off, _, cfg_off = struct.unpack_from("<IBBHI", sub, 0)
        self.assertEqual(magic, pm.SUBMENU_MAGIC)
        self.assertEqual(n_items, 1)
        self.assertEqual(bss_off, 0)
        self.assertEqual(cfg_off, 0x41)
        smod = pm.pack_smod_v2("TestMod", b"\x00\xbf\x00\xbf", on_off=1, bss_size=8)
        self.assertEqual(smod[:4], b"SMOD")

    def test_gen_data_packs_only(self):
        gd = load_module("gen_data", V5_ROOT / "tools" / "gen_data.py")
        with tempfile.TemporaryDirectory() as td:
            pdir = Path(td) / "lut_packs"
            gd.emit_packs(pdir)
            files = sorted(p.name for p in pdir.glob("*.bin"))
            self.assertEqual(len(files), 4)
            for fn in files:
                blob = (pdir / fn).read_bytes()
                self.assertEqual(len(blob), 40)
                self.assertEqual(blob[:4], b"FSLP")

    def test_cube2a6400_identity_and_demo_pack(self):
        c2a = load_module("cube2a6400", V5_ROOT / "tools" / "cube2a6400.py")
        with tempfile.TemporaryDirectory() as td:
            cube_path = Path(td) / "identity.cube"
            lines = ["TITLE \"Identity\"", "LUT_3D_SIZE 2"]
            for b in (0, 1):
                for g in (0, 1):
                    for r in (0, 1):
                        lines.append(f"{r:.6f} {g:.6f} {b:.6f}")
            cube_path.write_text("\n".join(lines) + "\n", encoding="utf-8")
            size, title, domain_min, domain_max, grid = c2a.parse_cube(cube_path)
            self.assertEqual(size, 2)
            self.assertEqual(title, "Identity")
            self.assertEqual(domain_min, [0.0, 0.0, 0.0])
            self.assertEqual(domain_max, [1.0, 1.0, 1.0])
            self.assertEqual(len(grid), 8)
            out_bin = Path(td) / "identity.bin"
            c2a.convert_single_cube(cube_path, out_bin, "IDENTITY")
            blob = out_bin.read_bytes()
            self.assertEqual(len(blob), 1888)
            self.assertEqual(blob[:4], b"FLUT")


if __name__ == "__main__":
    unittest.main()
