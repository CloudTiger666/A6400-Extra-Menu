/* FilmSimLUT: Native Transparent Sony ViewCreativeStyle 7-Slot LUT Selector for A6400 Tab 7 (Mods).
 * Ported from dino2048/ZV-E10-Custom-LUT onto ILCE-6400 (viewUnified2.so + libObj.so):
 *
 * - Launches Sony's native transparent ViewCreativeStyle ("@V01D") directly over Live View.
 * - Unhides & lays out ALL 7 native ViewCreativeStyle adjustment widgets side-by-side at the bottom
 *   using Widget::setLocalPos / Widget::setLocalScale (restored cleanly on Exit!):
 *     1. 對比度 (Contrast    -3..+3)  [WID_BOX0 0x6C1AE279]
 *     2. 陰影暗部 (Shadows   -3..+3)  [WID_BOX3 0xA52216B1]
 *     3. 飽和度 (Saturation  -3..+3)  [WID_BOX1 0xBF331BAA]
 *     4. 高光層次 (Highlights-3..+3)  [WID_BOX4 0xCE1DDAAF]
 *     5. 色溫冷暖 (Warmth    -3..+3)  [WID_BOX2 0xC25939DA]
 *     6. 色調微調 (Tint      -3..+3)  [WID_BOX5 0x278A4743]
 *     7. 套用強度 (100/75/50/25%)     [WID_NAME_LBL2 0x01AB1A80]
 * - Every preset scroll and every parameter tweak updates real /dev/mem ISP tables
 *   (EC/FC 96-knot tone curves + A0/A1/B2 3x3 color matrices + 5x9x9 RefAdr 3D LUT) live!
 * - OK locks preset + updates Tab 7 FSL1 status badge; MENU cancels immediately & restores prior state.
 */
#include <stdint.h>
#include "film_sim_tab7_data.h"

#define LIVE_MAGIC 0x46534c31u /* "FSL1" - read by mlv2/core.c for Tab 7 right column */

#define LOG_PATH        "/tmp_bt/mods/film_sim_live.log"
#define PERSIST_LOG     "/tmp/a6400-lut-last.log"
#define PERSIST_RECIPE  "/tmp/a6400-lut.cfg"
#define ISP_CACHE_PATH  "/tmp_bt/mlv2/isp_pa.bin"
#define CFG_PATH        "/tmp_bt/mods/lut_pack.cfg"

#define MAX_CUSTOM_LUTS 18u
#define MAX_BELT_SLOTS  19u
#define FLUT_MAGIC      0x54554c46u /* "FLUT" v1 custom SD card hardware ISP LUT (1,888 bytes) */
#define FSLR_MAGIC      0x524c5346u /* "FSLR" persistent 7-slot user recipe (32 bytes) */

/* Reference layout base (relocated automatically by pack_mod_v2 --reloc-layout).
 * All external calls use viewUnified2.so PLT stubs (ARM mode, bit 0 = 0), so FilmSimLUT.mod
 * has ZERO libObj.so offset dependencies and works identically on both 2019 & 2021 FW 2.00! */
#ifdef TARGET_A6100
/* ILCE-6100 FW 1.00 viewUnified2.so (reference_layout_ilce6100.txt base 0x15116000) */
#define VU_BASE 0x15116000u

/* viewUnified2.so PLT stubs (ARM mode, bit 0 = 0!) */
#define PLT_OPEN_VIEW       (VU_BASE + 0x153b00u)
#define PLT_SET_TEXT_DIRECT (VU_BASE + 0x150034u)
#define PLT_SET_LOCAL_POS   (VU_BASE + 0x1515b8u)
#define PLT_GET_LOCAL_POS   (VU_BASE + 0x150aa0u)
#define PLT_SET_LOCAL_SCALE (VU_BASE + 0x14f63cu)
#define WIDGET_SCALE_OFF    0x54u
#define PLT_GET_WIDGET      (VU_BASE + 0x14fc88u)
#define PLT_CLOSE_VIEW      (VU_BASE + 0x150244u)
#define PLT_OP_NEW          (VU_BASE + 0x14fbb4u)
#define PLT_SET_DISP_STATE  (VU_BASE + 0x153a14u)
#define PLT_SET_GREYOUT     (VU_BASE + 0x154b8cu)
#define PLT_GET_LANG_MODE   (VU_BASE + 0x154bd8u)
#define PLT_CHECK_LABEL     (VU_BASE + 0x155dbcu)
#define PLT_CHECK_ICON      (VU_BASE + 0x14f9acu)
#define PLT_GET_MENU_ID     (VU_BASE + 0x1560e0u)
#define PLT_SET_CURSOR      (VU_BASE + 0x155478u)
#define PLT_UPDATE_BELT     (VU_BASE + 0x1560ecu)

#define LANG_ZH_TW 0
#define LANG_ZH_CN 1
#define LANG_EN    2

/* viewUnified2.so internal Thumb functions (bit 0 = 1) */
#define FN_WRAPPER_CS_CTOR  (VU_BASE + 0x2d8e3du)
#define FN_SET_ITEM_VIS     (VU_BASE + 0x5d0975u)
#define FN_UPDATE_BELT_DIM  (VU_BASE + 0x5d0ee5u)
#define FN_CAST_BTN_COMBO   (VU_BASE + 0x59b20du)
#define FN_BTN_SET_VALUE    (VU_BASE + 0x59b351u)
#define FN_BTN_SET_FOCUS    (VU_BASE + 0x59b189u)
#define FN_CAST_OPT_BOX     (VU_BASE + 0x56b6b1u)
#else
#define VU_BASE 0x155e6000u

/* viewUnified2.so PLT stubs (ARM mode, bit 0 = 0!) */
#define PLT_OPEN_VIEW       (VU_BASE + 0x1531a0u) /* viewManagerIf::openView(const char*, int) */
#define PLT_SET_TEXT_DIRECT (VU_BASE + 0x14f6d4u) /* GEN_Label::setTextDirect(void*, const char*) */
#define PLT_SET_LOCAL_POS   (VU_BASE + 0x150c58u) /* ux::wgtsys::Widget::setLocalPos(const Vector2&) */
#define PLT_GET_LOCAL_POS   (VU_BASE + 0x150140u) /* ux::wgtsys::Widget::getLocalPos() */
#define PLT_SET_LOCAL_SCALE (VU_BASE + 0x14ecdcu) /* ux::wgtsys::Widget::setLocalScale(const Vector2&) */
#define WIDGET_SCALE_OFF    0x54u                 /* Widget+0x30 (Element) + 0x24 (localScale Vec2) */
#define PLT_GET_WIDGET      (VU_BASE + 0x14f328u) /* ViewBase::getWidget(view, wid) */
#define PLT_CLOSE_VIEW      (VU_BASE + 0x14f8e4u) /* ViewBase::closeView(view, name) [ARM PLT] */
#define PLT_OP_NEW          (VU_BASE + 0x14f254u) /* operator new(size_t) [ARM PLT] */
#define PLT_SET_DISP_STATE  (VU_BASE + 0x1530b4u) /* LayoutableWidgetBase::setDispState(w, vis) */
#define PLT_SET_GREYOUT     (VU_BASE + 0x15422cu) /* CmnMenuTableUtil::setGreyout(util, idx, grey) */
#define PLT_GET_LANG_MODE   (VU_BASE + 0x154278u) /* LkmLanguageIF::GetMode() [ARM PLT] */
#define PLT_CHECK_LABEL     (VU_BASE + 0x15545cu) /* Check_PAS_LabelCustom(w) */
#define PLT_CHECK_ICON      (VU_BASE + 0x14f04cu) /* Check_PAS_Icon(w) */
#define PLT_GET_MENU_ID     (VU_BASE + 0x155780u) /* CmnMenuTableUtil::getMenuId(util) */
#define PLT_SET_CURSOR      (VU_BASE + 0x154b18u) /* CmnMenuTableUtil::setCursor(util, idx) [ARM PLT] */
#define PLT_UPDATE_BELT     (VU_BASE + 0x15578cu) /* CmnMenuTableUtil::_updateCursorForBeltWidget */

#define LANG_ZH_TW 0
#define LANG_ZH_CN 1
#define LANG_EN    2

/* viewUnified2.so internal Thumb functions (bit 0 = 1) */
#define FN_WRAPPER_CS_CTOR  (VU_BASE + 0x2d79adu) /* WrapperCreativeStyle::ctor(void*) */
#define FN_SET_ITEM_VIS     (VU_BASE + 0x5cf361u) /* ViewCreativeStyle::set_item_vis(view, idx, vis) */
#define FN_UPDATE_BELT_DIM  (VU_BASE + 0x5cf8cdu) /* ViewCreativeStyle::update_belt_dim(view) */
#define FN_CAST_BTN_COMBO   (VU_BASE + 0x599c55u) /* PAS_BtnCombo cast helper */
#define FN_BTN_SET_VALUE    (VU_BASE + 0x599d99u) /* PAS_BtnCombo::setValue(box, -3..+3) */
#define FN_BTN_SET_FOCUS    (VU_BASE + 0x599bd1u) /* PAS_BtnCombo::setFocus(box, 0/1) */
#define FN_CAST_OPT_BOX     (VU_BASE + 0x56a0f9u) /* Box-style label widget cast (0x33540d88) */
#endif

/* ViewCreativeStyle widget IDs (verified in A6400 viewUnified2.so & viewCreativeStyle.uxc) */
#define WID_TITLE_LBL  0x43384bb3u /* Top white screen header ("風格設定" -> "自定義 LUT") */
#define WID_NAME_LBL   0xb93b403bu /* Orange LUT preset name label */
#define WID_NAME_LBL2  0x01ab1a80u /* Unused secondary label -> repurposed for Slot 7 ("100%") */
#define WID_PARAM_LBL  0xf317dd02u /* Orange parameter name above adjustment bar */
#define WID_BOX0       0x6c1ae279u /* Slot 1: Contrast */
#define WID_BOX3       0xa52216b1u /* Slot 2: Shadows */
#define WID_BOX1       0xbf331baau /* Slot 3: Saturation */
#define WID_BOX4       0xce1ddaafu /* Slot 4: Highlights */
#define WID_BOX2       0xc25939dau /* Slot 5: Warmth */
#define WID_BOX5       0x278a4743u /* Slot 6: Tint */
#define WID_OPT_BOX    0x33540d88u /* Stock Box1..6 "Std." widget (hidden) */
#define WID_FRAME_A    0x654cb9e6u /* Stock 3-box border frame (hidden in 7-slot mode) */
#define WID_FRAME_B    0x3e08b7c1u /* Stock 4-box border frame (hidden in 7-slot mode) */

#define PAS_LABEL_GEN_OFF 0x1d8u

struct vec2_bits {
    uint32_t x;
    uint32_t y;
};

struct saved_geom {
    struct vec2_bits pos;
    struct vec2_bits scale;
};

struct isp_pa_set {
    uint32_t ec_gamma_pa;
    uint32_t fc_gamma_pa;
    uint32_t color_a0_pa;
    uint32_t color_a1_pa;
    uint32_t color_b2_pa;
    uint32_t cc_tuning_pa;
    uint32_t refadr0_pa;
    uint32_t rev_tag;
};

/* Standard 1,888-byte external SD card hardware ISP LUT file ("FLUT" v1). */
struct custom_lut_file {
    uint32_t magic;        /* FLUT_MAGIC "FLUT" */
    uint16_t version;      /* 1 */
    uint16_t flags;        /* bit 0: has_refadr */
    char     name[16];     /* NUL-terminated display name */
    uint32_t fnv1a_32;     /* FNV-1a checksum of payload bytes [32..1887] */
    uint32_t reserved;
    uint32_t ec[96];       /* 384 B */
    uint16_t fc[96];       /* 192 B */
    int16_t  a0[9];        /*  18 B */
    int16_t  a1[9];        /*  18 B */
    int16_t  b2[9];        /*  18 B */
    uint8_t  refadr[1215]; /* 1215 B (5x9x9 signed int8 deltas) */
    uint8_t  pad[11];      /* total = 1,888 B */
};
_Static_assert(sizeof(struct custom_lut_file) == 1888u, "custom_lut_file size");

