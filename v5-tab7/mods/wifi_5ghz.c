/* wifi_5ghz.c — Universal 100% RAM-Only 5 GHz Wi-Fi Unlock (SMOD v2) for Sony ILCE-6400 FW 2.00.
 * Zero /usr writes, zero Backup.bin writes, zero libObj.so dependencies (2019/2021 Universal).
 *
 * 1. Scans /proc/self/maps for /usr/lib/libNetService.so (r-xp base), verifies all 6 Thumb-1
 *    movs r0/r1, #1 instructions in page +0x5f000 (strict fail-closed!), and flips them in RAM
 *    between band=1 (2.4 GHz) and band=2 (5 GHz) via mprotect + ARM cacheflush.
 * 2. Publishes /tmp_bt/mods/wifi5g.on so RearLcd60fps's Backup_read hook overrides BK4
 *    0x00A50006 -> 0x02 (5GHz NVRAM table), 0x013E0022 -> {0x02, 0x95} (5GHz Ch 149),
 *    and 0x013E003A..0x013E004B -> 0x01 in RAM only.
 * 3. Persists ON/OFF choice in /tmp/a6400-wifi5g.cfg (default ON; "SOFF" handshake with core.bin).
 */
#include <stdint.h>

struct wifi5g_state {
    uint32_t enabled;
    uint32_t net_base;
    uint32_t patched;
    uint32_t last_rc;
};

_Static_assert(sizeof(struct wifi5g_state) == 16u, "state size must match --bss 16");

extern uint32_t __smod_bss[] __attribute__((visibility("hidden"), aligned(4)));
#define W_STATE ((volatile struct wifi5g_state *)(void *)__smod_bss)

static const char PERSIST_CFG[] = "/tmp/a6400-wifi5g.cfg";
static const char RAM_FLAG[]    = "/tmp_bt/mods/wifi5g.on";
static const char LOG_PATH[]    = "/tmp_bt/mods/wifi_5ghz.log";

static long sc3(long n, long a, long b, long c) {
    register long r0 __asm__("r0") = a, r1 __asm__("r1") = b, r2 __asm__("r2") = c;
    register long r7 __asm__("r7") = n;
    __asm__ volatile("svc #0" : "+r"(r0) : "r"(r1), "r"(r2), "r"(r7) : "memory");
    return r0;
}

static void arm_cacheflush(uint32_t start, uint32_t end) {
    register uint32_t r0 __asm__("r0") = start;
    register uint32_t r1 __asm__("r1") = end;
    register uint32_t r2 __asm__("r2") = 0u;
    register uint32_t r7 __asm__("r7") = 0x0f0002u; /* __ARM_NR_cacheflush */
    __asm__ volatile("svc #0" : "+r"(r0) : "r"(r1), "r"(r2), "r"(r7) : "memory");
}

static int str_has_sub(const char *hay, const char *ndl) {
    for (uint32_t i = 0; hay[i]; i++) {
        uint32_t j = 0;
        while (ndl[j] && hay[i + j] == ndl[j]) j++;
        if (!ndl[j]) return 1;
    }
    return 0;
}

static uint32_t parse_hex(const char *s) {
    uint32_t v = 0u;
    for (int i = 0; i < 8; i++) {
        char c = s[i];
        uint32_t d;
        if (c >= '0' && c <= '9') d = (uint32_t)(c - '0');
        else if (c >= 'a' && c <= 'f') d = (uint32_t)(c - 'a' + 10);
        else if (c >= 'A' && c <= 'F') d = (uint32_t)(c - 'A' + 10);
        else break;
        v = (v << 4) | d;
    }
    return v;
}

static uint32_t find_libnetservice_base(void) {
    int fd = (int)sc3(5, (long)"/proc/self/maps", 0, 0);
    if (fd < 0) return 0u;
    char buf[512], line[220];
    uint32_t len = 0u;
    long got;
    while ((got = sc3(3, fd, (long)buf, (long)sizeof(buf))) > 0) {
        for (long k = 0; k < got; k++) {
            char ch = buf[k];
            if (ch != '\n') {
                if (len + 1u < sizeof(line)) line[len++] = ch;
                continue;
            }
            line[len] = 0;
            if (str_has_sub(line, "/libNetService.so") && str_has_sub(line, " r-xp 00000000 ")) {
                uint32_t base = parse_hex(line);
                sc3(6, fd, 0, 0);
                return base;
            }
            len = 0u;
        }
    }
    sc3(6, fd, 0, 0);
    return 0u;
}

