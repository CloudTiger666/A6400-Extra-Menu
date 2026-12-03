/* Extracted strictly read-only raw block-device exFAT (64-bit) & FAT32 SD reader for FilmSimLUT. */
#ifndef SD_RAW_READER_H
#define SD_RAW_READER_H

/* ---------------- Strictly Read-Only Raw Block-Device exFAT (64-bit) & FAT32 SD Reader ----------------
 * On Sony A6400 (Linux 3.0.27), Sony's RTOS owns SD card mounting (no Linux exFAT driver for 64-512GB SDXC).
 * We open /dev/mmca1 or /dev/mmca strictly O_RDONLY (zero writes, zero mount, zero ioctl) and parse
 * MBR/GPT + exFAT / FAT32 (+ VFAT LFN) using 64-bit _llseek to read A6400/LUT (.bin) & LUT (.bin) directly! */
static uint16_t rd16_le(const uint8_t *p) {
    return (uint16_t)((uint16_t)p[0] | ((uint16_t)p[1] << 8));
}

static uint32_t rd32_le(const uint8_t *p) {
    return (uint32_t)p[0] | ((uint32_t)p[1] << 8) | ((uint32_t)p[2] << 16) | ((uint32_t)p[3] << 24);
}

static uint64_t rd64_le(const uint8_t *p) {
    return (uint64_t)rd32_le(p) | ((uint64_t)rd32_le(p + 4) << 32);
}

static char ascii_up(char c) {
    return (c >= 'a' && c <= 'z') ? (char)(c - 32) : c;
}

static int ascii_ieq(const char *a, const char *b) {
    while (*a && *b) {
        if (ascii_up(*a) != ascii_up(*b)) return 0;
        a++; b++;
    }
    return *a == '\0' && *b == '\0';
}

static int mem_eq8(const uint8_t *a, const char *b) {
    for (int i = 0; i < 8; i++) {
        if (a[i] != (uint8_t)b[i]) return 0;
    }
    return 1;
}

static int raw_read_exact(int fd, uint64_t off, uint8_t *dst, uint32_t len) {
    /* Align all reads to 512-byte sectors so raw block devices never reject unaligned offsets/lengths. */
    uint8_t sec[512];
    uint32_t done = 0u;
    while (done < len) {
        uint64_t cur = off + done;
        uint64_t sec_base = cur & ~511ULL;
        uint32_t sec_off = (uint32_t)(cur & 511ULL);
        uint32_t rem = len - done;
        if (sec_off == 0u && rem >= 512u) {
            uint32_t chunk = rem & ~511u;
            int64_t res = 0;
            if (sc6(140 /* __NR__llseek */, fd, (long)(sec_base >> 32), (long)(sec_base & 0xffffffffu),
                    (long)&res, 0, 0) < 0) return 0;
            uint32_t got = 0u;
            while (got < chunk) {
                long r = sc3(3, fd, (long)(dst + done + got), (long)(chunk - got));
                if (r <= 0) return 0;
                got += (uint32_t)r;
            }
            done += chunk;
        } else {
            int64_t res = 0;
            if (sc6(140 /* __NR__llseek */, fd, (long)(sec_base >> 32), (long)(sec_base & 0xffffffffu),
                    (long)&res, 0, 0) < 0) return 0;
            uint32_t got = 0u;
            while (got < 512u) {
                long r = sc3(3, fd, (long)(sec + got), (long)(512u - got));
                if (r <= 0) return 0;
                got += (uint32_t)r;
            }
            uint32_t take = 512u - sec_off;
            if (take > rem) take = rem;
            for (uint32_t i = 0; i < take; i++) dst[done + i] = sec[sec_off + i];
            done += take;
        }
    }
    return 1;
}

struct exfat_ctx {
    int      fd;
    uint64_t fat_off;
    uint64_t heap_off;
    uint32_t clus_cnt;
    uint32_t clus_bytes;
    uint32_t clus_shift;
    uint32_t root_clus;
};