struct live_state {
    uint32_t magic;
    char     status[16];      /* offset 4: read by mlv2/core.c for Tab 7 right column */
    uint32_t active;          /* 1 while ViewCreativeStyle is showing our LUT picker */
    uint32_t cursor;          /* index within pack_slots (0..pack_len-1) */
    uint32_t orig_cursor;     /* saved on open for MENU cancel restore */
    int8_t   contrast;        /* -3 .. +3 */
    int8_t   shadows;         /* -3 .. +3 */
    int8_t   sat;             /* -3 .. +3 */
    int8_t   highlights;      /* -3 .. +3 */
    int8_t   warmth;          /* -3 .. +3 */
    int8_t   tint;            /* -3 .. +3 */
    uint8_t  strength;        /* 0=100%, 1=75%, 2=50%, 3=25% */
    uint8_t  isp_ok;
    int8_t   orig_contrast;
    int8_t   orig_shadows;
    int8_t   orig_sat;
    int8_t   orig_highlights;
    int8_t   orig_warmth;
    int8_t   orig_tint;
    uint8_t  orig_strength;
    uint8_t  confirmed;
    uint8_t  cancelled;       /* 1 only on explicit MENU cancel; shutter half-press confirms! */
    uint8_t  adj_slot;        /* 0=belt, 1..7=bottom 7 slots */
    uint8_t  geom_saved;
    uint8_t  isp_profile;     /* 0=unverified, 1=2021, 2=2019, 3=dyn_scan, 0xff=nomatch */
    uint8_t  custom_cnt;      /* 0..MAX_CUSTOM_LUTS loaded from SD card */
    uint8_t  ui_lang;         /* 0=zh_TW, 1=zh_CN, 2=en (from /proc/self/maps) */
    uint8_t  stock_mat_ok;    /* 1 once this camera's real factory A0/A1/B2 are snapshotted */
    uint32_t pack_len;
    uint8_t  pack_slots[20];  /* 0..10 built-in, 11..18 custom SD LUTs (<=19 Sony belt cap) */
    char     pack_name[16];
    struct saved_geom orig_g[7]; /* saved pos & scale of BOX0,BOX3,BOX1,BOX4,BOX2,BOX5,LBL2 */
    uint32_t last_cfg_sig;    /* tracks SD_LUT_Pack cfg changes so manual 7-slot tweaks persist */
    uint32_t last_fc_pa;      /* diagnostic: exact FC_GAMMA PA last written */
    uint32_t last_fc32_exp;   /* diagnostic: expected fc[32] written */
    uint32_t last_fc32_got;   /* diagnostic: actual fc[32] read back from /dev/mem */
    int16_t  stock_a0[9];     /* per-unit factory-calibrated A0 snapshot (e.g. 1267 vs 1241) */
    int16_t  stock_a1[9];     /* per-unit factory-calibrated A1 snapshot */
    int16_t  stock_b2[9];     /* per-unit factory-calibrated B2 snapshot */
    uint16_t pad_mat;
    struct isp_pa_set dyn_pa; /* dynamically discovered PA set for unknown FW 2.00 sub-revisions */
    volatile uint32_t pending_seq;    /* bumped on belt/tweak UI change for async worker apply */
    volatile uint32_t applied_seq;
    volatile uint32_t worker_started;
    volatile uint32_t isp_lock;       /* spinlock guarding apply_preset & keep_ec/keep_fc */
    volatile uint32_t poweroff_latched; /* 1 once KEY_POWER_OFF restore fires -> block stale worker writes (Issue #34) */
    volatile uint32_t keep_active;    /* 1 when non-stock preset active -> guard FULL ISP vs RTOS overwrite */
    volatile uint32_t keep_ec_pa;
    volatile uint32_t keep_fc_pa;
    volatile uint32_t keep_a0_pa;
    volatile uint32_t keep_a1_pa;
    volatile uint32_t keep_b2_pa;
    volatile uint32_t keep_cc_pa;
    volatile uint32_t keep_ref_pa;
    volatile uint32_t keep_ref_on;
    volatile uint32_t keep_rearm_cnt;
    uint32_t libobj_base;
    uint32_t keep_ec[96];
    uint16_t keep_fc[96];
    int16_t  keep_a0[9];
    int16_t  keep_a1[9];
    int16_t  keep_b2[9];
    uint16_t keep_ref_chk_idx;
    uint8_t  keep_ref_chk_val;
    uint8_t  keep_pad;
    uint8_t  keep_refadr[1215];
    uint8_t  keep_pad2;
    struct custom_lut_file custom[MAX_CUSTOM_LUTS]; /* ~34.0 KB in RAM BSS (0 bytes on Flash!) */
    uint8_t  sd_io_buf[4096]; /* Scratch page for zero-stack read-only raw exFAT/FAT32 SD reader */
};
_Static_assert(sizeof(struct live_state) <= 45056u, "live_state exceeds --bss 45056");

extern uint8_t __smod_bss[] __attribute__((visibility("hidden")));
#define LS ((volatile struct live_state *)__smod_bss)

extern void live_orig_cs_action(void *view, int action_id) __attribute__((visibility("hidden")));
extern void live_orig_cs_open(void *view, int arg) __attribute__((visibility("hidden")));
extern void live_orig_cs_exit(void *view) __attribute__((visibility("hidden")));
extern int  live_orig_style_to_menu_id(void *view, int style, int box) __attribute__((visibility("hidden")));
extern int  live_orig_cs_boot_enable(void *view) __attribute__((visibility("hidden")));

typedef void *(*op_new_fn)(uint32_t);
typedef void  (*ctor_fn)(void *);
typedef void  (*open_view_fn)(const char *, int);
typedef void  (*set_text_direct_fn)(void *, const char *);
typedef void  (*set_vec2_fn)(void *, const struct vec2_bits *);
typedef const struct vec2_bits *(*get_vec2_fn)(const void *);
typedef void *(*get_widget_fn)(void *, uint32_t);
typedef void  (*close_view_fn)(void *, const char *);
typedef void  (*set_disp_fn)(void *, int);
typedef void  (*set_grey_fn)(void *, int, int);
typedef void *(*cast_fn)(void *);
typedef int   (*get_menu_id_fn)(void *);
typedef void  (*update_belt_fn)(void *, void *, int, int);
typedef void  (*set_item_vis_fn)(void *, int, int);
typedef void  (*update_dim_fn)(void *);
typedef void  (*btn_set_val_fn)(void *, int);
typedef void  (*btn_set_focus_fn)(void *, int);
typedef int   (*get_lang_fn)(void);

static long sc3(long n, long a, long b, long c);

static int str_has_sub(const char *hay, const char *ndl) {
    for (uint32_t i = 0; hay[i]; i++) {
        uint32_t j = 0;
        while (ndl[j] && hay[i + j] == ndl[j]) j++;
        if (!ndl[j]) return 1;
    }
    return 0;
}

static uint8_t detect_ui_lang_maps(void) {
    int fd = (int)sc3(5, (long)"/proc/self/maps", 0, 0);
    if (fd < 0) return LANG_ZH_TW;
    char buf[512], line[200];
    uint32_t len = 0;
    uint8_t res = LANG_EN;
    long got;
    while ((got = sc3(3, fd, (long)buf, (long)sizeof(buf))) > 0) {
        for (long k = 0; k < got; k++) {
            char ch = buf[k];
            if (ch != '\n') { if (len + 1u < sizeof(line)) line[len++] = ch; continue; }
            line[len] = 0;
            if (str_has_sub(line, "string_traditionalchinese.uxc")) { res = LANG_ZH_TW; sc3(6, fd, 0, 0); return res; }
            if (str_has_sub(line, "string_simplifiedchinese.uxc"))  { res = LANG_ZH_CN; sc3(6, fd, 0, 0); return res; }
            len = 0;
        }
    }
    sc3(6, fd, 0, 0);
    return res;
}

static int get_ui_lang(volatile struct live_state *s) {
    return s ? (int)s->ui_lang : LANG_ZH_TW;
}

static uint32_t fnv1a_32(const uint8_t *p, uint32_t n) {
    uint32_t h = 2166136261u;
    for (uint32_t i = 0; i < n; i++) {
        h ^= p[i];
        h *= 16777619u;
    }
    return h;
}

static long sc3(long n, long a, long b, long c) {
    register long r0 __asm__("r0") = a, r1 __asm__("r1") = b, r2 __asm__("r2") = c;
    register long r7 __asm__("r7") = n;
    __asm__ volatile("svc #0" : "+r"(r0) : "r"(r1), "r"(r2), "r"(r7) : "memory");
    return r0;
}

static long sc6(long n, long a, long b, long c, long d, long e, long f) {
    register long r0 __asm__("r0") = a, r1 __asm__("r1") = b, r2 __asm__("r2") = c,
                  r3 __asm__("r3") = d, r4 __asm__("r4") = e, r5 __asm__("r5") = f;
    register long r7 __asm__("r7") = n;
    __asm__ volatile("svc #0" : "+r"(r0) : "r"(r1), "r"(r2), "r"(r3), "r"(r4), "r"(r5), "r"(r7) : "memory");
    return r0;
}

static void persist_trace(const char *tag, uint32_t v, int reset) {
    char buf[48];
    int n = 0;
    while (tag[n] && n < 24) { buf[n] = tag[n]; n++; }
    buf[n++] = ' ';
    for (int s = 28; s >= 0; s -= 4) {
        unsigned d = (v >> s) & 0xfu;
        buf[n++] = (char)(d < 10u ? '0' + d : 'a' + d - 10u);
    }
    buf[n++] = '\n';
    int flags = reset ? 0x241 /* O_WRONLY|O_CREAT|O_TRUNC */ : 0x441 /* O_APPEND */;
    int fd = (int)sc3(5, (long)PERSIST_LOG, flags, 0644);
    if (fd >= 0) {
        sc3(4, fd, (long)buf, n);
        sc3(6, fd, 0, 0);
    }
}

static void log_line(const char *tag, uint32_t v) {
    char buf[48];
    int n = 0;
    while (tag[n] && n < 24) { buf[n] = tag[n]; n++; }
    buf[n++] = ' ';
    for (int s = 28; s >= 0; s -= 4) {
        unsigned d = (v >> s) & 0xfu;
        buf[n++] = (char)(d < 10u ? '0' + d : 'a' + d - 10u);
    }
    buf[n++] = '\n';
    /* Keep log bounded (<8 KB) so long shooting sessions never fill /tmp_bt tmpfs. */
    int fd = (int)sc3(5, (long)LOG_PATH, 0x441, 0644);
    if (fd >= 0) {
        long sz = sc3(19 /* lseek */, fd, 0, 2 /* SEEK_END */);
        if (sz > 8192) {
            sc3(6, fd, 0, 0);
            fd = (int)sc3(5, (long)LOG_PATH, 0x241 /* O_WRONLY|O_CREAT|O_TRUNC */, 0644);
        }
        if (fd >= 0) {
            sc3(4, fd, (long)buf, n);
            sc3(6, fd, 0, 0);
        }
    }
}

/* ---------------- Persistent 7-Slot Recipe & External SD Custom LUT Scanner ---------------- */
struct lut_dirent64 { uint64_t ino; int64_t off; uint16_t reclen; uint8_t type; char name[1]; };

static int ends_with_bin(const char *s) {
    int n = 0;
    while (s[n]) n++;
    if (n <= 4) return 0;
    char c1 = s[n - 3] | 0x20, c2 = s[n - 2] | 0x20, c3 = s[n - 1] | 0x20;
    return s[n - 4] == '.' && c1 == 'b' && c2 == 'i' && c3 == 'n';
}

static void save_persist_recipe(volatile struct live_state *s) {
    uint8_t b[32];
    for (int i = 0; i < 32; i++) b[i] = 0u;
    b[0] = 'F'; b[1] = 'S'; b[2] = 'L'; b[3] = 'R';
    b[4] = 1u; /* version */
    b[5] = (uint8_t)(s->cursor & 0xffu);
    b[6] = (uint8_t)s->contrast;
    b[7] = (uint8_t)s->shadows;
    b[8] = (uint8_t)s->sat;
    b[9] = (uint8_t)s->highlights;
    b[10] = (uint8_t)s->warmth;
    b[11] = (uint8_t)s->tint;
    b[12] = s->strength;
    uint32_t h = fnv1a_32(b, 28u);
    b[28] = (uint8_t)(h & 0xffu);
    b[29] = (uint8_t)((h >> 8) & 0xffu);
    b[30] = (uint8_t)((h >> 16) & 0xffu);
    b[31] = (uint8_t)((h >> 24) & 0xffu);
    int fd = (int)sc3(5, (long)PERSIST_RECIPE, 0x241 /* O_WRONLY|O_CREAT|O_TRUNC */, 0644);
    if (fd >= 0) {
        sc3(4, fd, (long)b, 32);
        sc3(6, fd, 0, 0);
    }
}

static int load_persist_recipe(volatile struct live_state *s) {
    int fd = (int)sc3(5, (long)PERSIST_RECIPE, 0, 0);
    if (fd < 0) return 0;
    uint8_t b[32];
    long r = sc3(3, fd, (long)b, 32);
    sc3(6, fd, 0, 0);
    if (r < 32 || b[0] != 'F' || b[1] != 'S' || b[2] != 'L' || b[3] != 'R' || b[4] != 1u) return 0;
    uint32_t want = (uint32_t)b[28] | ((uint32_t)b[29] << 8) |
                    ((uint32_t)b[30] << 16) | ((uint32_t)b[31] << 24);
    if (fnv1a_32(b, 28u) != want) return 0;
    int8_t c = (int8_t)b[6], sh = (int8_t)b[7], sa = (int8_t)b[8];
    int8_t hi = (int8_t)b[9], wa = (int8_t)b[10], ti = (int8_t)b[11];
    if (c < -3 || c > 3 || sh < -3 || sh > 3 || sa < -3 || sa > 3 ||
        hi < -3 || hi > 3 || wa < -3 || wa > 3 || ti < -3 || ti > 3 || b[12] > 3u) return 0;
    s->cursor     = b[5];
    s->contrast   = c;
    s->shadows    = sh;
    s->sat        = sa;
    s->highlights = hi;
    s->warmth     = wa;
    s->tint       = ti;
    s->strength   = b[12];
    return 1;
}

static int try_commit_custom_lut(volatile struct live_state *s) {
    if (s->custom_cnt >= MAX_CUSTOM_LUTS) return 0;
    volatile struct custom_lut_file *dst = &s->custom[s->custom_cnt];
    uint8_t *raw = (uint8_t *)(uintptr_t)dst;
    if (dst->magic != FLUT_MAGIC || dst->version != 1u) return 0;
    uint32_t sum = fnv1a_32(raw + 32u, sizeof(struct custom_lut_file) - 32u);
    if (sum != dst->fnv1a_32) return 0;
    /* Deduplicate by payload FNV-1a so VFS + raw block scan never double-load the same LUT */
    for (uint32_t i = 0; i < s->custom_cnt; i++) {
        if (s->custom[i].fnv1a_32 == sum) return 0;
    }
    dst->name[15] = '\0';
    if (!dst->name[0]) {
        dst->name[0] = 'S'; dst->name[1] = 'D'; dst->name[2] = ' ';
        dst->name[3] = 'L'; dst->name[4] = 'U'; dst->name[5] = 'T';
        uint32_t n1 = (uint32_t)s->custom_cnt + 1u;
        if (n1 < 10u) {
            dst->name[6] = (char)('0' + n1); dst->name[7] = '\0';
        } else {
            dst->name[6] = '1'; dst->name[7] = (char)('0' + (n1 - 10u)); dst->name[8] = '\0';
        }
    }
    s->custom_cnt++;
    return 1;
}

