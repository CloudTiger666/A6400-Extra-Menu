"""Host-only unit tests for V5.3.0 Tab 7 open-source tooling and tables."""
from pathlib import Path
import importlib.util
import shutil
import struct
import subprocess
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

    def test_safe_reset_isp_error_handling_issue32(self):
        cc = shutil.which("cc") or shutil.which("clang") or shutil.which("gcc")
        if not cc:
            self.skipTest("no host C compiler available")
        harness = r'''
#define HOST_TEST 1
#define section(x) used
#include <assert.h>
#include <stdint.h>
#include <string.h>
#include <stdio.h>
#include "v5-tab7/mods/safe_reset.c"
#undef section

uint8_t __smod_bss[32];
static uint8_t fake_page[8192];
static char last_log[256];
static int last_log_len = 0;
static int fail_mem_open = 0;
static uint32_t fail_mmap_pgoff = 0xffffffffu;
static int has_vph_snap = 0;
static int has_lut_cb = 0;
static int fake_lut_cb_called = 0;

static void fake_lut_cb(void) { fake_lut_cb_called++; }

long host_sc3(long n, long a, long b, long c) {
    (void)b;
    if (n == 5) { /* open */
        const char *p = (const char *)a;
        if (strcmp(p, "/dev/mem") == 0) return fail_mem_open ? -1 : 10;
        if (strcmp(p, "/usr/lib/libObj.so") == 0) return 11;
        if (strcmp(p, "/tmp_bt/mods/safe_reset.log") == 0) return 12;
        if (strcmp(p, "/tmp_bt/mods/vph_stock.bin") == 0) return has_vph_snap ? 13 : -1;
        if (strcmp(p, "/tmp_bt/mods/lut_poff.ptr") == 0) return has_lut_cb ? 14 : -1;
        return -1;
    }
    if (n == 19) return (a == 11) ? 20862756L : 0; /* lseek */
    if (n == 3) { /* read */
        if (a == 13) {
            uint32_t rec[7] = { STOCK_SNAP_MAGIC, 0x11112222u, 2, 3, 4, 5, 0x00000001u };
            memcpy((void *)b, rec, sizeof(rec));
            return (long)sizeof(rec);
        }
        if (a == 14) {
            uint32_t rec[2] = { POFF_CB_MAGIC, 0x00200001u };
            /* Only used when host pointer fits in 32-bit; keep callback test without deref on 64-bit */
            (void)rec;
            return -1;
        }
        return 0;
    }
    if (n == 4 && a == 12) { /* write log */
        last_log_len = (c < (long)sizeof(last_log) - 1) ? (int)c : (int)sizeof(last_log) - 1;
        memcpy(last_log, (const void *)b, (size_t)last_log_len);
        last_log[last_log_len] = '\0';
        return c;
    }
    if (n == 10) return -1; /* unlink */
    return 0;
}

long host_sc6(long n, long a, long b, long c, long d, long e, long f) {
    (void)a; (void)b; (void)c; (void)d; (void)e;
    if (n == 192) { /* mmap2 */
        if ((uint32_t)f == fail_mmap_pgoff) return -1;
        memset(fake_page, 0, sizeof(fake_page));
        if ((uint32_t)f == (PA_2021.fc_gamma_pa >> 12)) {
            memcpy(fake_page + (PA_2021.fc_gamma_pa & 0xfffu), FC_GAMMA_STOCK, sizeof(FC_GAMMA_STOCK));
        }
        return (long)(uintptr_t)fake_page;
    }
    return 0;
}

int main(void) {
    (void)fake_lut_cb; (void)fake_lut_cb_called;
    /* 1. All 7 ISP tables succeed, VPH N/A -> SAFE_RESET_OK */
    SR->cfg_opt = 0;
    fail_mem_open = 0; fail_mmap_pgoff = 0xffffffffu; has_vph_snap = 0;
    safe_reset_cfg(0);
    assert(strncmp(last_log, "SAFE_RESET_OK cine=2 vph=2 isp=1 lcb=2 rm=00\n", 45) == 0);

    /* 2. Single write_table failure (color_b2_pa) -> restore_stock_isp fails -> SAFE_RESET_FAIL */
    fail_mmap_pgoff = PA_2021.color_b2_pa >> 12;
    safe_reset_cfg(0);
    assert(strncmp(last_log, "SAFE_RESET_FAIL cine=2 vph=2 isp=0 lcb=2 rm=00\n", 47) == 0);

    /* 3. refadr0 8KB mmap failure -> restore_stock_isp fails -> SAFE_RESET_FAIL */
    fail_mmap_pgoff = PA_2021.refadr0_pa >> 12;
    safe_reset_cfg(0);
    assert(strncmp(last_log, "SAFE_RESET_FAIL cine=2 vph=2 isp=0 lcb=2 rm=00\n", 47) == 0);

    /* 4. VPH succeeds while ISP fails -> SAFE_RESET_PARTIAL */
    has_vph_snap = 1;
    fail_mmap_pgoff = PA_2021.color_b2_pa >> 12;
    safe_reset_cfg(0);
    assert(strncmp(last_log, "SAFE_RESET_PARTIAL cine=2 vph=1 isp=0 lcb=2 rm=00\n", 50) == 0);

    /* 5. Both ISP and VPH succeed -> SAFE_RESET_OK */
    fail_mmap_pgoff = 0xffffffffu;
    safe_reset_cfg(0);
    assert(strncmp(last_log, "SAFE_RESET_OK cine=2 vph=1 isp=1 lcb=2 rm=00\n", 45) == 0);

    /* 6. /dev/mem open fails with VPH snapshot present -> SAFE_RESET_FAIL (vph=0, isp=0) */
    fail_mem_open = 1;
    safe_reset_cfg(0);
    assert(strncmp(last_log, "SAFE_RESET_FAIL cine=2 vph=0 isp=0 lcb=2 rm=00\n", 47) == 0);

    puts("ISSUE32_HOST_TESTS_OK");
    return 0;
}
'''
        with tempfile.TemporaryDirectory() as td:
            src = Path(td) / "test_sr.c"
            exe = Path(td) / "test_sr"
            src.write_text(harness, encoding="utf-8")
            subprocess.run([cc, "-I", str(REPO_ROOT), str(src), "-o", str(exe)], check=True)
            res = subprocess.run([str(exe)], check=True, capture_output=True, text=True)
            self.assertIn("ISSUE32_HOST_TESTS_OK", res.stdout)

    def test_display_cal_worker_timeout_lifecycle_issue33(self):
        cc = shutil.which("cc") or shutil.which("clang") or shutil.which("gcc")
        if not cc:
            self.skipTest("no host C compiler available")
        harness = r'''
#define HOST_TEST 1
#define section(x) used
#include <assert.h>
#include <stdint.h>
#include <string.h>
#include <stdio.h>
#include "v5-tab7/mods/display_cal.c"
#undef section

uint8_t __smod_bss[128];
static char last_log[256];
static int spawn_cnt = 0;
static int auto_exit_on_sleep = 0;

int host_spawn_worker(void *(*entry)(void *)) {
    (void)entry;
    spawn_cnt++;
    return 0;
}

long host_sc3(long n, long a, long b, long c) {
    if (n == 162) { /* nanosleep */
        if (auto_exit_on_sleep && __atomic_load_n(&DC->stop_worker, __ATOMIC_ACQUIRE)) {
            __atomic_store_n(&DC->worker_alive, 0u, __ATOMIC_RELEASE);
        }
        return 0;
    }
    if (n == 5) return 20;
    if (n == 4 && a == 20) {
        size_t k = (c < (long)sizeof(last_log) - 1) ? (size_t)c : sizeof(last_log) - 1;
        memcpy(last_log, (const void *)b, k);
        last_log[k] = '\0';
        return c;
    }
    return 0;
}

long host_sc6(long n, long a, long b, long c, long d, long e, long f) {
    (void)n; (void)a; (void)b; (void)c; (void)d; (void)e; (void)f;
    return -1;
}

int main(void) {
    memset(__smod_bss, 0, sizeof(__smod_bss));

    /* 1. Start worker -> normal stop -> restart cleanly */
    auto_exit_on_sleep = 1;
    assert(ensure_worker(DC) == 1);
    assert(spawn_cnt == 1 && DC->worker_started == 1 && DC->worker_alive == 1);
    assert(stop_worker_sync(DC) == 1);
    assert(DC->worker_started == 0 && DC->stop_worker == 0 && DC->worker_alive == 0);
    assert(ensure_worker(DC) == 1);
    assert(spawn_cnt == 2);

    /* 2. Stop timeout: worker stays alive -> stop_worker=1 & worker_started=1 preserved */
    auto_exit_on_sleep = 0;
    assert(stop_worker_sync(DC) == 0);
    assert(DC->worker_started == 1 && DC->stop_worker == 1 && DC->worker_alive == 1);
    assert(strncmp(last_log, "dcal_stop_to", 12) == 0);

    /* 3. Re-enable while stalled worker is still alive -> refused, no duplicate thread */
    assert(ensure_worker(DC) == 0);
    assert(spawn_cnt == 2);
    assert(DC->worker_started == 1 && DC->stop_worker == 1);
    assert(strncmp(last_log, "dcal_wk_busy", 12) == 0);

    /* 4. Stalled worker finally exits -> next ensure_worker reclaims and spawns */
    __atomic_store_n(&DC->worker_alive, 0u, __ATOMIC_RELEASE);
    assert(ensure_worker(DC) == 1);
    assert(spawn_cnt == 3);
    assert(DC->worker_started == 1 && DC->stop_worker == 0 && DC->worker_alive == 1);

    puts("ISSUE33_HOST_TESTS_OK");
    return 0;
}
'''
        with tempfile.TemporaryDirectory() as td:
            src = Path(td) / "test_dc.c"
            exe = Path(td) / "test_dc"
            src.write_text(harness, encoding="utf-8")
            subprocess.run([cc, "-I", str(REPO_ROOT), str(src), "-o", str(exe)], check=True)
            res = subprocess.run([str(exe)], check=True, capture_output=True, text=True)
            self.assertIn("ISSUE33_HOST_TESTS_OK", res.stdout)

    def test_issue34_shutter_passthrough_and_poweroff_race(self):
        """Regression test for Issue #34:
        1) Disabling ShutterSound via Row 1 in its 2-row submenu keeps hooks loaded (src=3 passthrough).
        2) KEY_POWER_OFF restore latches poweroff_latched so a debouncing worker cannot overwrite stock ISP."""
        core_src = (REPO_ROOT / "v5-tab7" / "mlv2" / "core_qemu.c").read_text(encoding="utf-8")
        self.assertIn("is_shutter_sub_mod(m) && m->enabled && m->hook_count > 0u", core_src)
        self.assertIn('ml_log("ss_pass"', core_src)

        lut_src = (REPO_ROOT / "v5-tab7" / "mods" / "film_sim_tab7.c").read_text(encoding="utf-8")
        self.assertIn("poweroff_latched", lut_src)
        self.assertIn("__atomic_store_n(&s->poweroff_latched, 1u, __ATOMIC_RELEASE)", lut_src)

        cc = shutil.which("cc") or shutil.which("clang") or shutil.which("gcc")
        if not cc:
            self.skipTest("No host C compiler available")
        harness = r'''
#include <assert.h>
#include <pthread.h>
#include <stdint.h>
#include <stdio.h>
#include <unistd.h>

typedef struct {
    volatile uint32_t pending_seq;
    volatile uint32_t applied_seq;
    volatile uint32_t isp_lock;
    volatile uint32_t poweroff_latched;
    volatile uint32_t keep_active;
    volatile uint32_t worker_in_debounce;
    volatile uint32_t stop_test;
    volatile uint32_t sim_isp_val; /* 0x4d9 = stock, 0x777 = LUT */
} state_t;

static state_t S;

static void apply_preset_sim(state_t *s) {
    while (__sync_lock_test_and_set(&s->isp_lock, 1u)) usleep(50);
    if (__atomic_load_n(&s->poweroff_latched, __ATOMIC_ACQUIRE)) {
        __sync_lock_release(&s->isp_lock);
        return;
    }
    s->sim_isp_val = 0x777u;
    __atomic_store_n(&s->keep_active, 1u, __ATOMIC_RELEASE);
    __sync_lock_release(&s->isp_lock);
}

static void poweroff_restore_sim(state_t *s) {
    __atomic_store_n(&s->poweroff_latched, 1u, __ATOMIC_RELEASE);
    __atomic_store_n(&s->keep_active, 0u, __ATOMIC_RELEASE);
    while (__sync_lock_test_and_set(&s->isp_lock, 1u)) usleep(50);
    uint32_t p = __atomic_load_n(&s->pending_seq, __ATOMIC_ACQUIRE);
    __atomic_store_n(&s->applied_seq, p, __ATOMIC_RELEASE);
    s->sim_isp_val = 0x4d9u;
    __sync_lock_release(&s->isp_lock);
}

static void *worker_fn(void *arg) {
    state_t *s = (state_t *)arg;
    while (!__atomic_load_n(&s->stop_test, __ATOMIC_ACQUIRE)) {
        if (__atomic_load_n(&s->poweroff_latched, __ATOMIC_ACQUIRE)) {
            usleep(500);
            continue;
        }
        uint32_t p = __atomic_load_n(&s->pending_seq, __ATOMIC_ACQUIRE);
        uint32_t a = __atomic_load_n(&s->applied_seq, __ATOMIC_ACQUIRE);
        if (p != a) {
            __atomic_store_n(&s->worker_in_debounce, 1u, __ATOMIC_RELEASE);
            usleep(4000); /* deterministic debounce window */
            __atomic_store_n(&s->worker_in_debounce, 0u, __ATOMIC_RELEASE);
            if (__atomic_load_n(&s->poweroff_latched, __ATOMIC_ACQUIRE)) continue;
            p = __atomic_load_n(&s->pending_seq, __ATOMIC_ACQUIRE);
            apply_preset_sim(s);
            __atomic_store_n(&s->applied_seq, p, __ATOMIC_RELEASE);
            continue;
        }
        usleep(200);
    }
    return NULL;
}

int main(void) {
    for (int iter = 0; iter < 20; iter++) {
        S = (state_t){0};
        S.sim_isp_val = 0x777u;
        pthread_t th;
        assert(pthread_create(&th, NULL, worker_fn, &S) == 0);
        __atomic_add_fetch(&S.pending_seq, 1u, __ATOMIC_SEQ_CST);
        while (!__atomic_load_n(&S.worker_in_debounce, __ATOMIC_ACQUIRE)) usleep(50);
        /* Trigger poweroff restore right inside the debounce window! */
        poweroff_restore_sim(&S);
        usleep(10000); /* wait well past debounce end */
        assert(S.sim_isp_val == 0x4d9u);
        assert(S.keep_active == 0u);
        __atomic_store_n(&S.stop_test, 1u, __ATOMIC_RELEASE);
        pthread_join(th, NULL);
    }
    puts("ISSUE34_HOST_TESTS_OK");
    return 0;
}
'''
        with tempfile.TemporaryDirectory() as td:
            src = Path(td) / "test_i34.c"
            exe = Path(td) / "test_i34"
            src.write_text(harness, encoding="utf-8")
            subprocess.run([cc, "-pthread", str(src), "-o", str(exe)], check=True)
            res = subprocess.run([str(exe)], check=True, capture_output=True, text=True)
            self.assertIn("ISSUE34_HOST_TESTS_OK", res.stdout)


if __name__ == "__main__":
    unittest.main()
