/* rear_lcd_60fps.c — Universal SMOD v2 RAM-only mod for Sony ILCE-6400 (FW 2.00 2019/2021).
 * Unlocks 59.94 fps (60 fps NTSC / 50 fps PAL) Rear LCD Live-View while Display Quality = High
 * remains active for EVF. Hooks libbackup.so Backup_read(+0x1204) in RAM only (zero Backup.bin writes).
 * Persists user ON/OFF preference in /tmp/a6400-lcd60.cfg (default ON; "SOFF" handshake with core.bin).
 */
#include <stdint.h>

#define BK4_NOADAPTER_HIGH_LCD_EE_FPS  0x01071489u
#define EE_FPS_MODE_60FPS              0x01u
#define PANEL_DEV_REAR_LCD             1
#define MOUNT_ADAPTER_LAEA_2_4         2u
#define MOUNT_ADAPTER_LAEA_1_3         3u

struct rear_lcd_60fps_state {
    uint32_t enabled;
    uint32_t override_count;
    uint32_t read_hits;
    uint32_t live_apply_count;
    uint32_t last_panel_dev;
    uint32_t last_adapter;
    uint32_t last_orig_val;
    uint32_t toggle_seq;
};

_Static_assert(sizeof(struct rear_lcd_60fps_state) == 32u, "state size must match --bss 32");

extern uint32_t __smod_bss[] __attribute__((visibility("hidden"), aligned(4)));
#define R_STATE ((volatile struct rear_lcd_60fps_state *)(void *)__smod_bss)

extern int rlcd_orig_backup_read(uint32_t id, void *buf);
extern uint32_t rlcd_get_mount_adapter_type(void);
extern int rlcd_get_panel_out_device(void);
extern void rlcd_set_ee_fps_no_adapter(int dev);

static const char PERSIST_CFG[] = "/tmp/a6400-lcd60.cfg";

static long sc3(long n, long a, long b, long c) {
    register long r0 __asm__("r0") = a, r1 __asm__("r1") = b, r2 __asm__("r2") = c;
    register long r7 __asm__("r7") = n;
    __asm__ volatile("svc #0" : "+r"(r0) : "r"(r1), "r"(r2), "r"(r7) : "memory");
    return r0;
}

static inline uint32_t target_bk4_id(void) {
    uint32_t id;
    __asm__ volatile(
        "movw %0, #0x1489\n\t"
        "movt %0, #0x0107"
        : "=r"(id)
    );
    return id;
}

static void save_persist_cfg(uint8_t on) {
    uint8_t b[16];
    for (int i = 0; i < 16; i++) b[i] = 0u;
    b[0] = 'L'; b[1] = 'C'; b[2] = 'D'; b[3] = '6';
    b[4] = 1u;
    b[5] = on ? 1u : 0u;
    b[6] = (uint8_t)(b[5] ^ 0x5au);
    int fd = (int)sc3(5, (long)PERSIST_CFG, 0x241 /* O_WRONLY|O_CREAT|O_TRUNC */, 0644);
    if (fd >= 0) {
        sc3(4, fd, (long)b, 16);
        sc3(6, fd, 0, 0);
    }
}

static int load_persist_cfg(uint8_t *out_on) {
    int fd = (int)sc3(5, (long)PERSIST_CFG, 0, 0);
    if (fd < 0) return 0;
    uint8_t b[16];
    long r = sc3(3, fd, (long)b, 16);
    sc3(6, fd, 0, 0);
    if (r < 7 || b[0] != 'L' || b[1] != 'C' || b[2] != 'D' || b[3] != '6' || b[4] != 1u) return 0;
    if (b[5] > 1u || b[6] != (uint8_t)(b[5] ^ 0x5au)) return 0;
    *out_on = b[5];
    return 1;
}

