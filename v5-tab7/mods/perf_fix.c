/* perf_fix.c — Universal 2019/2021 SMOD v2 RAM-only UI 60fps Boost for Sony ILCE-6400 (FW 2.00).
 *
 * Optimizes stock UI responsiveness while preserving smooth animations (0% extra CPU):
 *   1. InputService::SetKeyRepeat (2019: +0x3d024c / 2021: +0x3d01d4):
 *      Eliminates initial key-repeat lag (repeat0 <= 60, repeat <= 25 when stop == 0).
 *   2. WidgetCmnAnimate::startAnimate / initAnimate & GEN_FlexItemMove::requestAnimation:
 *      Shortens sluggish animation frame counts (> 4) to 2..4 frames for crisp transitions.
 *   3. GEN_GridList::reqScrollTo / setScrollAreaPos:
 *      Boosts scroll fit interp rate at [self + 0x364] to 0.65f (0x3f266666).
 *   4. WidgetSystem::sys_getInstance (2019: +0x5f0da8 / 2021: +0x5f0d30):
 *      Sets [ws + 0x480] = 0 (60 fps frame step, linear interp) on ON, restores on OFF.
 * Persists user ON/OFF preference in /tmp/a6400-perf.cfg (default ON; "SOFF" handshake).
 */
#include <stdint.h>

#define PF_MAX_REPEAT0      60
#define PF_MAX_REPEAT       25
#define PF_ANIM_CNT_OFF     0x170u
#define PF_ANIM_SANITY      0x1000u
#define PF_MAX_ANIM_FRAMES  4u

#define PF_GRID_INTERP_OFF  0x364u
#define PF_FLOAT_0_50       0x3f000000u
#define PF_FLOAT_0_65       0x3f266666u

#define PF_WS_FRAMESTEP_OFF 0x480u

struct perf_fix_state {
    uint32_t enabled;
    uint32_t key_repeat_calls;
    uint32_t key_repeat_clamped;
    uint32_t anim_tuned;
    uint32_t grid_tuned;
    uint32_t ws_patched;
    uint32_t ws_orig_step;
    uint32_t reserved;
};

_Static_assert(sizeof(struct perf_fix_state) == 32u, "state size must match --bss 32");

extern uint32_t __smod_bss[] __attribute__((visibility("hidden"), aligned(4)));
#define PF_STATE ((volatile struct perf_fix_state *)(void *)__smod_bss)

extern void *pf_get_widget_system(void) __attribute__((visibility("hidden")));
extern uint32_t pf_orig_set_key_repeat(int key_code, int stop, int repeat0, int repeat)
    __attribute__((visibility("hidden")));
extern void pf_orig_start_animate(void *self, int flag)
    __attribute__((visibility("hidden")));
extern void pf_orig_init_animate(void *self, int enable, uint32_t target, uint32_t frames)
    __attribute__((visibility("hidden")));
extern void pf_orig_flex_req_anim(void *self, uint32_t pt, uint32_t a, uint32_t b,
                                  uint32_t c, uint32_t d)
    __attribute__((visibility("hidden")));
extern void pf_orig_grid_scroll_dir(void *self, uint32_t dir, uint32_t mode, uint32_t step,
                                    uint32_t anim, uint32_t fval)
    __attribute__((visibility("hidden")));
extern void pf_orig_grid_set_area_pos(void *self, int pos, uint32_t foff, uint32_t anim)
    __attribute__((visibility("hidden")));
extern void pf_orig_grid_scroll_iib(void *self, int x, int y, uint32_t anim)
    __attribute__((visibility("hidden")));

static const char PERSIST_CFG[] = "/tmp/a6400-perf.cfg";

static long sc3(long n, long a, long b, long c) {
    register long r0 __asm__("r0") = a, r1 __asm__("r1") = b, r2 __asm__("r2") = c;
    register long r7 __asm__("r7") = n;
    __asm__ volatile("svc #0" : "+r"(r0) : "r"(r1), "r"(r2), "r"(r7) : "memory");
    return r0;
}