static void try_load_custom_lut(volatile struct live_state *s, const char *path) {
    if (s->custom_cnt >= MAX_CUSTOM_LUTS) return;
    int fd = (int)sc3(5, (long)path, 0, 0);
    if (fd < 0) return;
    uint8_t *raw = (uint8_t *)(uintptr_t)&s->custom[s->custom_cnt];
    uint32_t got = 0u;
    while (got < sizeof(struct custom_lut_file)) {
        long r = sc3(3, fd, (long)(raw + got), (long)(sizeof(struct custom_lut_file) - got));
        if (r <= 0) break;
        got += (uint32_t)r;
    }
    sc3(6, fd, 0, 0);
    if (got == sizeof(struct custom_lut_file)) try_commit_custom_lut(s);
}

static void scan_custom_dir(volatile struct live_state *s, const char *dir) {
    if (s->custom_cnt >= MAX_CUSTOM_LUTS) return;
    int dfd = (int)sc3(5, (long)dir, 040000 /* ARM Linux O_RDONLY | O_DIRECTORY (0x4000) */, 0);
    if (dfd < 0) return;
    uint8_t dbuf[512];
    for (;;) {
        long n = sc3(217 /* __NR_getdents64 */, dfd, (long)dbuf, (long)sizeof(dbuf));
        if (n <= 0 || s->custom_cnt >= MAX_CUSTOM_LUTS) break;
        long pos = 0;
        while (pos < n && s->custom_cnt < MAX_CUSTOM_LUTS) {
            const struct lut_dirent64 *d = (const struct lut_dirent64 *)(dbuf + pos);
            pos += d->reclen;
            if (d->name[0] == '.' || !ends_with_bin(d->name)) continue;
            char full[96];
            int k = 0;
            for (int i = 0; dir[i] && k < 93; i++) full[k++] = dir[i];
            full[k++] = '/';
            for (int i = 0; d->name[i] && k < 95; i++) full[k++] = d->name[i];
            full[k] = '\0';
            try_load_custom_lut(s, full);
        }
    }
    sc3(6, dfd, 0, 0);
}

#include "sd_raw_reader.h"

/* ---------------- SD LUT pack config reader ---------------- */
static void load_default_pack(volatile struct live_state *s) {
    const char *nm = "ALL-10 FILM";
    int i = 0;
    while (nm[i] && i < 15) { s->pack_name[i] = nm[i]; i++; }
    s->pack_name[i] = '\0';
    s->pack_len = LIVE_N_PRESETS;
    for (uint32_t k = 0; k < LIVE_N_PRESETS; k++) s->pack_slots[k] = (uint8_t)k;
}

static void load_sd_pack_cfg(volatile struct live_state *s) {
    load_default_pack(s);
    int fd = (int)sc3(5, (long)CFG_PATH, 0, 0);
    if (fd < 0) { s->last_cfg_sig = 0u; return; }
    uint8_t cfg[80];
    int r = (int)sc3(3, fd, (long)cfg, (long)sizeof(cfg));
    sc3(6, fd, 0, 0);
    if (r < 24 || cfg[0] != 'F' || cfg[1] != 'L' || cfg[2] != 'C' || cfg[3] != 'F') return;
    if (!cfg[4]) { s->last_cfg_sig = 0u; return; } /* SD_LUT_Pack disabled */

    /* Only apply SD_LUT_Pack default contrast/sat/strength when its settings actually changed,
     * preserving the user's manual 7-slot adjustments across re-opens. */
    uint32_t sig = 0x80000000u | ((uint32_t)cfg[5] << 24) | ((uint32_t)cfg[6] << 16) |
                   ((uint32_t)cfg[7] << 8) | (uint32_t)cfg[8];
    if (sig != s->last_cfg_sig) {
        static const int8_t con_map[4] = {0, 1, 2, -1};
        static const int8_t sat_map[4] = {0, 1, -1, 0};
        s->contrast = con_map[cfg[6] & 3u];
        s->sat      = sat_map[cfg[7] & 3u];
        s->strength = (cfg[8] <= 3u) ? cfg[8] : 0u;
        s->last_cfg_sig = sig;
    }

    if (cfg[5] == 4u) {
        /* Mode 4 ("純 SD 卡 18 格"): keep only Stock OFF at slot 0 so all 18 slots are SD .cube LUTs! */
        s->pack_len = 1u;
        s->pack_slots[0] = 0u;
        s->pack_name[0] = 'S'; s->pack_name[1] = 'D'; s->pack_name[2] = '1'; s->pack_name[3] = '8'; s->pack_name[4] = '\0';
        return;
    }

    const char *p = (const char *)(cfg + 16);
    if (!p[0]) return;
    int pfd = (int)sc3(5, (long)p, 0, 0);
    if (pfd < 0) return;
    uint8_t pk[40];
    int pr = (int)sc3(3, pfd, (long)pk, (long)sizeof(pk));
    sc3(6, pfd, 0, 0);
    if (pr < 40 || pk[0] != 'F' || pk[1] != 'S' || pk[2] != 'L' || pk[3] != 'P') return;
    uint32_t n = pk[4] | ((uint32_t)pk[5] << 8);
    if (n < 2u || n > LIVE_N_PRESETS) return;
    s->pack_len = n;
    for (int i = 0; i < 15; i++) s->pack_name[i] = (char)pk[8 + i];
    s->pack_name[15] = '\0';
    for (uint32_t k = 0; k < n; k++) {
        uint8_t slot = pk[24 + k];
        s->pack_slots[k] = (slot < LIVE_N_PRESETS) ? slot : 0u;
    }
    /* NOTE: Do NOT clamp s->cursor here! scan_sd_custom_luts() runs next and appends
     * SD card custom LUTs (slots n..18); live_life() clamps s->cursor after scanning. */
}

/* ---------------- Fixed-point 7-Param ISP Engine & /dev/mem swap ---------------- */
static int32_t clamp_i(int32_t v, int32_t lo, int32_t hi) {
    return v < lo ? lo : (v > hi ? hi : v);
}

/* Strength: 0=100%, 1=75%, 2=50%, 3=25% */
static int32_t blend_val(int32_t stock_v, int32_t sim_v, uint8_t strength) {
    int32_t d = sim_v - stock_v;
    if (strength == 0u) return sim_v;
    if (strength == 1u) return stock_v + ((d * 3) >> 2);
    if (strength == 2u) return stock_v + (d >> 1);
    return stock_v + (d >> 2);
}

/* Apply Contrast (-3..+3), Shadows (-3..+3), and Highlights (-3..+3) to a 10-bit curve sample */
static uint16_t adjust_tone_10(uint16_t v10, int8_t contrast, int8_t shadows, int8_t highlights) {
    int32_t x = (int32_t)v10;
    if (contrast != 0) {
        int32_t d = x - 512;
        int32_t absd = d < 0 ? -d : d;
        int32_t bend = (d * (512 - absd)) >> 11;
        x += (bend * (int32_t)contrast) >> 1;
    }
    if (shadows != 0 && x < 512) {
        /* Bell curve peaking in deep/mid shadows (x ~ 200..300), zero at 0 and 512 */
        int32_t w = (x * (512 - x)) >> 11; /* peaks at 32 */
        x += (w * (int32_t)shadows) >> 1;
    }
    if (highlights != 0 && x > 512) {
        /* Bell curve peaking in highlights (x ~ 768), zero at 512 and 1024 */
        int32_t u = x - 512;
        int32_t w = (u * (512 - u)) >> 11; /* peaks at 32 */
        x += (w * (int32_t)highlights) >> 1;
    }
    return (uint16_t)clamp_i(x, 0, 1023);
}

/* Apply Strength, Saturation (-3..+3), Warmth (-3..+3), and Tint (-3..+3) to a 3x3 Q10 matrix */
static void tune_matrix9(const int16_t *stock9, const int16_t *sim9,
                         uint8_t strength, int8_t sat, int8_t warmth, int8_t tint,
                         int16_t *out9) {
    int32_t m[3][3];
    for (int r = 0; r < 3; r++) {
        m[r][0] = blend_val(stock9[r*3+0], sim9[r*3+0], strength);
        m[r][1] = blend_val(stock9[r*3+1], sim9[r*3+1], strength);
        m[r][2] = blend_val(stock9[r*3+2], sim9[r*3+2], strength);
    }

    if (sat != 0) {
        /* True Rec.709 colorimetric saturation M_out = S(k) * M, where S(k) = (1-k)*L + k*I.
         * k = (32 + sat * 5) / 32: -3..+3 -> 0.53x .. 1.47x chroma.
         * Always monotonic (+3 boosts chroma, -3 desaturates) even on muted film LUTs
         * (Classic Chrome / Polaroid / custom SD LUTs) and keeps B&W presets pure B&W! */
        int32_t k_q5 = 32 + (int32_t)sat * 5;
        for (int c = 0; c < 3; c++) {
            int32_t luma = (218 * m[0][c] + 732 * m[1][c] + 74 * m[2][c]) >> 10;
            for (int r = 0; r < 3; r++) {
                m[r][c] = luma + (((m[r][c] - luma) * k_q5) >> 5);
            }
        }
    }

    /* Per-channel WB gain multiplier in Q10 (1024 = 1.0x) */
    int32_t ch_gain[3];
    ch_gain[0] = 1024 + (int32_t)warmth * 30 + (int32_t)tint * 14; /* R */
    ch_gain[1] = 1024 - (int32_t)tint * 26;                        /* G */
    ch_gain[2] = 1024 - (int32_t)warmth * 30 + (int32_t)tint * 14; /* B */

    for (int r = 0; r < 3; r++) {
        int32_t m0 = m[r][0], m1 = m[r][1], m2 = m[r][2];
        if (warmth != 0 || tint != 0) {
            int32_t g = ch_gain[r];
            m0 = (m0 * g) >> 10;
            m1 = (m1 * g) >> 10;
            m2 = (m2 * g) >> 10;
        }
        out9[r*3+0] = (int16_t)clamp_i(m0, -2048, 3072);
        out9[r*3+1] = (int16_t)clamp_i(m1, -2048, 3072);
        out9[r*3+2] = (int16_t)clamp_i(m2, -2048, 3072);
    }
}

/* Verified ILCE-6400 FW 2.00 av-cam LIRO RAM physical addresses:
 *   Index 0 (profile=1): 2021 factory revision (libObj 20,862,756 B, EventManager::push 0x0655a528)
 *   Index 1 (profile=2): 2019 factory revision (libObj 20,860,436 B, EventManager::push 0x0655a598, QEMU)
 */
#ifdef TARGET_A6100
static const struct isp_pa_set ISP_PROFILES[2] = {
    /* Index 0 (profile=1): ILCE-6100 FW 1.00 2021-08-10 batch (libObj 20,864,228 B, verified) */
    { 0x03e553b0u, 0x03e8f1d4u, 0x0444a254u, 0x0444a266u, 0x0444b178u, 0x0444a1aeu, 0x044acd37u, 0x6121u },
    /* Index 1 (profile=2): ILCE-6100 FW 1.00 2019 batch (libObj 20,864,260 B, verified) */
    { 0x03e3e8ccu, 0x03e786f0u, 0x0442d97cu, 0x0442d98eu, 0x0442e8a0u, 0x0442d8d6u, 0x04490039u, 0x6119u },
};
#else
static const struct isp_pa_set ISP_PROFILES[2] = {
    { 0x03e55330u, 0x03e8f154u, 0x0444a244u, 0x0444a256u, 0x0444b168u, 0x0444a19eu, 0x044acd27u, 0x2021u },
    { 0x03e3e6ccu, 0x03e784f0u, 0x0442d968u, 0x0442d97au, 0x0442e88cu, 0x0442d8c2u, 0x04490025u, 0x2019u },
};
#endif

static int read_table_u16(int fd, uint32_t pa, int n, uint16_t *dst) {
    uint32_t base = pa & ~0xfffu, off = pa & 0xfffu;
    if (off + (uint32_t)(n * 2) > 4096u) return 0;
    long m = sc6(192, 0, 4096, 1 /* PROT_READ */, 1 /* MAP_SHARED */, fd, (long)(base >> 12));
    if ((uint32_t)m >= 0xfffff000u || m == 0) return 0;
    const volatile uint16_t *src = (const volatile uint16_t *)(m + off);
    for (int i = 0; i < n; i++) dst[i] = src[i];
    sc3(91, m, 4096, 0);
    return 1;
}

static int read_table_u32(int fd, uint32_t pa, int n, uint32_t *dst) {
    uint32_t base = pa & ~0xfffu, off = pa & 0xfffu;
    if (off + (uint32_t)(n * 4) > 4096u) return 0;
    long m = sc6(192, 0, 4096, 1 /* PROT_READ */, 1 /* MAP_SHARED */, fd, (long)(base >> 12));
    if ((uint32_t)m >= 0xfffff000u || m == 0) return 0;
    const volatile uint32_t *src = (const volatile uint32_t *)(m + off);
    for (int i = 0; i < n; i++) dst[i] = src[i];
    sc3(91, m, 4096, 0);
    return 1;
}

/* Structural validation for a live Sony BIONZ X Q10 3x3 color matrix (.bss, populated at runtime
 * from per-unit factory sensor calibration EEPROM, e.g. a0[0]=1267 [0x04f3] or 1241 [0x04d9]). */
static int is_valid_q10_matrix(const int16_t m[9]) {
    int any_nz = 0;
    for (int r = 0; r < 3; r++) {
        int32_t sum = 0;
        for (int c = 0; c < 3; c++) {
            int32_t v = (int32_t)m[r * 3 + c];
            if (v < -3000 || v > 3000) return 0;
            if (v != 0) any_nz = 1;
            sum += v;
        }
        if (sum < 512 || sum > 1536) return 0; /* Q10 unity ~1024 +/- 50% (rejects 0 / junk) */
    }
    return any_nz;
}

static const char PERSIST_STOCK_MAT[] = "/tmp/a6400-stock-mat.bin";