static uint32_t exfat_next_clus(const struct exfat_ctx *ex, uint32_t cur, int no_fat) {
    if (no_fat) {
        uint32_t nxt = cur + 1u;
        return (nxt >= 2u && nxt < ex->clus_cnt + 2u) ? nxt : 0u;
    }
    uint8_t b4[4];
    if (!raw_read_exact(ex->fd, ex->fat_off + (uint64_t)cur * 4ULL, b4, 4u)) return 0u;
    uint32_t nxt = rd32_le(b4);
    return (nxt >= 2u && nxt < ex->clus_cnt + 2u) ? nxt : 0u;
}

static int exfat_read_flut(volatile struct live_state *s, const struct exfat_ctx *ex,
                           uint32_t first_cl, int no_fat) {
    if (s->custom_cnt >= MAX_CUSTOM_LUTS) return 0;
    if (first_cl < 2u || first_cl >= ex->clus_cnt + 2u) return 0;
    uint8_t *raw = (uint8_t *)(uintptr_t)&s->custom[s->custom_cnt];
    uint32_t got = 0u;
    uint32_t cl = first_cl;
    for (uint32_t guard = 0; guard < 8u && got < sizeof(struct custom_lut_file) && cl >= 2u; guard++) {
        uint32_t take = sizeof(struct custom_lut_file) - got;
        if (take > ex->clus_bytes) take = ex->clus_bytes;
        uint64_t off = ex->heap_off + ((uint64_t)(cl - 2u) << ex->clus_shift);
        if (!raw_read_exact(ex->fd, off, raw + got, take)) return 0;
        got += take;
        if (got < sizeof(struct custom_lut_file)) cl = exfat_next_clus(ex, cl, no_fat);
    }
    if (got != sizeof(struct custom_lut_file)) return 0;
    return try_commit_custom_lut(s);
}

/* Walk an exFAT directory: if target_dir != 0, find subdirectory; else load all 1888B *.bin FLUTs. */
static int exfat_walk_dir(volatile struct live_state *s, const struct exfat_ctx *ex,
                          uint32_t start_cl, int start_nofat, const char *target_dir,
                          uint32_t *out_cl, int *out_nofat) {
    uint8_t *io = (uint8_t *)(uintptr_t)s->sd_io_buf;
    uint32_t cl = start_cl;
    uint32_t rem_sec = 0u, first_cl = 0u;
    uint64_t data_len = 0u;
    int is_dir = 0, no_fat = 0, seen_c0 = 0;
    char fname[64];
    uint32_t nlen = 0u;
    int loaded = 0;

    for (uint32_t ci = 0; ci < 32u && cl >= 2u && cl < ex->clus_cnt + 2u; ci++) {
        uint64_t cl_off = ex->heap_off + ((uint64_t)(cl - 2u) << ex->clus_shift);
        uint32_t max_bytes = ex->clus_bytes;
        if (max_bytes > 65536u) max_bytes = 65536u;
        for (uint32_t off = 0; off < max_bytes; off += 4096u) {
            uint32_t chunk = max_bytes - off;
            if (chunk > 4096u) chunk = 4096u;
            if (!raw_read_exact(ex->fd, cl_off + off, io, chunk)) return target_dir ? 0 : loaded;
            for (uint32_t pos = 0; pos + 32u <= chunk; pos += 32u) {
                const uint8_t *e = io + pos;
                uint8_t etype = e[0];
                if (etype == 0x00u) return target_dir ? 0 : loaded;
                if (etype == 0x85u) {
                    rem_sec = e[1];
                    is_dir = (rd16_le(e + 4) & 0x10u) != 0u;
                    seen_c0 = 0;
                    nlen = 0u;
                    fname[0] = '\0';
                    continue;
                }
                if (rem_sec > 0u) {
                    rem_sec--;
                    if (etype == 0xC0u) {
                        no_fat = (e[1] & 2u) != 0u;
                        first_cl = rd32_le(e + 20);
                        data_len = rd64_le(e + 24);
                        seen_c0 = 1;
                    } else if (etype == 0xC1u) {
                        for (uint32_t j = 0; j < 15u && nlen < 63u; j++) {
                            uint16_t ch = rd16_le(e + 2u + j * 2u);
                            if (ch == 0u) break;
                            fname[nlen++] = (ch < 128u) ? (char)ch : '?';
                        }
                        fname[nlen] = '\0';
                    }
                    if (rem_sec == 0u && seen_c0) {
                        seen_c0 = 0;
                        if (target_dir) {
                            if (is_dir && ascii_ieq(fname, target_dir)) {
                                *out_cl = first_cl;
                                *out_nofat = no_fat;
                                return 1;
                            }
                        } else {
                            if (!is_dir && data_len == (uint64_t)sizeof(struct custom_lut_file) &&
                                ends_with_bin(fname)) {
                                if (exfat_read_flut(s, ex, first_cl, no_fat)) loaded++;
                                if (s->custom_cnt >= MAX_CUSTOM_LUTS) return loaded;
                            }
                        }
                    }
                }
            }
        }
        cl = exfat_next_clus(ex, cl, start_nofat);
    }
    return target_dir ? 0 : loaded;
}