static void save_persist_cfg(uint8_t on) {
    uint8_t b[16];
    for (int i = 0; i < 16; i++) b[i] = 0u;
    b[0] = 'P'; b[1] = 'F'; b[2] = '6'; b[3] = '0';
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
    if (r < 7 || b[0] != 'P' || b[1] != 'F' || b[2] != '6' || b[3] != '0' || b[4] != 1u) return 0;
    if (b[5] > 1u || b[6] != (uint8_t)(b[5] ^ 0x5au)) return 0;
    *out_on = b[5];
    return 1;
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

static void write_log(int on, const volatile struct perf_fix_state *st) {
    char buf[128];
    char *p = buf;
    p = put_str(p, "perf_fix on=");
    *p++ = on ? '1' : '0';
    p = put_str(p, " kr=0x"); p = put_hex(p, st->key_repeat_clamped);
    p = put_str(p, " anim=0x"); p = put_hex(p, st->anim_tuned);
    p = put_str(p, " grid=0x"); p = put_hex(p, st->grid_tuned);
    p = put_str(p, " ws=0x"); p = put_hex(p, st->ws_patched);
    *p++ = '\n';
    long fd = sc3(5, (long)"/tmp_bt/mods/perf_fix.log", 0x241, 0644);
    if (fd >= 0) {
        sc3(4, fd, (long)buf, (long)(p - buf));
        sc3(6, fd, 0, 0);
    }
}

/* Zero-division integer approx of cur/3 clamped to [2, PF_MAX_ANIM_FRAMES] */
static uint32_t shorten_frames(uint32_t cur) {
    uint32_t target = (cur * 43691u) >> 17; /* ~cur / 3 without __aeabi_uidiv */
    if (target < 2u) target = 2u;
    if (target > PF_MAX_ANIM_FRAMES) target = PF_MAX_ANIM_FRAMES;
    return target;
}

static void tune_anim_frames(void *self, volatile uint32_t *cnt) {
    if (!self) return;
    volatile uint32_t *frames = (volatile uint32_t *)((uintptr_t)self + PF_ANIM_CNT_OFF);
    uint32_t cur = *frames;
    if (cur > PF_MAX_ANIM_FRAMES && cur < PF_ANIM_SANITY) {
        *frames = shorten_frames(cur);
        (*cnt)++;
    }
}

static void boost_grid_interp(void *self, volatile uint32_t *cnt) {
    if (!self) return;
    volatile uint32_t *rate = (volatile uint32_t *)((uintptr_t)self + PF_GRID_INTERP_OFF);
    uint32_t cur = *rate;
    if (cur > 0u && cur < PF_FLOAT_0_50) {
        *rate = PF_FLOAT_0_65;
        (*cnt)++;
    }
}

__attribute__((visibility("default")))
int perf_on(int on_arg) {
    volatile struct perf_fix_state *st = PF_STATE;
    if (on_arg == 3) {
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
    void *ws = pf_get_widget_system();
    if (ws && !st->ws_patched) {
        volatile uint32_t *step = (volatile uint32_t *)((uintptr_t)ws + PF_WS_FRAMESTEP_OFF);
        st->ws_orig_step = *step;
        *step = 0u;
        st->ws_patched = 1u;
    }
    __sync_synchronize();
    write_log(1, st);
    return 0;
}

__attribute__((visibility("default")))
int perf_off(void) {
    volatile struct perf_fix_state *st = PF_STATE;
    st->enabled = 0u;
    if (st->ws_patched) {
        void *ws = pf_get_widget_system();
        if (ws) {
            volatile uint32_t *step = (volatile uint32_t *)((uintptr_t)ws + PF_WS_FRAMESTEP_OFF);
            *step = st->ws_orig_step;
        }
        st->ws_patched = 0u;
    }
    __sync_synchronize();
    save_persist_cfg(0u);
    write_log(0, st);
    return 0;
}

__attribute__((visibility("default")))
uint32_t pf_hook_set_key_repeat(int key_code, int stop, int repeat0, int repeat) {
    volatile struct perf_fix_state *st = PF_STATE;
    if (st->enabled == 1u && stop == 0) {
        st->key_repeat_calls++;
        int clamped = 0;
        if (repeat0 > PF_MAX_REPEAT0) { repeat0 = PF_MAX_REPEAT0; clamped = 1; }
        if (repeat > PF_MAX_REPEAT)   { repeat = PF_MAX_REPEAT;   clamped = 1; }
        if (clamped) st->key_repeat_clamped++;
    }
    return pf_orig_set_key_repeat(key_code, stop, repeat0, repeat);
}

__attribute__((visibility("default")))
void pf_hook_start_animate(void *self, int flag) {
    volatile struct perf_fix_state *st = PF_STATE;
    if (st->enabled == 1u) {
        tune_anim_frames(self, &st->anim_tuned);
    }
    pf_orig_start_animate(self, flag);
}

__attribute__((visibility("default")))
void pf_hook_init_animate(void *self, int enable, uint32_t target, uint32_t frames) {
    volatile struct perf_fix_state *st = PF_STATE;
    if (st->enabled == 1u && frames > PF_MAX_ANIM_FRAMES && frames < PF_ANIM_SANITY) {
        frames = shorten_frames(frames);
        st->anim_tuned++;
    }
    pf_orig_init_animate(self, enable, target, frames);
}

__attribute__((visibility("default")))
void pf_hook_flex_req_anim(void *self, uint32_t pt, uint32_t a, uint32_t b,
                           uint32_t c, uint32_t d) {
    volatile struct perf_fix_state *st = PF_STATE;
    if (st->enabled == 1u) {
        tune_anim_frames(self, &st->anim_tuned);
    }
    pf_orig_flex_req_anim(self, pt, a, b, c, d);
}

__attribute__((visibility("default")))
void pf_hook_grid_scroll_dir(void *self, uint32_t dir, uint32_t mode, uint32_t step,
                             uint32_t anim, uint32_t fval) {
    volatile struct perf_fix_state *st = PF_STATE;
    if (st->enabled == 1u) {
        boost_grid_interp(self, &st->grid_tuned);
    }
    pf_orig_grid_scroll_dir(self, dir, mode, step, anim, fval);
}

__attribute__((visibility("default")))
void pf_hook_grid_set_area_pos(void *self, int pos, uint32_t foff, uint32_t anim) {
    volatile struct perf_fix_state *st = PF_STATE;
    if (st->enabled == 1u) {
        boost_grid_interp(self, &st->grid_tuned);
    }
    pf_orig_grid_set_area_pos(self, pos, foff, anim);
}

__attribute__((visibility("default")))
void pf_hook_grid_scroll_iib(void *self, int x, int y, uint32_t anim) {
    volatile struct perf_fix_state *st = PF_STATE;
    if (st->enabled == 1u) {
        boost_grid_interp(self, &st->grid_tuned);
    }
    pf_orig_grid_scroll_iib(self, x, y, anim);
}