static void save_persist_cfg(uint8_t on) {
    uint8_t b[16];
    for (int i = 0; i < 16; i++) b[i] = 0u;
    b[0] = 'W'; b[1] = 'F'; b[2] = '5'; b[3] = 'G';
    b[4] = 1u;
    b[5] = on ? 1u : 0u;
    b[6] = (uint8_t)(b[5] ^ 0x5au);
    int fd = (int)sc3(5, (long)PERSIST_CFG, 0x241, 0644);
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
    if (r < 7 || b[0] != 'W' || b[1] != 'F' || b[2] != '5' || b[3] != 'G' || b[4] != 1u) return 0;
    if (b[5] > 1u || b[6] != (uint8_t)(b[5] ^ 0x5au)) return 0;
    *out_on = b[5];
    return 1;
}

static void set_ram_flag(int on) {
    if (on) {
        int fd = (int)sc3(5, (long)RAM_FLAG, 0x241, 0644);
        if (fd >= 0) {
            char v = '1';
            sc3(4, fd, (long)&v, 1);
            sc3(6, fd, 0, 0);
        }
    } else {
        sc3(10 /* unlink */, (long)RAM_FLAG, 0, 0);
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

static void write_log(int on, uint32_t base, uint32_t rc) {
    char buf[96];
    char *p = buf;
    p = put_str(p, "wifi5g on="); *p++ = on ? '1' : '0';
    p = put_str(p, " base=0x"); p = put_hex(p, base);
    p = put_str(p, " rc=0x"); p = put_hex(p, rc);
    *p++ = '\n';
    int fd = (int)sc3(5, (long)LOG_PATH, 01 | 0100 | 02000, 0644);
    if (fd >= 0) {
        sc3(4, fd, (long)buf, (long)(p - buf));
        sc3(6, fd, 0, 0);
    }
}

/* Patch or restore all 6 Thumb-1 movs r0/r1, #1/#2 sites in libNetService.so page +0x5f000.
 * Strict fail-closed: validates exact opcode byte (0x20/0x21) and imm (0x01/0x02) at all 6 sites. */
static uint32_t patch_libnetservice(int enable_5g, uint32_t *out_base) {
    uint32_t base = find_libnetservice_base();
    *out_base = base;
    if (!base) return 1u; /* library not mapped */

    uint32_t offs[6] = { 0x5f220u, 0x5f272u, 0x5f282u, 0x5f56au, 0x5f5bcu, 0x5f5ccu };
    uint8_t  ops[6]  = { 0x20u,    0x20u,    0x21u,    0x20u,    0x20u,    0x21u    };
    uint8_t  want    = enable_5g ? 0x02u : 0x01u;

    for (int i = 0; i < 6; i++) {
        volatile uint8_t *p = (volatile uint8_t *)(uintptr_t)(base + offs[i]);
        uint8_t imm = p[0], op = p[1];
        if (op != ops[i] || (imm != 0x01u && imm != 0x02u)) {
            return 2u; /* fail-closed: unexpected bytes */
        }
    }

    uint32_t page = (base + 0x5f000u) & ~0xfffu;
    long mrc = sc3(125 /* mprotect */, (long)page, 4096, 7 /* PROT_READ|PROT_WRITE|PROT_EXEC */);
    if (mrc < 0) return 3u;

    for (int i = 0; i < 6; i++) {
        volatile uint8_t *p = (volatile uint8_t *)(uintptr_t)(base + offs[i]);
        p[0] = want;
    }
    __asm__ volatile("dsb" ::: "memory");
    arm_cacheflush(page, page + 4096u);
    sc3(125 /* mprotect */, (long)page, 4096, 5 /* PROT_READ|PROT_EXEC */);
    return 0u;
}

__attribute__((visibility("default")))
int wifi5g_on(int on_arg) {
    volatile struct wifi5g_state *st = W_STATE;
    if (on_arg == 3) {
        uint8_t saved = 1u;
        if (load_persist_cfg(&saved) && saved == 0u) {
            st->enabled = 0x534f4646u; /* "SOFF" */
            set_ram_flag(0);
            __sync_synchronize();
            write_log(0, 0u, 0u);
            return 0;
        }
    } else {
        save_persist_cfg(1u);
    }
    uint32_t base = 0u;
    uint32_t rc = patch_libnetservice(1, &base);
    st->net_base = base;
    st->last_rc = rc;
    st->patched = (rc == 0u) ? 1u : 0u;
    st->enabled = (rc == 0u) ? 1u : 0u;
    set_ram_flag(rc == 0u ? 1 : 0);
    __sync_synchronize();
    write_log(1, base, rc);
    return 0;
}

__attribute__((visibility("default")))
int wifi5g_off(void) {
    volatile struct wifi5g_state *st = W_STATE;
    uint32_t base = 0u;
    uint32_t rc = patch_libnetservice(0, &base);
    st->net_base = base;
    st->last_rc = rc;
    st->patched = 0u;
    st->enabled = 0u;
    set_ram_flag(0);
    save_persist_cfg(0u);
    __sync_synchronize();
    write_log(0, base, rc);
    return 0;
}