static int scan_exfat_part(volatile struct live_state *s, int fd, uint64_t part_off, const uint8_t *vbr) {
    uint8_t sec_sh = vbr[108], spc_sh = vbr[109];
    if (sec_sh < 9u || sec_sh > 12u || (uint32_t)sec_sh + spc_sh > 25u) return 0;
    struct exfat_ctx ex;
    ex.fd = fd;
    ex.clus_shift = (uint32_t)sec_sh + (uint32_t)spc_sh;
    ex.clus_bytes = 1u << ex.clus_shift;
    ex.fat_off  = part_off + ((uint64_t)rd32_le(vbr + 80) << sec_sh);
    ex.heap_off = part_off + ((uint64_t)rd32_le(vbr + 88) << sec_sh);
    ex.clus_cnt = rd32_le(vbr + 92);
    ex.root_clus = rd32_le(vbr + 96);
    if (ex.root_clus < 2u || ex.clus_cnt == 0u) return 0;

    int found = 0;
    uint32_t d1_cl = 0u, d2_cl = 0u;
    int d1_nf = 0, d2_nf = 0;
    if (exfat_walk_dir(s, &ex, ex.root_clus, 0, "A6400", &d1_cl, &d1_nf)) {
        if (exfat_walk_dir(s, &ex, d1_cl, d1_nf, "LUT", &d2_cl, &d2_nf)) {
            found += exfat_walk_dir(s, &ex, d2_cl, d2_nf, 0, 0, 0);
        }
    }
    if (s->custom_cnt < MAX_CUSTOM_LUTS &&
        exfat_walk_dir(s, &ex, ex.root_clus, 0, "LUT", &d1_cl, &d1_nf)) {
        found += exfat_walk_dir(s, &ex, d1_cl, d1_nf, 0, 0, 0);
    }
    if (found > 0) {
        log_line("sd_exfat", (uint32_t)found);
        persist_trace("sd_exfat", (uint32_t)found, 0);
    }
    return found;
}

struct fat32_ctx {
    int      fd;
    uint64_t fat_off;
    uint64_t data_off;
    uint32_t clus_bytes;
    uint32_t root_clus;
};

static uint32_t fat32_next_clus(const struct fat32_ctx *f, uint32_t cur) {
    uint8_t b4[4];
    if (!raw_read_exact(f->fd, f->fat_off + (uint64_t)cur * 4ULL, b4, 4u)) return 0u;
    uint32_t nxt = rd32_le(b4) & 0x0fffffffu;
    return (nxt >= 2u && nxt < 0x0ffffff8u) ? nxt : 0u;
}