__attribute__((visibility("default")))
int rlcd_hook_backup_read(uint32_t id, void *buf) {
    int rc = rlcd_orig_backup_read(id, buf);
    /* CRITICAL: Real Sony libbackup.so Backup_read() returns byte count read (1 or 2, >= 0)
     * on success and negative (< 0) on error! Never check (rc != 0) or all real reads are skipped! */
    if (rc < 0 || buf == (void *)0) return rc;
    if (id == target_bk4_id()) {
        volatile struct rear_lcd_60fps_state *st = R_STATE;
        st->read_hits++;
        if (st->enabled == 1u) {
            volatile uint8_t *dst = (volatile uint8_t *)buf;
            st->last_orig_val = (uint32_t)(*dst);
            *dst = EE_FPS_MODE_60FPS;
            st->override_count++;
        }
        return rc;
    }
    /* Shared RAM-only Backup_read override for Wifi5GHz.mod (zero Backup.bin writes!).
     * Only checks /tmp_bt/mods/wifi5g.on for the exact 5GHz regulatory/P2P BK4 IDs. */
    if (id == 0x00a50006u || id == 0x013e0022u || (id >= 0x013e003au && id <= 0x013e004bu)) {
        if (sc3(33 /* access */, (long)"/tmp_bt/mods/wifi5g.on", 0, 0) == 0) {
            volatile uint8_t *dst = (volatile uint8_t *)buf;
            if (id == 0x00a50006u) {
                dst[0] = 0x02u; /* bcm4339_H_02.txt: includes 5 GHz channels 36-64 / 149-165 */
            } else if (id == 0x013e0022u) {
                dst[0] = 0x02u; /* Band 2 = 5 GHz */
                if (rc >= 2 || rc == 0) dst[1] = 0x95u; /* Channel 149 (0x95) */
            } else {
                dst[0] = 0x01u; /* Enable 5 GHz channel mask 0x013E003A..0x013E004B */
            }
        }
    }
    return rc;
}

static void apply_live_if_rear_lcd(volatile struct rear_lcd_60fps_state *st) {
    uint32_t adp = rlcd_get_mount_adapter_type() & 0xffu;
    int dev = rlcd_get_panel_out_device();
    st->last_adapter = adp;
    st->last_panel_dev = (uint32_t)dev;
    if (adp == MOUNT_ADAPTER_LAEA_2_4 || adp == MOUNT_ADAPTER_LAEA_1_3) {
        return;
    }
    if (dev == PANEL_DEV_REAR_LCD) {
        rlcd_set_ee_fps_no_adapter(PANEL_DEV_REAR_LCD);
        st->live_apply_count++;
    }
}

static char *put_str(char *dst, const char *s) {
    while (*s) *dst++ = *s++;
    return dst;
}

static char *put_hex(char *dst, uint32_t v) {
    for (int i = 28; i >= 0; i -= 4) {
        uint32_t nib = (v >> i) & 0xfu;
        *dst++ = (char)(nib < 10u ? ('0' + nib) : ('a' + nib - 10u));
    }
    return dst;
}

static void write_log(int on, const volatile struct rear_lcd_60fps_state *st) {
    char buf[128];
    char *p = buf;
    p = put_str(p, "rear_lcd_60fps on=");
    *p++ = on ? '1' : '0';
    p = put_str(p, " ovr=0x"); p = put_hex(p, st->override_count);
    p = put_str(p, " hits=0x"); p = put_hex(p, st->read_hits);
    p = put_str(p, " apply=0x"); p = put_hex(p, st->live_apply_count);
    p = put_str(p, " dev=0x"); p = put_hex(p, st->last_panel_dev);
    p = put_str(p, " adp=0x"); p = put_hex(p, st->last_adapter);
    *p++ = '\n';
    long fd = sc3(5, (long)"/tmp_bt/mods/rear_lcd_60fps.log", 01 | 0100 | 02000, 0644);
    if (fd >= 0) {
        sc3(4, fd, (long)buf, (long)(p - buf));
        sc3(6, fd, 0, 0);
    }
}

__attribute__((visibility("default")))
int rlcd_on(int on_arg) {
    volatile struct rear_lcd_60fps_state *st = R_STATE;
    if (on_arg == 3) {
        /* Boot auto-on: respect saved OFF preference via "SOFF" handshake with core.bin */
        uint8_t saved = 1u;
        if (load_persist_cfg(&saved) && saved == 0u) {
            st->enabled = 0x534f4646u; /* "SOFF" */
            __sync_synchronize();
            write_log(0, st);
            return 0;
        }
    } else {
        save_persist_cfg(1u);
    }
    st->enabled = 1u;
    st->toggle_seq++;
    __sync_synchronize();
    if (on_arg != 3) {
        apply_live_if_rear_lcd(st);
    }
    write_log(1, st);
    return 0;
}

__attribute__((visibility("default")))
int rlcd_off(void) {
    volatile struct rear_lcd_60fps_state *st = R_STATE;
    st->enabled = 0u;
    st->toggle_seq++;
    __sync_synchronize();
    save_persist_cfg(0u);
    apply_live_if_rear_lcd(st);
    write_log(0, st);
    return 0;
}