/* Factory stock A0 on Sony ILCE-6400 (per-unit calibration ~1241..1267 on R/B, ~1116 on G)
 * ALWAYS has cc_tuning == 0xffff (3D LUT OFF) and tight diagonal bounds that reject ALL 10
 * built-in film LUTs and custom LUTs if Sony's CamShadow persisted a LUT across power-off! */
static int is_clean_factory_a0(const int16_t a0[9], uint16_t cc_val) {
    if (cc_val != 0xffffu) return 0;
    if (!is_valid_q10_matrix(a0)) return 0;
    if (a0[0] < 1150 || a0[0] > 1330) return 0;
    if (a0[4] < 1030 || a0[4] > 1210) return 0;
    if (a0[8] < 1150 || a0[8] > 1330) return 0;
    return 1;
}

static int load_persist_stock_mat(volatile struct live_state *s) {
    int fd = (int)sc3(5, (long)PERSIST_STOCK_MAT, 0, 0);
    if (fd < 0) return 0;
    uint8_t b[64];
    long r = sc3(3, fd, (long)b, 64);
    sc3(6, fd, 0, 0);
    if (r < 64 || b[0] != 'S' || b[1] != 'M' || b[2] != 'A' || b[3] != 'T') return 0;
    uint32_t want = (uint32_t)b[60] | ((uint32_t)b[61] << 8) |
                    ((uint32_t)b[62] << 16) | ((uint32_t)b[63] << 24);
    if (fnv1a_32(b, 60u) != want) return 0;
    int16_t a0[9], a1[9], b2[9];
    for (int i = 0; i < 9; i++) {
        a0[i] = (int16_t)((uint16_t)b[4 + i * 2] | ((uint16_t)b[5 + i * 2] << 8));
        a1[i] = (int16_t)((uint16_t)b[22 + i * 2] | ((uint16_t)b[23 + i * 2] << 8));
        b2[i] = (int16_t)((uint16_t)b[40 + i * 2] | ((uint16_t)b[41 + i * 2] << 8));
    }
    if (!is_clean_factory_a0(a0, 0xffffu) || !is_valid_q10_matrix(a1) || !is_valid_q10_matrix(b2)) return 0;
    for (int i = 0; i < 9; i++) {
        s->stock_a0[i] = a0[i];
        s->stock_a1[i] = a1[i];
        s->stock_b2[i] = b2[i];
    }
    return 1;
}

static void save_persist_stock_mat(volatile struct live_state *s) {
    uint8_t b[64];
    for (int i = 0; i < 64; i++) b[i] = 0u;
    b[0] = 'S'; b[1] = 'M'; b[2] = 'A'; b[3] = 'T';
    for (int i = 0; i < 9; i++) {
        uint16_t v0 = (uint16_t)s->stock_a0[i];
        uint16_t v1 = (uint16_t)s->stock_a1[i];
        uint16_t v2 = (uint16_t)s->stock_b2[i];
        b[4 + i * 2]  = (uint8_t)(v0 & 0xffu); b[5 + i * 2]  = (uint8_t)(v0 >> 8);
        b[22 + i * 2] = (uint8_t)(v1 & 0xffu); b[23 + i * 2] = (uint8_t)(v1 >> 8);
        b[40 + i * 2] = (uint8_t)(v2 & 0xffu); b[41 + i * 2] = (uint8_t)(v2 >> 8);
    }
    uint32_t h = fnv1a_32(b, 60u);
    b[60] = (uint8_t)(h & 0xffu); b[61] = (uint8_t)((h >> 8) & 0xffu);
    b[62] = (uint8_t)((h >> 16) & 0xffu); b[63] = (uint8_t)((h >> 24) & 0xffu);
    int fd = (int)sc3(5, (long)PERSIST_STOCK_MAT, 0x241 /* O_WRONLY|O_CREAT|O_TRUNC */, 0644);
    if (fd >= 0) {
        sc3(4, fd, (long)b, 64);
        sc3(6, fd, 0, 0);
    }
}

static void snapshot_stock_matrices(int fd, const struct isp_pa_set *p, volatile struct live_state *s) {
    if (load_persist_stock_mat(s)) {
        s->stock_mat_ok = 1u;
        log_line("stock_mat_disk", (uint32_t)(uint16_t)s->stock_a0[0]);
        return;
    }
    uint16_t raw0[9], raw1[9], raw2[9], cc_val = 0xffffu;
    raw0[0] = 0u;
    int16_t m0[9], m1[9], m2[9];
    if (p->cc_tuning_pa) {
        uint16_t cc_tmp = 0xffffu;
        if (read_table_u16(fd, p->cc_tuning_pa, 1, &cc_tmp)) cc_val = cc_tmp;
    }
    int clean = 0;
    if (p->color_a0_pa && p->color_a1_pa && p->color_b2_pa &&
        read_table_u16(fd, p->color_a0_pa, 9, raw0) &&
        read_table_u16(fd, p->color_a1_pa, 9, raw1) &&
        read_table_u16(fd, p->color_b2_pa, 9, raw2)) {
        for (int i = 0; i < 9; i++) {
            m0[i] = (int16_t)raw0[i];
            m1[i] = (int16_t)raw1[i];
            m2[i] = (int16_t)raw2[i];
        }
        if (is_clean_factory_a0(m0, cc_val) && is_valid_q10_matrix(m1) && is_valid_q10_matrix(m2)) {
            clean = 1;
        }
    }
    if (clean) {
        for (int i = 0; i < 9; i++) {
            s->stock_a0[i] = m0[i];
            s->stock_a1[i] = m1[i];
            s->stock_b2[i] = m2[i];
        }
        save_persist_stock_mat(s);
        log_line("stock_mat_clean", (uint32_t)(uint16_t)m0[0]);
    } else {
        /* DRAM A0/A1/B2 was already poisoned by a prior LUT saved into Sony's CamShadow!
         * Refuse to snapshot the poisoned LUT; fall back to pure built-in factory stock. */
        for (int i = 0; i < 9; i++) {
            s->stock_a0[i] = COLOR_A0_STOCK[i];
            s->stock_a1[i] = COLOR_A1_STOCK[i];
            s->stock_b2[i] = COLOR_B2_STOCK[i];
        }
        log_line("stock_mat_fb", ((uint32_t)cc_val << 16) | (uint32_t)(uint16_t)raw0[0]);
    }
    s->stock_mat_ok = 1u;
}

/* Verify an ISP profile via 576-byte immutable .rodata proof (full 96x4B EC_GAMMA_STOCK +
 * full 96x2B FC_GAMMA_STOCK) plus structural Q10 3x3 validation of live .bss COLOR_A0_PA!
 * Real cameras carry per-unit sensor calibration in COLOR_A0_PA (e.g. 0x04f3=1267 vs 0x04d9=1241),
 * so matching immutable 576B .rodata + structural Q10 A0 is BOTH strictly fail-closed AND universal! */
static int verify_isp_profile(int fd, const struct isp_pa_set *p, volatile struct live_state *s) {
    uint16_t fc[96];
    uint32_t ec[96];
    uint16_t a0_raw[9];
    int16_t  a0[9];

    if (!read_table_u16(fd, p->fc_gamma_pa, 96, fc)) return 0;
    for (int i = 0; i < 96; i++) {
        if (fc[i] != FC_GAMMA_STOCK[i]) return 0;
    }
    if (!read_table_u32(fd, p->ec_gamma_pa, 96, ec)) return 0;
    for (int i = 0; i < 96; i++) {
        if (ec[i] != EC_GAMMA_STOCK[i]) return 0;
    }
    if (!read_table_u16(fd, p->color_a0_pa, 9, a0_raw)) return 0;
    for (int i = 0; i < 9; i++) a0[i] = (int16_t)a0_raw[i];
    if (!is_valid_q10_matrix(a0)) {
        log_line("isp_a0_rej", ((uint32_t)a0_raw[0] << 16) | (uint32_t)a0_raw[4]);
        persist_trace("isp_a0_rej", ((uint32_t)a0_raw[0] << 16) | (uint32_t)a0_raw[4], 0);
        return 0;
    }

    snapshot_stock_matrices(fd, p, s);
    log_line("isp_a0_0", (uint32_t)a0_raw[0]);
    persist_trace("isp_a0_0", (uint32_t)a0_raw[0], 0);
    return 1;
}

/* Tier-2 Fallback: Strict read-only 576-byte .rodata signature scanner for unknown FW 2.00 sub-revs.
 * Scans for exact 192B FC_GAMMA_STOCK + exact 384B EC_GAMMA_STOCK at fc-0x39e24 FIRST (never assuming
 * a single unit's COLOR_A0_STOCK=1241!), then verifies a matching Q10 A0+A1+B2 triplet if present. */
static int scan_isp_profile(int fd, volatile struct live_state *s) {
    uint32_t found_fc = 0u, found_a0 = 0u;

    /* 1. Scan 0x03e00000..0x03f80000 for exact 96-knot FC_GAMMA_STOCK + exact 96-knot EC_GAMMA_STOCK */
    for (uint32_t page = 0x03e00000u; page < 0x03f80000u && !found_fc; page += 4096u) {
        long m = sc6(192, 0, 8192, 1 /* PROT_READ */, 1 /* MAP_SHARED */, fd, (long)(page >> 12));
        if ((uint32_t)m >= 0xfffff000u || m == 0) continue;
        const volatile uint8_t *p = (const volatile uint8_t *)m;
        for (uint32_t off = 0u; off < 4096u; off += 2u) {
            const volatile uint16_t *fc = (const volatile uint16_t *)(p + off);
            if (fc[0] != FC_GAMMA_STOCK[0] || fc[32] != FC_GAMMA_STOCK[32] ||
                fc[64] != FC_GAMMA_STOCK[64] || fc[95] != FC_GAMMA_STOCK[95]) continue;
            int ok = 1;
            for (int i = 0; i < 96; i++) {
                if (fc[i] != FC_GAMMA_STOCK[i]) { ok = 0; break; }
            }
            if (!ok) continue;
            uint32_t ec_pa = (page + off) - 0x39e24u;
            uint32_t ec_chk[96];
            if (read_table_u32(fd, ec_pa, 96, ec_chk)) {
                int ec_ok = 1;
                for (int i = 0; i < 96; i++) {
                    if (ec_chk[i] != EC_GAMMA_STOCK[i]) { ec_ok = 0; break; }
                }
                if (ec_ok) { found_fc = page + off; break; }
            }
        }
        sc3(91, m, 8192, 0);
    }
    if (!found_fc) return 0;

    /* 2. Scan 0x043c0000..0x04540000 for valid Q10 triplet A0 (+0) + A1 (+0x12) + B2 (+0xf24) */
    for (uint32_t page = 0x043c0000u; page < 0x04540000u && !found_a0; page += 4096u) {
        long m = sc6(192, 0, 8192, 1 /* PROT_READ */, 1 /* MAP_SHARED */, fd, (long)(page >> 12));
        if ((uint32_t)m >= 0xfffff000u || m == 0) continue;
        const volatile uint8_t *p = (const volatile uint8_t *)m;
        for (uint32_t off = 0u; off < 4096u; off += 2u) {
            int16_t a0[9], a1[9], b2[9];
            const volatile int16_t *pa0 = (const volatile int16_t *)(p + off);
            if (pa0[0] < 900 || pa0[0] > 1600 || pa0[4] < 900 || pa0[4] > 1600 || pa0[8] < 900 || pa0[8] > 1600)
                continue;
            const volatile int16_t *pa1 = (const volatile int16_t *)(p + off + 0x12u);
            const volatile int16_t *pb2 = (const volatile int16_t *)(p + off + 0xf24u);
            for (int i = 0; i < 9; i++) { a0[i] = pa0[i]; a1[i] = pa1[i]; b2[i] = pb2[i]; }
            if (is_valid_q10_matrix(a0) && is_valid_q10_matrix(a1) && is_valid_q10_matrix(b2) &&
                a1[0] >= 800 && a1[0] <= 1500 && b2[0] >= 800 && b2[0] <= 1400) {
                found_a0 = page + off;
                break;
            }
        }
        sc3(91, m, 8192, 0);
    }

    s->dyn_pa.ec_gamma_pa  = found_fc - 0x39e24u;
    s->dyn_pa.fc_gamma_pa  = found_fc;
    s->dyn_pa.color_a0_pa  = found_a0;
    s->dyn_pa.color_a1_pa  = found_a0 ? (found_a0 + 0x12u) : 0u;
    s->dyn_pa.color_b2_pa  = found_a0 ? (found_a0 + 0xf24u) : 0u;
    s->dyn_pa.cc_tuning_pa = found_a0 ? (found_a0 - 0xa6u) : 0u;
    s->dyn_pa.refadr0_pa   = 0u; /* Safely skip RefAdr on undiscovered sub-rev */
    s->dyn_pa.rev_tag      = 0x5ca0u;
    struct isp_pa_set cp = s->dyn_pa;
    snapshot_stock_matrices(fd, &cp, s);
    return 1;
}

struct isp_cache_blob {
    struct isp_pa_set pa;
    uint32_t mat_magic; /* 0x4d415431 "MAT1" */
    int16_t  a0[9];
    int16_t  a1[9];
    int16_t  b2[9];
    uint16_t pad;
};

static void save_ram_isp_cache(const struct isp_pa_set *p, volatile struct live_state *s) {
    /* RAM-only cache in /tmp_bt (cleared automatically on reboot) so hot-reloads never lose
     * the verified ISP profile or this camera's exact factory-calibrated stock A0/A1/B2. */
    struct isp_cache_blob blob;
    blob.pa = *p;
    blob.mat_magic = s->stock_mat_ok ? 0x4d415431u : 0u;
    for (int i = 0; i < 9; i++) {
        blob.a0[i] = s->stock_a0[i];
        blob.a1[i] = s->stock_a1[i];
        blob.b2[i] = s->stock_b2[i];
    }
    blob.pad = 0u;
    int fd = (int)sc3(5, (long)ISP_CACHE_PATH, 0x241, 0644);
    if (fd >= 0) {
        sc3(4, fd, (long)&blob, (long)sizeof(blob));
        sc3(6, fd, 0, 0);
    }
}