static int fat32_read_flut(volatile struct live_state *s, const struct fat32_ctx *f, uint32_t first_cl) {
    if (s->custom_cnt >= MAX_CUSTOM_LUTS || first_cl < 2u) return 0;
    uint8_t *raw = (uint8_t *)(uintptr_t)&s->custom[s->custom_cnt];
    uint32_t got = 0u, cl = first_cl;
    for (uint32_t guard = 0; guard < 8u && got < sizeof(struct custom_lut_file) && cl >= 2u; guard++) {
        uint32_t take = sizeof(struct custom_lut_file) - got;
        if (take > f->clus_bytes) take = f->clus_bytes;
        uint64_t off = f->data_off + (uint64_t)(cl - 2u) * (uint64_t)f->clus_bytes;
        if (!raw_read_exact(f->fd, off, raw + got, take)) return 0;
        got += take;
        if (got < sizeof(struct custom_lut_file)) cl = fat32_next_clus(f, cl);
    }
    if (got != sizeof(struct custom_lut_file)) return 0;
    return try_commit_custom_lut(s);
}

static void fat32_extract_lfn(const uint8_t *e, char *out13) {
    uint8_t offs[13] = {1, 3, 5, 7, 9, 14, 16, 18, 20, 22, 24, 28, 30};
    for (int i = 0; i < 13; i++) {
        uint16_t ch = rd16_le(e + offs[i]);
        if (ch == 0x0000u || ch == 0xffffu) {
            out13[i] = '\0';
        } else {
            out13[i] = (ch < 128u) ? (char)ch : '?';
        }
    }
}

static void fat32_build_83(const uint8_t *e, char *out) {
    int k = 0;
    int last_n = 7;
    while (last_n >= 0 && e[last_n] == ' ') last_n--;
    for (int i = 0; i <= last_n; i++) out[k++] = (char)e[i];
    int last_e = 10;
    while (last_e >= 8 && e[last_e] == ' ') last_e--;
    if (last_e >= 8) {
        out[k++] = '.';
        for (int i = 8; i <= last_e; i++) out[k++] = (char)e[i];
    }
    out[k] = '\0';
}

static int fat32_walk_dir(volatile struct live_state *s, const struct fat32_ctx *f,
                          uint32_t start_cl, const char *target_dir, uint32_t *out_cl) {
    uint8_t *io = (uint8_t *)(uintptr_t)s->sd_io_buf;
    uint32_t cl = start_cl;
    char lfn[66];
    int lfn_valid = 0;
    int loaded = 0;

    for (uint32_t ci = 0; ci < 32u && cl >= 2u; ci++) {
        uint64_t cl_off = f->data_off + (uint64_t)(cl - 2u) * (uint64_t)f->clus_bytes;
        uint32_t max_bytes = f->clus_bytes;
        if (max_bytes > 65536u) max_bytes = 65536u;
        for (uint32_t off = 0; off < max_bytes; off += 4096u) {
            uint32_t chunk = max_bytes - off;
            if (chunk > 4096u) chunk = 4096u;
            if (!raw_read_exact(f->fd, cl_off + off, io, chunk)) return target_dir ? 0 : loaded;
            for (uint32_t pos = 0; pos + 32u <= chunk; pos += 32u) {
                const uint8_t *e = io + pos;
                if (e[0] == 0x00u) return target_dir ? 0 : loaded;
                if (e[0] == 0xe5u) { lfn_valid = 0; continue; }
                uint8_t attr = e[11];
                if (attr == 0x0fu) {
                    uint8_t ord = e[0] & 0x1fu;
                    if (e[0] & 0x40u) {
                        for (int z = 0; z < 66; z++) lfn[z] = '\0';
                        lfn_valid = 1;
                    }
                    if (lfn_valid && ord >= 1u && ord <= 5u) {
                        fat32_extract_lfn(e, lfn + (ord - 1u) * 13u);
                    }
                    continue;
                }
                if (attr & 0x08u) { lfn_valid = 0; continue; } /* volume label */
                char sname[16];
                fat32_build_83(e, sname);
                const char *nm = (lfn_valid && lfn[0]) ? lfn : sname;
                lfn_valid = 0;
                int is_dir = (attr & 0x10u) != 0u;
                uint32_t first_cl = ((uint32_t)rd16_le(e + 20) << 16) | rd16_le(e + 26);
                uint32_t fsize = rd32_le(e + 28);
                if (target_dir) {
                    if (is_dir && (ascii_ieq(nm, target_dir) || ascii_ieq(sname, target_dir))) {
                        *out_cl = first_cl;
                        return 1;
                    }
                } else {
                    if (!is_dir && fsize == sizeof(struct custom_lut_file) &&
                        (ends_with_bin(nm) || ends_with_bin(sname))) {
                        if (fat32_read_flut(s, f, first_cl)) loaded++;
                        if (s->custom_cnt >= MAX_CUSTOM_LUTS) return loaded;
                    }
                }
            }
        }
        cl = fat32_next_clus(f, cl);
    }
    return target_dir ? 0 : loaded;
}

