/* SD_LUT_Pack: SMOD v2 nested submenu mod for Tab 7 ("Load SD LUT Pack" + LUT Hotkey).
 * Writes /tmp_bt/mods/lut_pack.cfg + /tmp_bt/mods/lut_hotkey.cfg (and persists hotkey
 * across reboots in /tmp/a6400-luthk.cfg).
 */
#include <stdint.h>

#define CFG_PATH       "/tmp_bt/mods/lut_pack.cfg"
#define HK_RAM_PATH    "/tmp_bt/mods/lut_hotkey.cfg"
#define HK_PERSIST     "/tmp/a6400-luthk.cfg"
#define PACK_DIR       "/tmp_bt/mods/"
#define LOG_PATH       "/tmp_bt/mods/sd_lut_pack.log"

/* Written directly by Mod Loader v2 from submenu UI before on() / on change.
 * 5 items:
 *   [0] pack_idx     (0..4: All 10, Fuji+Pol, Kodak+Agfa, Mono, SD Only 18)
 *   [1] contrast_idx (0..3)
 *   [2] sat_idx      (0..2)
 *   [3] strength_idx (0..2)
 *   [4] hotkey_idx   (0=Hold MENU, 1=Hold C1, 2=Hold C2/Del, 3=Hold AEL, 4=OFF)
 */
extern uint8_t __smod_bss[] __attribute__((visibility("hidden")));
#define sd_pack_cfg ((volatile uint8_t *)__smod_bss)

static long sc3(long n, long a, long b, long c) {
    register long r0 __asm__("r0") = a, r1 __asm__("r1") = b, r2 __asm__("r2") = c;
    register long r7 __asm__("r7") = n;
    __asm__ volatile("svc #0" : "+r"(r0) : "r"(r1), "r"(r2), "r"(r7) : "memory");
    return r0;
}

static void copy_pack_path(uint8_t idx, uint8_t *dst) {
    if (idx >= 4u) {
        /* Mode 4 = SD-Only 18 slots (empty pack path, FilmSimLUT uses cfg[5]==4) */
        dst[0] = 0u;
        return;
    }
    static const char PACK_DIR_S[] = PACK_DIR;
    static const char PACK_FILES[4][24] = {
        "Sony-Fuji-Film-13.bin",
        "Fuji-Classics-7.bin",
        "Kodak-Cinema-5.bin",
        "Mono-Acros-2.bin",
    };
    const char *dir = PACK_DIR_S;
    const char *fn = PACK_FILES[idx];
    int n = 0;
    for (int i = 0; dir[i] && n < 63; i++) dst[n++] = (uint8_t)dir[i];
    for (int i = 0; fn[i] && n < 63; i++) dst[n++] = (uint8_t)fn[i];
}

static void write_hotkey(uint8_t hk, int persist) {
    if (hk > 4u) hk = 0u;
    uint8_t b[16];
    for (int i = 0; i < 16; i++) b[i] = 0u;
    b[0] = 'L'; b[1] = 'T'; b[2] = 'H'; b[3] = 'K';
    b[4] = 1u;
    b[5] = hk;
    b[6] = (uint8_t)(hk ^ 0x5au);
    int fd = (int)sc3(5, (long)HK_RAM_PATH, 0x241, 0644);
    if (fd >= 0) {
        sc3(4, fd, (long)b, 16);
        sc3(6, fd, 0, 0);
    }
    if (persist) {
        int pfd = (int)sc3(5, (long)HK_PERSIST, 0x241, 0644);
        if (pfd >= 0) {
            sc3(4, pfd, (long)b, 16);
            sc3(6, pfd, 0, 0);
        }
    }
}

static int load_persist_hotkey(uint8_t *out_hk) {
    int fd = (int)sc3(5, (long)HK_PERSIST, 0, 0);
    if (fd < 0) return 0;
    uint8_t b[16];
    long r = sc3(3, fd, (long)b, 16);
    sc3(6, fd, 0, 0);
    if (r < 7 || b[0] != 'L' || b[1] != 'T' || b[2] != 'H' || b[3] != 'K' || b[4] != 1u) return 0;
    if (b[5] > 4u || b[6] != (uint8_t)(b[5] ^ 0x5au)) return 0;
    *out_hk = b[5];
    return 1;
}

static void write_cfg(int enabled) {
    uint8_t buf[80];
    for (int i = 0; i < (int)sizeof(buf); i++) buf[i] = 0;
    buf[0] = 'F'; buf[1] = 'L'; buf[2] = 'C'; buf[3] = 'F';
    buf[4] = (uint8_t)(enabled ? 1u : 0u);
    buf[5] = sd_pack_cfg[0];
    buf[6] = sd_pack_cfg[1];
    buf[7] = sd_pack_cfg[2];
    buf[8] = sd_pack_cfg[3];
    buf[9] = sd_pack_cfg[4];
    copy_pack_path(sd_pack_cfg[0], buf + 16);
    int fd = (int)sc3(5, (long)CFG_PATH, 0x241, 0644);
    if (fd >= 0) {
        sc3(4, fd, (long)buf, (long)sizeof(buf));
        sc3(6, fd, 0, 0);
    }
}

static void log_cfg(int on) {
    char b[64];
    int n = 0;
    const char *hdr = "sd_pack on=";
    while (hdr[n]) { b[n] = hdr[n]; n++; }
    b[n++] = (char)('0' + (on ? 1 : 0));
    b[n++] = ' '; b[n++] = 'p'; b[n++] = '='; b[n++] = (char)('0' + (sd_pack_cfg[0] & 7u));
    b[n++] = ' '; b[n++] = 'c'; b[n++] = '='; b[n++] = (char)('0' + (sd_pack_cfg[1] & 7u));
    b[n++] = ' '; b[n++] = 's'; b[n++] = '='; b[n++] = (char)('0' + (sd_pack_cfg[2] & 7u));
    b[n++] = ' '; b[n++] = 'k'; b[n++] = '='; b[n++] = (char)('0' + (sd_pack_cfg[3] & 7u));
    b[n++] = ' '; b[n++] = 'h'; b[n++] = '='; b[n++] = (char)('0' + (sd_pack_cfg[4] & 7u));
    b[n++] = '\n';
    int fd = (int)sc3(5, (long)LOG_PATH, 0x241, 0644);
    if (fd >= 0) {
        sc3(4, fd, (long)b, n);
        sc3(6, fd, 0, 0);
    }
}

__attribute__((section(".text.sdpack_life"), used))
void sdpack_life(int on) {
    if (on == 3) {
        uint8_t hk = 0u;
        if (load_persist_hotkey(&hk)) {
            sd_pack_cfg[4] = hk;
        }
        write_hotkey(sd_pack_cfg[4], 0);
        write_cfg(1);
        log_cfg(1);
        return;
    }
    write_hotkey(sd_pack_cfg[4], (on != 0) ? 1 : 0);
    write_cfg(on);
    log_cfg(on);
}