static int load_ram_isp_cache(volatile struct live_state *s) {
    int fd = (int)sc3(5, (long)ISP_CACHE_PATH, 0, 0);
    if (fd < 0) return 0;
    struct isp_cache_blob blob;
    long r = sc3(3, fd, (long)&blob, (long)sizeof(blob));
    sc3(6, fd, 0, 0);
    if (r != (long)sizeof(blob)) return 0;
    if (blob.pa.rev_tag != 0x2021u && blob.pa.rev_tag != 0x2019u && blob.pa.rev_tag != 0x6100u && blob.pa.rev_tag != 0x5ca0u) return 0;
    s->dyn_pa = blob.pa;
    if (blob.mat_magic == 0x4d415431u) {
        for (int i = 0; i < 9; i++) {
            s->stock_a0[i] = blob.a0[i];
            s->stock_a1[i] = blob.a1[i];
            s->stock_b2[i] = blob.b2[i];
        }
        s->stock_mat_ok = 1u;
    }
    return 1;
}

static const struct isp_pa_set *resolve_isp_profile(int fd, volatile struct live_state *s) {
    if (s->isp_profile == 1u) return &ISP_PROFILES[0];
    if (s->isp_profile == 2u) return &ISP_PROFILES[1];
    if (s->isp_profile == 3u) return (const struct isp_pa_set *)&s->dyn_pa;
    if (s->isp_profile == 0xffu) return 0;
    for (uint32_t i = 0; i < 2u; i++) {
        if (verify_isp_profile(fd, &ISP_PROFILES[i], s)) {
            s->isp_profile = (uint8_t)(i + 1u);
            save_ram_isp_cache(&ISP_PROFILES[i], s);
            log_line("isp_prof", ISP_PROFILES[i].rev_tag);
            persist_trace("isp_prof", ISP_PROFILES[i].rev_tag, 0);
            return &ISP_PROFILES[i];
        }
    }
    if (scan_isp_profile(fd, s)) {
        s->isp_profile = 3u;
        struct isp_pa_set cp = s->dyn_pa;
        save_ram_isp_cache(&cp, s);
        log_line("isp_prof", s->dyn_pa.rev_tag);
        persist_trace("isp_prof", s->dyn_pa.rev_tag, 0);
        return (const struct isp_pa_set *)&s->dyn_pa;
    }
    if (load_ram_isp_cache(s)) {
        s->isp_profile = 3u;
        log_line("isp_cache", s->dyn_pa.rev_tag);
        persist_trace("isp_cache", s->dyn_pa.rev_tag, 0);
        return (const struct isp_pa_set *)&s->dyn_pa;
    }
    /* SAFETY GUARD: Never write blindly to /dev/mem if stock ISP signature does not match!
     * Record exact 2019/2021 A0[0]+FC[32] readbacks so field logs pinpoint any mismatch in 1 shot. */
    uint16_t d19_a0[9], d19_fc[96], d21_a0[9], d21_fc[96];
    uint32_t p19 = ((read_table_u16(fd, ISP_PROFILES[1].color_a0_pa, 9, d19_a0) ? (uint32_t)d19_a0[0] : 0xffffu) << 16) |
                   (read_table_u16(fd, ISP_PROFILES[1].fc_gamma_pa, 96, d19_fc) ? (uint32_t)d19_fc[32] : 0xffffu);
    uint32_t p21 = ((read_table_u16(fd, ISP_PROFILES[0].color_a0_pa, 9, d21_a0) ? (uint32_t)d21_a0[0] : 0xffffu) << 16) |
                   (read_table_u16(fd, ISP_PROFILES[0].fc_gamma_pa, 96, d21_fc) ? (uint32_t)d21_fc[32] : 0xffffu);
    s->isp_profile = 0xffu;
    log_line("isp_nomatch", p19);
    log_line("isp_nom21", p21);
    persist_trace("isp_nomatch", p19, 0);
    persist_trace("isp_nom21", p21, 0);
    return 0;
}

static void write_table(int fd, uint32_t pa, int n, int sz, const void *src) {
    if (!pa) return;
    uint32_t base = pa & ~0xfffu, off = pa & 0xfffu;
    if (off + (uint32_t)(n * sz) > 4096u) return;
    long m = sc6(192, 0, 4096, 3, 1, fd, (long)(base >> 12));
    if ((uint32_t)m >= 0xfffff000u || m == 0) return;
    volatile uint8_t *dst = (volatile uint8_t *)(m + off);
    if (sz == 4) {
        const uint32_t *s32 = (const uint32_t *)src;
        for (int i = 0; i < n; i++) ((volatile uint32_t *)dst)[i] = s32[i];
    } else {
        const uint16_t *s16 = (const uint16_t *)src;
        for (int i = 0; i < n; i++) ((volatile uint16_t *)dst)[i] = s16[i];
    }
    __asm__ volatile("dsb" ::: "memory");
    sc3(91, m, 4096, 0);
}

static uint32_t readback_u16_idx(int fd, uint32_t pa, uint32_t idx) {
    if (!pa) return 0xffffffffu;
    uint32_t base = pa & ~0xfffu, off = pa & 0xfffu;
    long m = sc6(192, 0, 4096, 1, 1, fd, (long)(base >> 12));
    if ((uint32_t)m >= 0xfffff000u || m == 0) return 0xffffffffu;
    uint32_t v = ((const volatile uint16_t *)(m + off))[idx];
    sc3(91, m, 4096, 0);
    return v;
}

static uint32_t readback_u8(int fd, uint32_t pa) {
    if (!pa) return 0xffffffffu;
    uint32_t base = pa & ~0xfffu, off = pa & 0xfffu;
    long m = sc6(192, 0, 4096, 1, 1, fd, (long)(base >> 12));
    if ((uint32_t)m >= 0xfffff000u || m == 0) return 0xffffffffu;
    uint32_t v = ((const volatile uint8_t *)(m + off))[0];
    sc3(91, m, 4096, 0);
    return v;
}

static uint32_t readback_fc0(int fd, uint32_t fc_pa) {
    return readback_u16_idx(fd, fc_pa, 32u);
}

static uint32_t readback_ec32(int fd, uint32_t ec_pa) {
    uint32_t base = ec_pa & ~0xfffu, off = ec_pa & 0xfffu;
    long m = sc6(192, 0, 4096, 1, 1, fd, (long)(base >> 12));
    if ((uint32_t)m >= 0xfffff000u || m == 0) return 0xffffffffu;
    uint32_t v = ((const volatile uint32_t *)(m + off))[32];
    sc3(91, m, 4096, 0);
    return v;
}

static void lut_msleep(uint32_t ms) {
    struct { long tv_sec; long tv_nsec; } ts;
    ts.tv_sec = (long)(ms / 1000u);
    ts.tv_nsec = (long)(ms % 1000u) * 1000000L;
    sc3(162 /* __NR_nanosleep */, (long)&ts, 0, 0);
}

static uint32_t resolve_libobj_base_lut(volatile struct live_state *s) {
    if (s->libobj_base != 0u) return s->libobj_base;
    int fd = (int)sc3(5, (long)"/proc/self/maps", 0, 0);
    if (fd < 0) return 0u;
    char buf[512], line[200];
    uint32_t len = 0, found = 0u;
    long got;
    while ((got = sc3(3, fd, (long)buf, (long)sizeof(buf))) > 0) {
        for (long k = 0; k < got; k++) {
            char ch = buf[k];
            if (ch != '\n') { if (len + 1u < sizeof(line)) line[len++] = ch; continue; }
            line[len] = 0;
            if (str_has_sub(line, "libObj.so")) {
                uint32_t addr = 0u;
                for (uint32_t i = 0; i < len && line[i] != '-'; i++) {
                    char h = line[i];
                    uint32_t d;
                    if (h >= '0' && h <= '9') d = (uint32_t)(h - '0');
                    else if (h >= 'a' && h <= 'f') d = (uint32_t)(h - 'a' + 10);
                    else if (h >= 'A' && h <= 'F') d = (uint32_t)(h - 'A' + 10);
                    else break;
                    addr = (addr << 4) | d;
                }
                if (addr != 0u) { found = addr; break; }
            }
            len = 0;
        }
        if (found != 0u) break;
    }
    sc3(6, fd, 0, 0);
    if (found != 0u) s->libobj_base = found;
    return found;
}

static uint8_t scale_lut_byte(int8_t sv, uint8_t strength) {
    if (strength == 0u) return (uint8_t)sv;
    if (strength == 1u) return (uint8_t)((sv * 3) >> 2);
    if (strength == 2u) return (uint8_t)(sv >> 1);
    return (uint8_t)(sv >> 2);
}

static void write_refadr_bytes(int fd, uint32_t ref_pa, const uint8_t *lut, uint8_t strength) {
    uint32_t base = ref_pa & ~0xfffu, off = ref_pa & 0xfffu;
    uint32_t first = 4096u - off;
    if (first > 1215u) first = 1215u;
    long m0 = sc6(192, 0, 4096, 3, 1, fd, (long)(base >> 12));
    if ((uint32_t)m0 >= 0xfffff000u || m0 == 0) return;
    for (uint32_t i = 0; i < first; i++) {
        ((volatile uint8_t *)(m0 + off))[i] = lut ? scale_lut_byte((int8_t)lut[i], strength) : 0u;
    }
    __asm__ volatile("dsb" ::: "memory");
    sc3(91, m0, 4096, 0);
    if (first < 1215u) {
        long m1 = sc6(192, 0, 4096, 3, 1, fd, (long)((base + 4096u) >> 12));
        if ((uint32_t)m1 >= 0xfffff000u || m1 == 0) return;
        for (uint32_t i = first; i < 1215u; i++) {
            ((volatile uint8_t *)m1)[i - first] = lut ? scale_lut_byte((int8_t)lut[i], strength) : 0u;
        }
        __asm__ volatile("dsb" ::: "memory");
        sc3(91, m1, 4096, 0);
    }
}

static void write_refadr(int fd, const struct isp_pa_set *p, int on, const uint8_t *lut, uint8_t strength) {
    if (!p->refadr0_pa) return; /* Tier-2 unknown sub-rev: safely skip RefAdr write */
    uint16_t cc_val = on ? 0x0000u : 0xffffu;
    if (on) {
        /* When on=1 and lut==NULL (e.g. Tri-X 400 B&W), write zero deltas and keep cc_tuning=0x0000
         * so scrolling between built-in LUTs never toggles Sony's hardware 3D-LUT block OFF/ON. */
        write_refadr_bytes(fd, p->refadr0_pa, lut, strength);
        write_table(fd, p->cc_tuning_pa, 1, 2, &cc_val);
    } else {
        write_table(fd, p->cc_tuning_pa, 1, 2, &cc_val);
        write_refadr_bytes(fd, p->refadr0_pa, 0, 0);
    }
}

static uint32_t current_preset_idx(volatile struct live_state *s) {
    uint32_t cur = (s->cursor < s->pack_len) ? s->cursor : 0u;
    uint32_t idx = s->pack_slots[cur];
    uint32_t total = LIVE_N_PRESETS + (uint32_t)s->custom_cnt;
    return (idx < total) ? idx : 0u;
}

__attribute__((section(".rodata.zh_names"), used, aligned(4)))
static const char BADGES_ZH[LIVE_N_PRESETS][16] = {
    "原廠關閉",
    "Portra 400",
    "CineStill 800T",
    "Fuji Provia",
    "Kodak Gold",
    "Tri-X 400",
    "Classic Chrome",
    "Agfa Ultra 100",
    "Polaroid 669",
    "Fuji Acros",
    "Polaroid PX680+",
};

static const char *preset_display_name(volatile struct live_state *s, uint32_t idx, int lang) {
    if (idx == 0u) {
        return lang == LANG_ZH_TW ? "原廠關閉" : (lang == LANG_ZH_CN ? "原厂关闭" : "Stock OFF");
    }
    if (idx < LIVE_N_PRESETS) return BADGES_ZH[idx];
    uint32_t ci = idx - LIVE_N_PRESETS;
    if (ci < s->custom_cnt) return (const char *)(uintptr_t)s->custom[ci].name;
    return BADGES_ZH[0];
}

static void update_status(volatile struct live_state *s, uint32_t idx) {
    const char *src = (idx < LIVE_N_PRESETS)
        ? BADGES_ZH[idx]
        : ((idx - LIVE_N_PRESETS < s->custom_cnt)
            ? (const char *)(uintptr_t)s->custom[idx - LIVE_N_PRESETS].name
            : BADGES_ZH[0]);
    int i = 0;
    for (; src[i] && i < 15; i++) s->status[i] = src[i];
    s->status[i] = '\0';
}

static const char POFF_CB_PATH[] = "/tmp_bt/mods/lut_poff.ptr";

/* Synchronous stock ISP restore invoked by ShutterSound's EventManager::push hook on
 * KEY_POWER_OFF (0x15010012) BEFORE Sony's shutdown handler saves CamShadow to Backup.bin! */