static int scan_fat32_part(volatile struct live_state *s, int fd, uint64_t part_off, const uint8_t *vbr) {
    uint16_t bps = rd16_le(vbr + 11);
    uint8_t spc = vbr[13];
    uint16_t rsvd = rd16_le(vbr + 14);
    uint8_t nfats = vbr[16];
    uint16_t fatsz16 = rd16_le(vbr + 22);
    uint32_t fatsz32 = rd32_le(vbr + 36);
    uint32_t root_clus = rd32_le(vbr + 44);
    if ((bps != 512u && bps != 1024u && bps != 2048u && bps != 4096u) ||
        spc == 0u || spc > 128u || nfats == 0u || nfats > 4u ||
        fatsz16 != 0u || fatsz32 == 0u || root_clus < 2u) return 0;

    struct fat32_ctx f;
    f.fd = fd;
    f.fat_off = part_off + (uint64_t)rsvd * (uint64_t)bps;
    f.data_off = f.fat_off + (uint64_t)nfats * (uint64_t)fatsz32 * (uint64_t)bps;
    f.clus_bytes = (uint32_t)bps * (uint32_t)spc;
    f.root_clus = root_clus;

    int found = 0;
    uint32_t d1 = 0u, d2 = 0u;
    if (fat32_walk_dir(s, &f, f.root_clus, "A6400", &d1)) {
        if (fat32_walk_dir(s, &f, d1, "LUT", &d2)) {
            found += fat32_walk_dir(s, &f, d2, 0, 0);
        }
    }
    if (s->custom_cnt < MAX_CUSTOM_LUTS && fat32_walk_dir(s, &f, f.root_clus, "LUT", &d1)) {
        found += fat32_walk_dir(s, &f, d1, 0, 0);
    }
    if (found > 0) {
        log_line("sd_fat32", (uint32_t)found);
        persist_trace("sd_fat32", (uint32_t)found, 0);
    }
    return found;
}

static int probe_raw_partition(volatile struct live_state *s, int fd, uint64_t part_off) {
    uint8_t vbr[512];
    if (!raw_read_exact(fd, part_off, vbr, 512u)) return 0;
    if (mem_eq8(vbr + 3, "EXFAT   ")) {
        return scan_exfat_part(s, fd, part_off, vbr);
    }
    if (mem_eq8(vbr + 82, "FAT32   ") ||
        (vbr[510] == 0x55u && vbr[511] == 0xaau && rd16_le(vbr + 22) == 0u && rd32_le(vbr + 36) != 0u)) {
        return scan_fat32_part(s, fd, part_off, vbr);
    }
    return 0;
}

static void scan_raw_sd_dev(volatile struct live_state *s, const char *dev) {
    if (s->custom_cnt >= MAX_CUSTOM_LUTS) return;
    int fd = (int)sc3(5, (long)dev, 0 /* strictly O_RDONLY */, 0);
    if (fd < 0) return;
    uint8_t lba0[512];
    if (!raw_read_exact(fd, 0ULL, lba0, 512u)) { sc3(6, fd, 0, 0); return; }

    /* Case 1: Device node IS a partition VBR directly (e.g. /dev/mmca1 or superfloppy) */
    if (mem_eq8(lba0 + 3, "EXFAT   ")) {
        scan_exfat_part(s, fd, 0ULL, lba0);
        sc3(6, fd, 0, 0);
        return;
    }
    if (mem_eq8(lba0 + 82, "FAT32   ")) {
        scan_fat32_part(s, fd, 0ULL, lba0);
        sc3(6, fd, 0, 0);
        return;
    }

    /* Case 2: Whole-disk MBR or GPT partition table (e.g. /dev/mmca, /dev/mmcblk0) */
    if (lba0[510] == 0x55u && lba0[511] == 0xaau) {
        int has_gpt = 0;
        for (int p = 0; p < 4; p++) {
            if (lba0[446 + p * 16 + 4] == 0xeeu) { has_gpt = 1; break; }
        }
        if (has_gpt) {
            uint8_t gpt[512];
            if (raw_read_exact(fd, 512ULL, gpt, 512u) && mem_eq8(gpt, "EFI PART")) {
                uint64_t ent_lba = rd64_le(gpt + 72);
                uint32_t n_ent = rd32_le(gpt + 80);
                uint32_t ent_sz = rd32_le(gpt + 84);
                if (n_ent > 8u) n_ent = 8u;
                if (ent_sz >= 128u && ent_sz <= 512u) {
                    for (uint32_t i = 0; i < n_ent && s->custom_cnt < MAX_CUSTOM_LUTS; i++) {
                        uint8_t pe[128];
                        if (!raw_read_exact(fd, ent_lba * 512ULL + (uint64_t)i * ent_sz, pe, 128u)) break;
                        uint64_t first_lba = rd64_le(pe + 32);
                        if (first_lba > 0ULL) probe_raw_partition(s, fd, first_lba * 512ULL);
                    }
                }
            }
        } else {
            for (int p = 0; p < 4 && s->custom_cnt < MAX_CUSTOM_LUTS; p++) {
                const uint8_t *pe = lba0 + 446 + p * 16;
                uint8_t ptype = pe[4];
                uint32_t lba = rd32_le(pe + 8);
                if (ptype != 0u && lba > 0u) {
                    probe_raw_partition(s, fd, (uint64_t)lba * 512ULL);
                }
            }
        }
    }
    sc3(6, fd, 0, 0);
}

static void scan_sd_custom_luts(volatile struct live_state *s) {
    s->custom_cnt = 0u;
    /* 1. Fast path: mounted VFS dirs (FAT32 / tmpfs staging) */
    const char *dirs =
        "/mnt/mmca1/A6400/LUT\0"
        "/media/mmca1/A6400/LUT\0"
        "/mnt/mmca1/LUT\0"
        "/media/mmca1/LUT\0"
        "/tmp_bt/mods/custom_lut\0"
        "/tmp_bt/mods\0";
    for (const char *d = dirs; *d && s->custom_cnt < MAX_CUSTOM_LUTS; ) {
        scan_custom_dir(s, d);
        while (*d) d++;
        d++;
    }
    /* 2. Mountless strictly read-only raw block-device exFAT (64-bit) & FAT32 SD reader! */
    const char *devs =
        "/dev/mmca1\0"
        "/dev/mmca\0"
        "/dev/mmcblk0p1\0"
        "/dev/mmcblk0\0"
        "/tmp_bt/sd_test.img\0";
    for (const char *dev = devs; *dev && s->custom_cnt < MAX_CUSTOM_LUTS; ) {
        scan_raw_sd_dev(s, dev);
        while (*dev) dev++;
        dev++;
    }
    for (uint32_t i = 0; i < s->custom_cnt && s->pack_len < MAX_BELT_SLOTS; i++) {
        s->pack_slots[s->pack_len++] = (uint8_t)(LIVE_N_PRESETS + i);
    }
    if (s->custom_cnt) {
        log_line("sd_luts", s->custom_cnt);
        persist_trace("sd_luts", s->custom_cnt, 0);
    }
}


#endif /* SD_RAW_READER_H */