static void live_poweroff_restore(void) {
    volatile struct live_state *s = LS;
    /* Issue #34: Latch poweroff_latched BEFORE locking so any debouncing/waking worker or
     * shutdown-triggered live_cs_exit cannot overwrite the restored stock ISP! */
    __atomic_store_n(&s->poweroff_latched, 1u, __ATOMIC_RELEASE);
    __atomic_store_n(&s->keep_active, 0u, __ATOMIC_RELEASE);
    __sync_synchronize();
    const struct isp_pa_set *pa = 0;
    if (s->isp_profile == 1u) pa = &ISP_PROFILES[0];
    else if (s->isp_profile == 2u) pa = &ISP_PROFILES[1];
    else if (s->isp_profile == 3u) pa = (const struct isp_pa_set *)&s->dyn_pa;
    if (!pa) return;
    /* Spin on isp_lock (max ~25ms) so any in-flight apply_preset completes before stock write */
    int got_lock = 0;
    for (int tries = 0; tries < 250; tries++) {
        if (!__sync_lock_test_and_set(&s->isp_lock, 1u)) { got_lock = 1; break; }
        struct { long tv_sec; long tv_nsec; } ts = { 0, 100000L };
        sc3(162 /* nanosleep */, (long)&ts, 0, 0);
    }
    uint32_t p = __atomic_load_n(&s->pending_seq, __ATOMIC_ACQUIRE);
    __atomic_store_n(&s->applied_seq, p, __ATOMIC_RELEASE);
    int fd = (int)sc3(5, (long)"/dev/mem", 2 /* O_RDWR */, 0);
    if (fd >= 0) {
        int16_t a0[9], a1[9], b2[9];
        for (int i = 0; i < 9; i++) {
            a0[i] = s->stock_mat_ok ? s->stock_a0[i] : COLOR_A0_STOCK[i];
            a1[i] = s->stock_mat_ok ? s->stock_a1[i] : COLOR_A1_STOCK[i];
            b2[i] = s->stock_mat_ok ? s->stock_b2[i] : COLOR_B2_STOCK[i];
        }
        write_table(fd, pa->ec_gamma_pa, 96, 4, EC_GAMMA_STOCK);
        write_table(fd, pa->fc_gamma_pa, 96, 2, FC_GAMMA_STOCK);
        write_table(fd, pa->color_a0_pa, 9, 2, a0);
        write_table(fd, pa->color_a1_pa, 9, 2, a1);
        write_table(fd, pa->color_b2_pa, 9, 2, b2);
        write_refadr(fd, pa, 0, 0, 0);
        sc3(6, fd, 0, 0);
        log_line("poweroff_stock_ok", (uint32_t)(uint16_t)a0[0]);
        persist_trace("poweroff_stock_ok", (uint32_t)(uint16_t)a0[0], 0);
    }
    if (got_lock) __sync_lock_release(&s->isp_lock);
}

static void publish_poweroff_cb(int active) {
    if (!active) {
        sc3(10 /* unlink */, (long)POFF_CB_PATH, 0, 0);
        return;
    }
    uint32_t rec[2];
    rec[0] = 0x504f4646u; /* "POFF" */
    rec[1] = (uint32_t)(uintptr_t)&live_poweroff_restore;
    int fd = (int)sc3(5, (long)POFF_CB_PATH, 0x241, 0644);
    if (fd >= 0) {
        sc3(4, fd, (long)rec, 8);
        sc3(6, fd, 0, 0);
    }
}

static void apply_preset(volatile struct live_state *s) {
    while (__sync_lock_test_and_set(&s->isp_lock, 1u)) {
        lut_msleep(1u);
    }
    if (__atomic_load_n(&s->poweroff_latched, __ATOMIC_ACQUIRE)) {
        __sync_lock_release(&s->isp_lock);
        return;
    }
    uint32_t idx = current_preset_idx(s);
    update_status(s, idx);
    s->isp_ok = 0u;
    s->last_fc_pa = 0u;
    s->last_fc32_exp = 0u;
    s->last_fc32_got = 0xffffffffu;
    int fd = (int)sc3(5, (long)"/dev/mem", 2 /* O_RDWR: fast non-blocking mmap write */, 0);
    if (fd < 0) {
        log_line("mem_open_err", (uint32_t)(-fd));
        persist_trace("mem_open_err", (uint32_t)(-fd), 0);
        __sync_lock_release(&s->isp_lock);
        return;
    }

    const struct isp_pa_set *pa = resolve_isp_profile(fd, s);
    if (!pa) {
        s->keep_active = 0u;
        sc3(6, fd, 0, 0);
        __sync_lock_release(&s->isp_lock);
        return;
    }
    s->last_fc_pa = pa->fc_gamma_pa;

    uint32_t ec_buf[96];
    uint16_t fc_buf[96];
    int16_t  a0_buf[9], a1_buf[9], b2_buf[9];

    int all_zero = (s->contrast == 0 && s->shadows == 0 && s->sat == 0 &&
                    s->highlights == 0 && s->warmth == 0 && s->tint == 0);

    int16_t base_a0[9], base_a1[9], base_b2[9];
    for (int i = 0; i < 9; i++) {
        base_a0[i] = s->stock_mat_ok ? s->stock_a0[i] : COLOR_A0_STOCK[i];
        base_a1[i] = s->stock_mat_ok ? s->stock_a1[i] : COLOR_A1_STOCK[i];
        base_b2[i] = s->stock_mat_ok ? s->stock_b2[i] : COLOR_B2_STOCK[i];
    }

    if (idx == 0u && all_zero) {
        s->keep_active = 0u;
        write_table(fd, pa->ec_gamma_pa, 96, 4, EC_GAMMA_STOCK);
        write_table(fd, pa->fc_gamma_pa, 96, 2, FC_GAMMA_STOCK);
        write_table(fd, pa->color_a0_pa, 9, 2, base_a0);
        write_table(fd, pa->color_a1_pa, 9, 2, base_a1);
        write_table(fd, pa->color_b2_pa, 9, 2, base_b2);
        write_refadr(fd, pa, 0, 0, 0);
        publish_poweroff_cb(0);
        s->last_fc32_exp = FC_GAMMA_STOCK[32];
        s->last_fc32_got = readback_fc0(fd, pa->fc_gamma_pa);
        s->isp_ok = (s->last_fc32_got == s->last_fc32_exp) ? 1u : 0u;
    } else {
        int is_custom = (idx >= LIVE_N_PRESETS && (idx - LIVE_N_PRESETS) < s->custom_cnt);
        const struct custom_lut_file *cl = is_custom
            ? (const struct custom_lut_file *)(uintptr_t)&s->custom[idx - LIVE_N_PRESETS] : 0;

        for (int i = 0; i < 96; i++) {
            uint16_t fc_src = is_custom ? cl->fc[i] : (idx == 0u ? FC_GAMMA_STOCK[i] : LIVE_FC[idx - 1u][i]);
            uint16_t fc_base = (idx == 0u)
                ? FC_GAMMA_STOCK[i]
                : (uint16_t)blend_val(FC_GAMMA_STOCK[i], fc_src, s->strength);
            fc_buf[i] = adjust_tone_10(fc_base, s->contrast, s->shadows, s->highlights);

            uint16_t ec_s = (uint16_t)(EC_GAMMA_STOCK[i] >> 6);
            uint16_t ec_src = is_custom ? (uint16_t)(cl->ec[i] >> 6)
                                        : (idx == 0u ? ec_s : (uint16_t)(LIVE_EC[idx - 1u][i] >> 6));
            uint16_t ec_base = (idx == 0u)
                ? ec_s
                : (uint16_t)blend_val(ec_s, ec_src, s->strength);
            ec_buf[i] = ((uint32_t)adjust_tone_10(ec_base, s->contrast, s->shadows, s->highlights)) << 6;
        }
        const int16_t *s_a0 = is_custom ? cl->a0 : (idx == 0u ? base_a0 : LIVE_A0[idx - 1u]);
        const int16_t *s_a1 = is_custom ? cl->a1 : (idx == 0u ? base_a1 : LIVE_A1[idx - 1u]);
        const int16_t *s_b2 = is_custom ? cl->b2 : (idx == 0u ? base_b2 : LIVE_B2[idx - 1u]);
        uint8_t st = (idx == 0u) ? 0u : s->strength;
        tune_matrix9(base_a0, s_a0, st, s->sat, s->warmth, s->tint, a0_buf);
        tune_matrix9(base_a1, s_a1, st, s->sat, s->warmth, s->tint, a1_buf);
        tune_matrix9(base_b2, s_b2, st, s->sat, s->warmth, s->tint, b2_buf);

        int ref_on = 0;
        const uint8_t *ref_src = 0;
        if (is_custom) {
            ref_on = 1;
            ref_src = ((cl->flags & 1u) != 0u) ? cl->refadr : 0;
        } else if (idx != 0u) {
            ref_on = 1;
            int8_t li = LIVE_LUT_IDX[idx];
            ref_src = (li >= 0) ? LIVE_REFADR[li] : 0;
        }

        for (int i = 0; i < 96; i++) {
            s->keep_ec[i] = ec_buf[i];
            s->keep_fc[i] = fc_buf[i];
        }
        for (int i = 0; i < 9; i++) {
            s->keep_a0[i] = a0_buf[i];
            s->keep_a1[i] = a1_buf[i];
            s->keep_b2[i] = b2_buf[i];
        }
        uint32_t chk_idx = 0xffffu;
        uint8_t  chk_val = 0u;
        for (uint32_t i = 0; i < 1215u; i++) {
            uint8_t b = (ref_on && ref_src) ? scale_lut_byte((int8_t)ref_src[i], s->strength) : 0u;
            s->keep_refadr[i] = b;
            if (chk_idx == 0xffffu && b != 0u) {
                chk_idx = i;
                chk_val = b;
            }
        }
        s->keep_ec_pa  = pa->ec_gamma_pa;
        s->keep_fc_pa  = pa->fc_gamma_pa;
        s->keep_a0_pa  = pa->color_a0_pa;
        s->keep_a1_pa  = pa->color_a1_pa;
        s->keep_b2_pa  = pa->color_b2_pa;
        s->keep_cc_pa  = pa->cc_tuning_pa;
        s->keep_ref_pa = pa->refadr0_pa;
        s->keep_ref_on = (uint32_t)ref_on;
        s->keep_ref_chk_idx = (uint16_t)chk_idx;
        s->keep_ref_chk_val = chk_val;
        s->keep_active = 1u;

        write_table(fd, pa->ec_gamma_pa, 96, 4, ec_buf);
        write_table(fd, pa->fc_gamma_pa, 96, 2, fc_buf);
        write_table(fd, pa->color_a0_pa, 9, 2, a0_buf);
        write_table(fd, pa->color_a1_pa, 9, 2, a1_buf);
        write_table(fd, pa->color_b2_pa, 9, 2, b2_buf);
        write_refadr(fd, pa, ref_on, ref_src, s->strength);
        publish_poweroff_cb(1);
        s->last_fc32_exp = fc_buf[32];
        s->last_fc32_got = readback_fc0(fd, pa->fc_gamma_pa);
        s->isp_ok = (s->last_fc32_got == s->last_fc32_exp) ? 1u : 0u;
    }
    sc3(6, fd, 0, 0);
    __sync_lock_release(&s->isp_lock);
}

static void *isp_worker_thread(void *arg) {
    (void)arg;
    volatile struct live_state *s = LS;
    for (;;) {
        if (__atomic_load_n(&s->poweroff_latched, __ATOMIC_ACQUIRE)) {
            lut_msleep(60u);
            continue;
        }
        uint32_t p = __atomic_load_n(&s->pending_seq, __ATOMIC_ACQUIRE);
        uint32_t a = __atomic_load_n(&s->applied_seq, __ATOMIC_ACQUIRE);
        if (p != a) {
            /* Sliding 35ms debounce: coalesce rapid dial/up/down bursts cleanly without blocking UI */
            lut_msleep(35u);
            for (int w = 0; w < 2; w++) {
                if (__atomic_load_n(&s->poweroff_latched, __ATOMIC_ACQUIRE)) break;
                uint32_t p2 = __atomic_load_n(&s->pending_seq, __ATOMIC_ACQUIRE);
                if (p2 == p) break;
                p = p2;
                lut_msleep(25u);
            }
            if (__atomic_load_n(&s->poweroff_latched, __ATOMIC_ACQUIRE)) continue;
            p = __atomic_load_n(&s->pending_seq, __ATOMIC_ACQUIRE);
            apply_preset(s);
            __atomic_store_n(&s->applied_seq, p, __ATOMIC_RELEASE);
            continue;
        }
        if (!__atomic_load_n(&s->poweroff_latched, __ATOMIC_ACQUIRE) &&
            __atomic_load_n(&s->keep_active, __ATOMIC_ACQUIRE) &&
            s->keep_ec_pa != 0u && s->keep_fc_pa != 0u &&
            !__sync_lock_test_and_set(&s->isp_lock, 1u)) {
            if (!__atomic_load_n(&s->poweroff_latched, __ATOMIC_ACQUIRE) &&
                s->keep_active && s->keep_ec_pa && s->keep_fc_pa) {
                int fd = (int)sc3(5, (long)"/dev/mem", 2 /* O_RDWR */, 0);
                if (fd >= 0) {
                    uint32_t drift = 0u;
                    uint32_t exp_fc = s->keep_fc[32];
                    uint32_t exp_ec = s->keep_ec[32];
                    uint32_t got_fc = readback_fc0(fd, s->keep_fc_pa);
                    uint32_t got_ec = readback_ec32(fd, s->keep_ec_pa);
                    if (got_fc != 0xffffffffu && got_fc != exp_fc) drift |= 1u;
                    if (got_ec != 0xffffffffu && got_ec != exp_ec) drift |= 2u;
                    if (s->keep_a0_pa != 0u) {
                        uint32_t exp_a0 = (uint16_t)s->keep_a0[0];
                        uint32_t got_a0 = readback_u16_idx(fd, s->keep_a0_pa, 0u);
                        if (got_a0 != 0xffffffffu && got_a0 != exp_a0) drift |= 4u;
                    }
                    if (s->keep_ref_pa != 0u && s->keep_cc_pa != 0u) {
                        uint32_t exp_cc = s->keep_ref_on ? 0x0000u : 0xffffu;
                        uint32_t got_cc = readback_u16_idx(fd, s->keep_cc_pa, 0u);
                        if (got_cc != 0xffffffffu && got_cc != exp_cc) drift |= 8u;
                    }
                    if (s->keep_ref_pa != 0u && s->keep_ref_on && s->keep_ref_chk_idx < 1215u) {
                        uint32_t got_ref = readback_u8(fd, s->keep_ref_pa + (uint32_t)s->keep_ref_chk_idx);
                        if (got_ref != 0xffffffffu && got_ref != (uint32_t)s->keep_ref_chk_val) drift |= 16u;
                    }
                    if (drift != 0u) {
                        /* Full-pipeline ISP re-arm (EC + FC + A0/A1/B2 + RefAdr0 + CC_TUNING)
                         * so still captures NEVER lose 3D LUT or color matrix after RTOS reloads! */
                        uint32_t ec_cp[96];
                        uint16_t fc_cp[96];
                        int16_t  a0_cp[9], a1_cp[9], b2_cp[9];
                        for (int i = 0; i < 96; i++) {
                            ec_cp[i] = s->keep_ec[i];
                            fc_cp[i] = s->keep_fc[i];
                        }
                        for (int i = 0; i < 9; i++) {
                            a0_cp[i] = s->keep_a0[i];
                            a1_cp[i] = s->keep_a1[i];
                            b2_cp[i] = s->keep_b2[i];
                        }
                        write_table(fd, s->keep_ec_pa, 96, 4, ec_cp);
                        write_table(fd, s->keep_fc_pa, 96, 2, fc_cp);
                        if (s->keep_a0_pa) write_table(fd, s->keep_a0_pa, 9, 2, a0_cp);
                        if (s->keep_a1_pa) write_table(fd, s->keep_a1_pa, 9, 2, a1_cp);
                        if (s->keep_b2_pa) write_table(fd, s->keep_b2_pa, 9, 2, b2_cp);
                        if (s->keep_ref_pa) {
                            uint16_t cc_val = s->keep_ref_on ? 0x0000u : 0xffffu;
                            if (s->keep_ref_on) {
                                /* keep_refadr is already strength-scaled -> pass strength=0 */
                                write_refadr_bytes(fd, s->keep_ref_pa,
                                                   (const uint8_t *)(uintptr_t)s->keep_refadr, 0u);
                                if (s->keep_cc_pa) write_table(fd, s->keep_cc_pa, 1, 2, &cc_val);
                            } else {
                                if (s->keep_cc_pa) write_table(fd, s->keep_cc_pa, 1, 2, &cc_val);
                                write_refadr_bytes(fd, s->keep_ref_pa, 0, 0u);
                            }
                        }
                        s->keep_rearm_cnt++;
                        if (s->keep_rearm_cnt <= 8u || (s->keep_rearm_cnt & 31u) == 0u) {
                            log_line("isp_full_rearm", (drift << 24) | (s->keep_rearm_cnt & 0xffffffu));
                        }
                    }
                    sc3(6, fd, 0, 0);
                }
            }
            __sync_lock_release(&s->isp_lock);
        }
        lut_msleep(s->active ? 45u : 60u);
    }
    return (void *)0;
}

static void ensure_isp_worker(volatile struct live_state *s) {
    if (__atomic_load_n(&s->worker_started, __ATOMIC_ACQUIRE)) return;
    uint32_t base = resolve_libobj_base_lut(s);
    if (!base) return;
    if (__sync_lock_test_and_set(&s->worker_started, 1u)) return;
    /* Shared 2019/2021 libObj.so ARM PLT offsets: pthread_create=0x101260, pthread_detach=0xfecf4 */
    typedef int (*pt_create_fn)(uint32_t *, void *, void *(*)(void *), void *);
    typedef int (*pt_detach_fn)(uint32_t);
    uint32_t tid = 0;
    if (((pt_create_fn)(base + 0x00101260u))(&tid, (void *)0, isp_worker_thread, (void *)0) == 0) {
        ((pt_detach_fn)(base + 0x000fecf4u))(tid);
        log_line("isp_worker_ok", tid);
    } else {
        __atomic_store_n(&s->worker_started, 0u, __ATOMIC_RELEASE);
    }
}

/* ---------------- Native 7-Slot ViewCreativeStyle Widget Control ---------------- */
static void *get_label(void *view, uint32_t wid) {
    void *w = ((get_widget_fn)PLT_GET_WIDGET)(view, wid);
    return w ? ((cast_fn)PLT_CHECK_LABEL)(w) : 0;
}

static void *get_box(void *view, uint32_t wid) {
    void *w = ((get_widget_fn)PLT_GET_WIDGET)(view, wid);
    return w ? ((cast_fn)FN_CAST_BTN_COMBO)(w) : 0;
}

static void *get_icon(void *view, uint32_t wid) {
    void *w = ((get_widget_fn)PLT_GET_WIDGET)(view, wid);
    return w ? ((cast_fn)PLT_CHECK_ICON)(w) : 0;
}

static void set_label_utf8(void *lbl, const char *txt) {
    if (!lbl) return;
    ((set_text_direct_fn)PLT_SET_TEXT_DIRECT)((uint8_t *)lbl + PAS_LABEL_GEN_OFF, txt);
}

static void get_slot_widgets(void *view, void *slots[7]) {
    slots[0] = get_box(view, WID_BOX0);     /* 對比度 */
    slots[1] = get_box(view, WID_BOX3);     /* 陰影暗部 */
    slots[2] = get_box(view, WID_BOX1);     /* 飽和度 */
    slots[3] = get_box(view, WID_BOX4);     /* 高光層次 */
    slots[4] = get_box(view, WID_BOX2);     /* 色溫冷暖 */
    slots[5] = get_box(view, WID_BOX5);     /* 色調微調 */
    slots[6] = get_label(view, WID_NAME_LBL2); /* 套用強度 100% */
}

/* IEEE-754 float bit patterns (avoid any soft-float runtime libcalls) */
/* Uniform 73px pitch across x=116..630 with matched visual widths for Set A (0,2,4) & Set B (1,3,5) */
static const uint32_t SLOT_POS_X[7] = {
    0x42e80000u, /* 116.0f - Slot 1 (BOX0, Set A) */
    0x433e0000u, /* 190.0f - Slot 2 (BOX3, Set B) */
    0x43830000u, /* 262.0f - Slot 3 (BOX1, Set A) */
    0x43a80000u, /* 336.0f - Slot 4 (BOX4, Set B) */
    0x43cc0000u, /* 408.0f - Slot 5 (BOX2, Set A) */
    0x43f10000u, /* 482.0f - Slot 6 (BOX5, Set B) */
    0x440b8000u, /* 558.0f - Slot 7 (LBL2, 100%)  */
};
#define SCALE_SETA_X 0x3f000000u /* 0.50f (150px -> 75px) */
#define SCALE_SETB_X 0x3f1eb852u /* 0.62f (115px -> 71px) */
#define SCALE_BOX_Y  0x3f6147aeu /* 0.88f */
#define SCALE_LBL_X  0x3f333333u /* 0.70f */
#define SCALE_LBL_Y  0x3f51eb85u /* 0.82f */
#define LBL7_POS_Y   0x43b80000u /* 368.0f */

static void apply_7slot_layout(void *view, volatile struct live_state *s) {
    if (s->geom_saved) return;
    void *slots[7];
    get_slot_widgets(view, slots);

    for (int i = 0; i < 7; i++) {
        if (!slots[i]) continue;
        const struct vec2_bits *p = ((get_vec2_fn)PLT_GET_LOCAL_POS)(slots[i]);
        const struct vec2_bits *sc = (const struct vec2_bits *)((const uint8_t *)slots[i] + WIDGET_SCALE_OFF);
        if (p) { s->orig_g[i].pos.x = p->x; s->orig_g[i].pos.y = p->y; }
        if (sc) { s->orig_g[i].scale.x = sc->x; s->orig_g[i].scale.y = sc->y; }
    }
    s->geom_saved = 1u;
    log_line("b0_pos_y", s->orig_g[0].pos.y);

    uint32_t row_y = s->orig_g[0].pos.y ? s->orig_g[0].pos.y : 0x43ae0000u; /* 348.0f */
    for (int i = 0; i < 7; i++) {
        if (!slots[i]) continue;
        struct vec2_bits np, nsc;
        np.x = SLOT_POS_X[i];
        np.y = (i < 6) ? row_y : LBL7_POS_Y;
        if (i == 6) {
            nsc.x = SCALE_LBL_X;
            nsc.y = SCALE_LBL_Y;
        } else {
            nsc.x = ((i & 1) == 0) ? SCALE_SETA_X : SCALE_SETB_X;
            nsc.y = SCALE_BOX_Y;
        }
        ((set_vec2_fn)PLT_SET_LOCAL_POS)(slots[i], &np);
        ((set_vec2_fn)PLT_SET_LOCAL_SCALE)(slots[i], &nsc);
    }

    /* Hide the fixed-width 3-slot & 4-slot background borders + stock Box "Std." badge */
    void *fa = get_icon(view, WID_FRAME_A);
    void *fb = get_icon(view, WID_FRAME_B);
    void *ob = ((get_widget_fn)PLT_GET_WIDGET)(view, WID_OPT_BOX);
    if (fa) ((set_disp_fn)PLT_SET_DISP_STATE)(fa, 0);
    if (fb) ((set_disp_fn)PLT_SET_DISP_STATE)(fb, 0);
    if (ob) {
        void *oc = ((cast_fn)FN_CAST_OPT_BOX)(ob);
        if (oc) ((set_disp_fn)PLT_SET_DISP_STATE)(oc, 0);
    }
}

static void restore_7slot_layout(void *view, volatile struct live_state *s) {
    void *hdr = get_label(view, WID_TITLE_LBL);
    if (hdr) {
        int lang = get_ui_lang(s);
        set_label_utf8(hdr, lang == LANG_ZH_TW ? "風格設定" : (lang == LANG_ZH_CN ? "创意风格" : "Creative Style"));
    }

    if (!s->geom_saved) return;
    void *slots[7];
    get_slot_widgets(view, slots);
    for (int i = 0; i < 7; i++) {
        if (!slots[i]) continue;
        struct vec2_bits op, osc;
        op.x = s->orig_g[i].pos.x;   op.y = s->orig_g[i].pos.y;
        osc.x = s->orig_g[i].scale.x; osc.y = s->orig_g[i].scale.y;
        ((set_vec2_fn)PLT_SET_LOCAL_POS)(slots[i], &op);
        ((set_vec2_fn)PLT_SET_LOCAL_SCALE)(slots[i], &osc);
    }
    if (slots[6]) ((set_disp_fn)PLT_SET_DISP_STATE)(slots[6], 0);
    s->geom_saved = 0u;
}

__attribute__((section(".rodata.param_names"), used, aligned(4)))
static const char PARAM_NAMES[3][7][16] = {
    { "對比度", "陰影暗部", "飽和度", "高光層次", "色溫冷暖", "色調微調", "套用強度" },
    { "对比度", "阴影暗部", "饱和度", "高光层次", "色温冷暖", "色调微调", "套用强度" },
    { "Contrast", "Shadows", "Saturation", "Highlights", "Warmth", "Tint", "Strength" },
};

static const char *param_label_text(int adj, int lang) {
    int li = (lang >= 0 && lang < 3) ? lang : 2;
    int ai = (adj >= 1 && adj <= 7) ? (adj - 1) : 6;
    return PARAM_NAMES[li][ai];
}

static void refresh_lut_ui(void *view, volatile struct live_state *s, int update_dim) {
    int lang = get_ui_lang(s);
    uint32_t idx = current_preset_idx(s);
    const char *disp = preset_display_name(s, idx, lang);

    /* Top white screen header: "自定義 LUT" / "自定义 LUT" / "Custom LUT" */
    void *hdr = get_label(view, WID_TITLE_LBL);
    if (hdr) {
        set_label_utf8(hdr, lang == LANG_ZH_TW ? "自定義 LUT" : (lang == LANG_ZH_CN ? "自定义 LUT" : "Custom LUT"));
        ((set_disp_fn)PLT_SET_DISP_STATE)(hdr, 1);
    }

    /* Orange preset name directly below header */
    void *lbl1 = get_label(view, WID_NAME_LBL);
    if (lbl1) {
        set_label_utf8(lbl1, disp);
        ((set_disp_fn)PLT_SET_DISP_STATE)(lbl1, 1);
    }

    /* Lay out all 7 bottom adjustment slots side-by-side */
    apply_7slot_layout(view, s);

    void *slots[7];
    get_slot_widgets(view, slots);
    int vals[6] = {
        (int)s->contrast,
        (int)s->shadows,
        (int)s->sat,
        (int)s->highlights,
        (int)s->warmth,
        (int)s->tint,
    };
    int adj = (int)s->adj_slot;

    /* Sync stock [view+0x15c] so belt-dim helper & event router know whether we're on belt (0) or adj (1) */
    *(volatile int *)((uint8_t *)view + 0x15cu) = (adj > 0) ? 1 : 0;

    for (int i = 0; i < 6; i++) {
        if (!slots[i]) continue;
        ((btn_set_val_fn)FN_BTN_SET_VALUE)(slots[i], vals[i]);
        ((set_disp_fn)PLT_SET_DISP_STATE)(slots[i], 1);
        ((btn_set_focus_fn)FN_BTN_SET_FOCUS)(slots[i], (adj == i + 1) ? 1 : 0);
    }

    /* Slot 7: Strength percentage label ("100%" / "75%" / "50%" / "25%", bracketed when focused) */
    if (slots[6]) {
        static const char STR_TXT[4][8] = { "100%", "75%", "50%", "25%" };
        static const char STR_SEL[4][12] = { "[100%]", "[75%]", "[50%]", "[25%]" };
        uint8_t st = (s->strength < 4u) ? s->strength : 0u;
        set_label_utf8(slots[6], (adj == 7) ? STR_SEL[st] : STR_TXT[st]);
        ((set_disp_fn)PLT_SET_DISP_STATE)(slots[6], 1);
    }

    /* Orange parameter description label directly above the 7-slot bar */
    void *plbl = get_label(view, WID_PARAM_LBL);
    if (plbl) {
        if (adj >= 1 && adj <= 7) {
            set_label_utf8(plbl, param_label_text(adj, lang));
            ((set_disp_fn)PLT_SET_DISP_STATE)(plbl, 1);
        } else {
            ((set_disp_fn)PLT_SET_DISP_STATE)(plbl, 0);
        }
    }

    if (update_dim) {
        ((update_dim_fn)FN_UPDATE_BELT_DIM)(view);
    }
}

/* ---------------- 5 Native ViewCreativeStyle Hooks ---------------- */

__attribute__((section(".text.arri_life"), used))
int live_cs_boot_enable(void *view) {
    volatile struct live_state *s = LS;
    if (view && s->magic == LIVE_MAGIC && s->active) {
        /* Bypass Sony's Creative Style inhibition gate (Picture Profile / Picture Effect /
         * RAW / iAuto / SCN) so the LUT picker ALWAYS opens on real cameras, while still
         * unconditionally initializing [view+0x140] (WrapperCreativeStyle) just like stock
         * 0x5cf324..0x5cf332 (ViewCreativeStyle::ctor leaves [view+0x140] uninitialized!). */
        void *w = ((op_new_fn)PLT_OP_NEW)(8u);
        if (w) ((ctor_fn)FN_WRAPPER_CS_CTOR)(w);
        *(void **)((uint8_t *)view + 0x140u) = w;
        persist_trace("boot_ok", (uint32_t)(uintptr_t)w, 0);
        return 1;
    }
    return live_orig_cs_boot_enable(view);
}

/* Sony ViewCreativeStyle 19-slot belt maps Box 1..6 (rows 13..18: "1 Std.".."6 B/W")
 * to expanded MenuID ranges 19..31, 32..44, 45..57, 58..70, 71..83, 84..96 (13 styles/box).
 * Map both directions cleanly so all 19 slots (Stock + 10 films + up to 8 SD LUTs) work 1:1! */
static int menu_id_to_belt_slot(int mid) {
    if (mid >= 0 && mid <= 18) return mid;
    if (mid >= 19 && mid <= 31) return 13; /* Box 1 (1 Std.)  */
    if (mid >= 32 && mid <= 44) return 14; /* Box 2 (2 Vivid) */
    if (mid >= 45 && mid <= 57) return 15; /* Box 3 (3 Ntrl)  */
    if (mid >= 58 && mid <= 70) return 16; /* Box 4 (4 Port.) */
    if (mid >= 71 && mid <= 83) return 17; /* Box 5 (5 Land.) */
    if (mid >= 84 && mid <= 96) return 18; /* Box 6 (6 B/W)   */
    return -1;
}

static int belt_slot_to_menu_id(uint32_t slot) {
    if (slot <= 12u) return (int)slot;
    if (slot <= 18u) return (int)(19u + (slot - 13u) * 13u);
    return 0;
}

__attribute__((section(".text.arri_life"), used))
int live_style_to_menu_id(void *view, int style, int box) {
    volatile struct live_state *s = LS;
    if (s->magic == LIVE_MAGIC && s->active) {
        uint32_t cur = (s->cursor < s->pack_len) ? s->cursor : 0u;
        if (view && cur >= 13u && cur <= 18u) {
            void *util = *(void *volatile *)((uint8_t *)view + 0x148u);
            if (util) ((set_disp_fn)PLT_SET_CURSOR)(util, (int)cur);
        }
        return belt_slot_to_menu_id(cur);
    }
    return live_orig_style_to_menu_id(view, style, box);
}

__attribute__((section(".text.arri_life"), used))
void live_cs_open(void *view, int arg) {
    live_orig_cs_open(view, arg);
    volatile struct live_state *s = LS;
    if (view && s->magic == LIVE_MAGIC && s->active) {
        s->adj_slot = 0u;
        s->geom_saved = 0u;
        *(volatile int *)((uint8_t *)view + 0x15cu) = 0;
        refresh_lut_ui(view, s, 1);
        log_line("cs_open", (current_preset_idx(s) << 16) | (uint32_t)s->isp_ok);
        persist_trace("cs_open", (current_preset_idx(s) << 16) | (uint32_t)s->isp_ok, 0);
    }
}

__attribute__((section(".text.arri_life"), used))
void live_cs_exit(void *view) {
    volatile struct live_state *s = LS;
    if (view && s->magic == LIVE_MAGIC && s->active) {
        restore_7slot_layout(view, s);
        if (s->cancelled) {
            s->cursor     = s->orig_cursor;
            s->contrast   = s->orig_contrast;
            s->shadows    = s->orig_shadows;
            s->sat        = s->orig_sat;
            s->highlights = s->orig_highlights;
            s->warmth     = s->orig_warmth;
            s->tint       = s->orig_tint;
            s->strength   = s->orig_strength;
            uint32_t p = __atomic_load_n(&s->pending_seq, __ATOMIC_ACQUIRE);
            apply_preset(s);
            __atomic_store_n(&s->applied_seq, p, __ATOMIC_RELEASE);
            log_line("cancel_restore", current_preset_idx(s));
        } else if (!s->confirmed) {
            /* Exited via Shutter half-press / mode dial without pressing MENU:
             * auto-confirm & lock in the previewed LUT so captured photos ALWAYS match preview! */
            s->confirmed = 1u;
            ensure_isp_worker(s);
            uint32_t p = __atomic_load_n(&s->pending_seq, __ATOMIC_ACQUIRE);
            apply_preset(s);
            __atomic_store_n(&s->applied_seq, p, __ATOMIC_RELEASE);
            save_persist_recipe(s);
            log_line("shutter_lock", current_preset_idx(s));
            persist_trace("shutter_lock", current_preset_idx(s), 0);
        }
        s->adj_slot = 0u;
        s->active = 0u;
        log_line("cs_exit", current_preset_idx(s));
    }
    live_orig_cs_exit(view);
}

static int8_t clamp_p3(int v) {
    if (v < -3) return -3;
    if (v > 3) return 3;
    return (int8_t)v;
}

__attribute__((section(".text.arri_life"), used))
void live_cs_action(void *view, int action_id) {
    volatile struct live_state *s = LS;
    if (!view || s->magic != LIVE_MAGIC || !s->active) {
        live_orig_cs_action(view, action_id);
        return;
    }

    if (action_id == 0) {
        live_orig_cs_action(view, 0);
        void *util = *(void *volatile *)((uint8_t *)view + 0x148u);
        for (int i = 0; i < 19; i++) {
            int vis = ((uint32_t)i < s->pack_len) ? 1 : 0;
            ((set_item_vis_fn)FN_SET_ITEM_VIS)(view, i, vis);
            if (util && vis) ((set_grey_fn)PLT_SET_GREYOUT)(util, i, 0);
        }
        return;
    }

    if (action_id == 16) {
        void *util = *(void *volatile *)((uint8_t *)view + 0x148u);
        void *belt = *(void *volatile *)((uint8_t *)view + 0x14cu);
        if (util && belt) {
            ((update_belt_fn)PLT_UPDATE_BELT)(util, belt, 1, 0);
            int mid = ((get_menu_id_fn)PLT_GET_MENU_ID)(util);
            int slot = menu_id_to_belt_slot(mid);
            if (slot >= 0 && (uint32_t)slot < s->pack_len) {
                if ((uint32_t)slot != s->cursor) {
                    s->cursor = (uint32_t)slot;
                    /* Selecting "原廠關閉" (slot 0) cleanly zeroes all 7 tweaks so Stock is always 100% pure! */
                    if (current_preset_idx(s) == 0u) {
                        s->contrast = 0; s->shadows = 0; s->sat = 0;
                        s->highlights = 0; s->warmth = 0; s->tint = 0;
                        s->strength = 0u;
                    }
                    ensure_isp_worker(s);
                    if (s->worker_started) {
                        __atomic_add_fetch(&s->pending_seq, 1u, __ATOMIC_SEQ_CST);
                    } else {
                        apply_preset(s);
                    }
                    log_line("preset", current_preset_idx(s));
                }
            }
            refresh_lut_ui(view, s, 0);
        }
        return;
    }

    if (action_id == 5) {
        /* Right: move across 0 (belt) -> 1..7 (all 7 adjustment slots) */
        uint8_t prev = s->adj_slot;
        if (s->adj_slot < 7u) s->adj_slot++;
        refresh_lut_ui(view, s, (prev == 0u && s->adj_slot > 0u) ? 1 : 0);
        return;
    }

    if (action_id == 6) {
        /* Left: move back 7..1 -> 0 (belt) */
        uint8_t prev = s->adj_slot;
        if (s->adj_slot > 0u) s->adj_slot--;
        refresh_lut_ui(view, s, (prev > 0u && s->adj_slot == 0u) ? 1 : 0);
        return;
    }

    if (action_id == 7 || action_id == 11 || action_id == 8 || action_id == 12) {
        /* Up/Dial+ (7,11) or Down/Dial- (8,12) while focused on slots 1..7 */
        int a = (int)s->adj_slot;
        int inc = (action_id == 7 || action_id == 11) ? 1 : -1;
        if (a == 1)      s->contrast   = clamp_p3((int)s->contrast + inc);
        else if (a == 2) s->shadows    = clamp_p3((int)s->shadows + inc);
        else if (a == 3) s->sat        = clamp_p3((int)s->sat + inc);
        else if (a == 4) s->highlights = clamp_p3((int)s->highlights + inc);
        else if (a == 5) s->warmth     = clamp_p3((int)s->warmth + inc);
        else if (a == 6) s->tint       = clamp_p3((int)s->tint + inc);
        else if (a == 7) {
            int v = (int)s->strength - inc; /* Up increases strength: 3(25%)->2(50%)->1(75%)->0(100%) */
            if (v < 0) v = 0;
            if (v > 3) v = 3;
            s->strength = (uint8_t)v;
        }
        if (a >= 1 && a <= 7) {
            ensure_isp_worker(s);
            if (s->worker_started) {
                __atomic_add_fetch(&s->pending_seq, 1u, __ATOMIC_SEQ_CST);
            } else {
                apply_preset(s);
            }
            refresh_lut_ui(view, s, 0);
            log_line("adj7", ((uint32_t)a << 8) | (uint32_t)s->strength);
            return;
        }
    }

    if (action_id == 1) {
        /* OK / Center: confirm, persist 32-byte 7-slot recipe, sync ISP write & keepalive, & close */
        s->confirmed = 1u;
        ensure_isp_worker(s);
        uint32_t p = __atomic_load_n(&s->pending_seq, __ATOMIC_ACQUIRE);
        apply_preset(s);
        __atomic_store_n(&s->applied_seq, p, __ATOMIC_RELEASE);
        save_persist_recipe(s);
        uint32_t idx = current_preset_idx(s);
        uint32_t ap = (idx << 24) | ((uint32_t)s->isp_profile << 16) |
                      ((uint32_t)s->isp_ok << 12) | (s->last_fc32_got & 0xfffu);
        log_line("ok_lock", idx);
        log_line("isp_apply", ap);
        log_line("isp_fc_pa", s->last_fc_pa);
        persist_trace("ok_lock", idx, 0);
        persist_trace("isp_apply", ap, 0);
        persist_trace("isp_fc_pa", s->last_fc_pa, 0);
        ((close_view_fn)PLT_CLOSE_VIEW)(view, "@V01D");
        return;
    }

    if (action_id == 13) {
        /* MENU key: explicit cancel & close ViewCreativeStyle (live_cs_exit restores orig) */
        s->cancelled = 1u;
        log_line("menu_cancel", current_preset_idx(s));
        ((close_view_fn)PLT_CLOSE_VIEW)(view, "@V01D");
        return;
    }

    /* Native belt scrolling (2=Up, 3=Down, 18/19=Dial) and key-release handlers */
    live_orig_cs_action(view, action_id);
}

/* ---------------- Tab 7 Action Entry ---------------- */
__attribute__((section(".text.arri_life"), used))
void live_life(int on) {
    (void)on;
    volatile struct live_state *s = LS;
    /* NOTE: live_life() is only called when user presses OK in Tab 7 (ViewSettingMenu),
     * so ViewCreativeStyle is not on screen. Never lock out re-open if a prior openView
     * was rejected (e.g. Picture Profile/Effect active) or exited via shutter/mode dial! */
    int first_open = (s->magic != LIVE_MAGIC);
    uint32_t prev_cur = first_open ? 1u : s->cursor;
    s->magic = 0u;
    __sync_synchronize();
    s->ui_lang = detect_ui_lang_maps();
    s->cursor = prev_cur;
    if (first_open) {
        if (load_persist_recipe(s)) {
            log_line("recipe_restored", s->cursor);
        }
    }
    load_sd_pack_cfg(s);
    scan_sd_custom_luts(s);
    if (s->cursor >= s->pack_len) s->cursor = (s->pack_len > 1u) ? 1u : 0u;
    s->orig_cursor     = s->cursor;
    s->orig_contrast   = s->contrast;
    s->orig_shadows    = s->shadows;
    s->orig_sat        = s->sat;
    s->orig_highlights = s->highlights;
    s->orig_warmth     = s->warmth;
    s->orig_tint       = s->tint;
    s->orig_strength   = s->strength;
    s->confirmed  = 0u;
    s->cancelled  = 0u;
    s->adj_slot   = 0u;
    s->geom_saved = 0u;
    __atomic_store_n(&s->poweroff_latched, 0u, __ATOMIC_RELEASE);
    s->active     = 1u;
    /* Never stay permanently latched at 0xff across opens; allow re-probing /dev/mem cleanly */
    if (s->isp_profile == 0xffu) s->isp_profile = 0u;
    persist_trace("live_enter", s->cursor, 1);
    ensure_isp_worker(s);
    apply_preset(s);
    __sync_synchronize();
    s->magic = LIVE_MAGIC;
    uint32_t meta = (current_preset_idx(s) << 16) | ((uint32_t)s->isp_profile << 8) | (uint32_t)s->isp_ok;
    log_line("live_open_cs", meta);
    log_line("isp_fc_pa", s->last_fc_pa);
    persist_trace("live_open_cs", meta, 0);
    persist_trace("isp_fc_pa", s->last_fc_pa, 0);
    ((open_view_fn)PLT_OPEN_VIEW)("@V01D", 0);
    log_line("open_sent", current_preset_idx(s));
    persist_trace("open_sent", current_preset_idx(s), 0);
}
