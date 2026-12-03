#!/usr/bin/env python3
"""Zero-dependency .cube 3D LUT -> Sony A6400 Hardware ISP FLUT (.bin) Converter (V5.1).

Converts any standard Adobe/Resolve .cube 3D LUT (17^3 / 33^3 / 65^3) — or an entire
folder of .cube files — into 1,888-byte FNV-1a-verified FLUT v1 .bin files using a
full 3-stage BIONZ X hardware ISP decomposition:
  1. Monotone 96-knot EC / FC tone curves (highlight roll-off, shadow toe, contrast)
  2. Row-sum-preserving Q10 3x3 color matrices (A0 / A1 / B2)
  3. Full 5x9x9 YCbCr RefAdr[0] 3D residual LUT (405 dY + 405 dCb + 405 dCr, [-63..+63])

Usage:
    python3 cube2a6400.py MyFilm.cube [output.bin] [--name "MyFilm"]
    python3 cube2a6400.py <folder_with_cubes> [out_dir]
    python3 cube2a6400.py --demo-pack <out_dir>

Copy the resulting .bin file(s) to your camera SD card (FAT32 OR 64GB-512GB exFAT!) under:
    /A6400/LUT/   (or /LUT/) — up to 8 custom .bin LUTs auto-loaded into native ViewCreativeStyle!
"""
import argparse
import math
import struct
import sys
from pathlib import Path

EC_GAMMA_STOCK = [
    0x980,0x1100,0x1780,0x1d00,0x2200,0x2680,0x2a80,0x2e00,0x3140,0x3480,0x3740,0x3a00,
    0x3c80,0x3ec0,0x4100,0x4340,0x4540,0x4700,0x4900,0x4ac0,0x4c80,0x4e00,0x4f80,0x5100,
    0x5280,0x5400,0x5540,0x5680,0x57c0,0x5900,0x5a40,0x5b80,0x5dc0,0x5fc0,0x61c0,0x63c0,
    0x6580,0x6740,0x6900,0x6ac0,0x6c40,0x6dc0,0x6f40,0x7080,0x7200,0x7340,0x7480,0x75c0,
    0x7a40,0x7e80,0x8240,0x8580,0x88c0,0x8bc0,0x8e80,0x9100,0x95c0,0x9a00,0x9dc0,0xa140,
    0xa480,0xa780,0xaa40,0xad00,0xb1c0,0xb600,0xba00,0xbd80,0xc0c0,0xc3c0,0xc680,0xc940,
    0xcbc0,0xce00,0xd040,0xd240,0xd440,0xd640,0xd800,0xd9c0,0xdb80,0xdd00,0xde80,0xe000,
    0xe180,0xe300,0xe440,0xe580,0xe580,0xe580,0xe580,0xe580,0xe580,0xe580,0xe580,0xe580,
]

FC_GAMMA_STOCK = [
    9,24,40,57,73,90,107,124,139,153,168,183,195,208,222,235,246,258,268,279,290,302,314,326,
    336,346,357,368,380,389,398,407,422,441,458,473,485,499,513,525,537,549,561,572,583,593,
    604,615,630,649,667,683,699,713,727,740,752,764,774,784,793,801,809,817,829,843,857,870,
    882,893,902,910,918,925,932,938,945,950,955,959,966,977,985,993,1000,1006,1013,1019,
    1023,1023,1023,1023,1023,1023,1023,1023,
]

COLOR_A0_STOCK = [1241, -205, -12, 62, 1116, -154, 30, -251, 1245]
COLOR_A1_STOCK = [1161, -205,  68, 43, 1134, -153, 16, -236, 1243]
COLOR_B2_STOCK = [1024,  -88,  88, 51, 1024,  -51, 48, -289, 1264]

FLUT_MAGIC = 0x54554C46  # "FLUT"
FLUT_FLAG_REFADR = 1


def clamp(v, lo, hi):
    return lo if v < lo else (hi if v > hi else v)


def fnv1a_32(data: bytes) -> int:
    h = 2166136261
    for b in data:
        h ^= b
        h = (h * 16777619) & 0xFFFFFFFF
    return h


def solve_3x3(A, b):
    M = [A[i][:] + [b[i]] for i in range(3)]
    for col in range(3):
        piv = max(range(col, 3), key=lambda r: abs(M[r][col]))
        M[col], M[piv] = M[piv], M[col]
        d = M[col][col]
        if abs(d) < 1e-12:
            return [1.0 if i == col else 0.0 for i in range(3)]
        for r in range(col + 1, 3):
            f = M[r][col] / d
            for k in range(col, 4):
                M[r][k] -= f * M[col][k]
    x = [0.0, 0.0, 0.0]
    for r in range(2, -1, -1):
        s = M[r][3] - sum(M[r][k] * x[k] for k in range(r + 1, 3))
        x[r] = s / M[r][r]
    return x


def compose_stock_matrix_q10(M_rel, stock_q10):
    """Compose relative 3x3 matrix onto Sony stock Q10 matrix, preserving true R/G/B color cast."""
    out = []
    for r in range(3):
        for c in range(3):
            val = sum(M_rel[r][k] * stock_q10[k * 3 + c] for k in range(3))
            out.append(clamp(int(round(val)), -2048, 3072))
    return out


def rgb_to_ycc255(r: float, g: float, b: float):
    """BT.601 full-range YCbCr matching Sony CC: 3D LUT grid (Y in 0..255, Cb/Cr in -128..+128)."""
    R, G, B = r * 255.0, g * 255.0, b * 255.0
    Y = 0.299 * R + 0.587 * G + 0.114 * B
    Cb = -0.168736 * R - 0.331264 * G + 0.500000 * B
    Cr = 0.500000 * R - 0.418688 * G - 0.081312 * B
    return Y, Cb, Cr


def ycc255_to_rgb(Y: float, Cb: float, Cr: float):
    R = (Y + 1.402000 * Cr) / 255.0
    G = (Y - 0.344136 * Cb - 0.714136 * Cr) / 255.0
    B = (Y + 1.772000 * Cb) / 255.0
    return clamp(R, 0.0, 1.0), clamp(G, 0.0, 1.0), clamp(B, 0.0, 1.0)


def srgb_to_lab(r: float, g: float, b: float):
    """Pure-Python sRGB -> CIE Lab (D65) for Delta-E76 quality reporting."""
    def lin(c):
        return c / 12.92 if c <= 0.04045 else ((c + 0.055) / 1.055) ** 2.4
    rl, gl, bl = lin(clamp(r, 0.0, 1.0)), lin(clamp(g, 0.0, 1.0)), lin(clamp(b, 0.0, 1.0))
    X = (0.4124564 * rl + 0.3575761 * gl + 0.1804375 * bl) / 0.95047
    Y = (0.2126729 * rl + 0.7151522 * gl + 0.0721750 * bl) / 1.00000
    Z = (0.0193339 * rl + 0.1191920 * gl + 0.9503041 * bl) / 1.08883
    def f(t):
        return t ** (1.0 / 3.0) if t > 0.008856 else (7.787 * t + 16.0 / 116.0)
    fx, fy, fz = f(X), f(Y), f(Z)
    return (116.0 * fy - 16.0, 500.0 * (fx - fy), 200.0 * (fy - fz))


def delta_e76(rgb1, rgb2) -> float:
    l1, a1, b1 = srgb_to_lab(*rgb1)
    l2, a2, b2 = srgb_to_lab(*rgb2)
    return math.sqrt((l1 - l2) ** 2 + (a1 - a2) ** 2 + (b1 - b2) ** 2)


def eval_refadr_trilinear(dY, dCb, dCr, Y: float, Cb: float, Cr: float):
    """Evaluate 5x9x9 RefAdr YCbCr delta LUT with hardware trilinear interpolation."""
    fy = clamp(Y / 64.0, 0.0, 4.0)
    fcb = clamp((Cb + 128.0) / 32.0, 0.0, 8.0)
    fcr = clamp((Cr + 128.0) / 32.0, 0.0, 8.0)
    y0 = min(3, int(fy)); ty = fy - y0
    b0 = min(7, int(fcb)); tb = fcb - b0
    r0 = min(7, int(fcr)); tr = fcr - r0

    oy = ocb = ocr = 0.0
    for dy_i, wy in ((0, 1.0 - ty), (1, ty)):
        yy = (y0 + dy_i) * 81
        for db_i, wb in ((0, 1.0 - tb), (1, tb)):
            bb = (b0 + db_i) * 9
            wyb = wy * wb
            for dr_i, wr in ((0, 1.0 - tr), (1, tr)):
                w = wyb * wr
                idx = yy + bb + (r0 + dr_i)
                oy += w * dY[idx]
                ocb += w * dCb[idx]
                ocr += w * dCr[idx]
    return oy, ocb, ocr


def parse_cube(path: Path):
    """Parse standard Adobe .cube 3D LUT file (R fastest, then G, then B)."""
    size = 0
    title = path.stem
    dom_min = [0.0, 0.0, 0.0]
    dom_max = [1.0, 1.0, 1.0]
    entries = []
    for raw in path.read_text(encoding="utf-8", errors="ignore").splitlines():
        line = raw.strip()
        if not line or line.startswith("#"):
            continue
        up = line.upper()
        if up.startswith("TITLE"):
            t = line[5:].strip().strip('"').strip("'")
            if t:
                title = t
            continue
        if up.startswith("LUT_3D_SIZE"):
            size = int(line.split()[1])
            continue
        if up.startswith("DOMAIN_MIN"):
            dom_min = [float(x) for x in line.split()[1:4]]
            continue
        if up.startswith("DOMAIN_MAX"):
            dom_max = [float(x) for x in line.split()[1:4]]
            continue
        if up.startswith(("LUT_1D_SIZE", "LUT_1D_INPUT_RANGE", "LUT_3D_INPUT_RANGE")):
            continue
        parts = line.split()
        if len(parts) >= 3:
            try:
                entries.append((float(parts[0]), float(parts[1]), float(parts[2])))
            except ValueError:
                pass
    if size < 2 or len(entries) != size * size * size:
        raise ValueError(f"Unsupported .cube file: size={size}, entries={len(entries)}")
    return size, title, dom_min, dom_max, entries


def eval_cube_trilinear(size, dom_min, dom_max, entries, r: float, g: float, b: float):
    """Evaluate 3D .cube at normalized [0,1] RGB using trilinear interpolation."""
    rn = clamp((r - dom_min[0]) / max(1e-6, dom_max[0] - dom_min[0]), 0.0, 1.0) * (size - 1)
    gn = clamp((g - dom_min[1]) / max(1e-6, dom_max[1] - dom_min[1]), 0.0, 1.0) * (size - 1)
    bn = clamp((b - dom_min[2]) / max(1e-6, dom_max[2] - dom_min[2]), 0.0, 1.0) * (size - 1)

    r0 = min(size - 2, int(rn)); fr = rn - r0
    g0 = min(size - 2, int(gn)); fg = gn - g0
    b0 = min(size - 2, int(bn)); fb = bn - b0

    def at(ri, gi, bi):
        return entries[(bi * size + gi) * size + ri]

    c000 = at(r0, g0, b0); c100 = at(r0 + 1, g0, b0)
    c010 = at(r0, g0 + 1, b0); c110 = at(r0 + 1, g0 + 1, b0)
    c001 = at(r0, g0, b0 + 1); c101 = at(r0 + 1, g0, b0 + 1)
    c011 = at(r0, g0 + 1, b0 + 1); c111 = at(r0 + 1, g0 + 1, b0 + 1)

    out = [0.0, 0.0, 0.0]
    for ch in range(3):
        c00 = c000[ch] * (1.0 - fr) + c100[ch] * fr
        c10 = c010[ch] * (1.0 - fr) + c110[ch] * fr
        c01 = c001[ch] * (1.0 - fr) + c101[ch] * fr
        c11 = c011[ch] * (1.0 - fr) + c111[ch] * fr
        c0 = c00 * (1.0 - fg) + c10 * fg
        c1 = c01 * (1.0 - fg) + c11 * fg
        out[ch] = clamp(c0 * (1.0 - fb) + c1 * fb, 0.0, 1.0)
    return tuple(out)


def fit_eval_fn_to_flut(eval_rgb, name: str, enable_refadr: bool = True, flat_curve: bool = False):
    """Fit any normalized RGB->RGB transform onto A6400 3-stage ISP tables (EC/FC + A0/A1/B2 + 5x9x9 RefAdr).

    Returns (blob_1888_bytes, report_dict).
    """
    # ---------------- Stage 1: Monotone 96-knot EC & FC tone curve ----------------
    gray_lut = []
    for v in range(256):
        vn = v / 255.0
        ro, go, bo = eval_rgb(vn, vn, vn)
        y = clamp(0.299 * ro + 0.587 * go + 0.114 * bo, 0.0, 1.0)
        gray_lut.append(y)
    if flat_curve:
        gray_lut = [v / 255.0 for v in range(256)]
    # Enforce monotonicity for clean tone curve hardware stability
    for v in range(1, 256):
        if gray_lut[v] < gray_lut[v - 1]:
            gray_lut[v] = gray_lut[v - 1]

    def eval_gray_01(x: float) -> float:
        pos = clamp(x, 0.0, 1.0) * 255.0
        i0 = int(pos)
        i1 = min(255, i0 + 1)
        f = pos - i0
        return gray_lut[i0] * (1.0 - f) + gray_lut[i1] * f

    fc_96 = [clamp(int(round(eval_gray_01(FC_GAMMA_STOCK[i] / 1023.0) * 1023.0)), 0, 1023) for i in range(96)]
    ec_96 = [clamp(int(round(eval_gray_01((EC_GAMMA_STOCK[i] >> 6) / 1023.0) * 1023.0)), 0, 1023) << 6 for i in range(96)]
    for i in range(1, 96):
        if fc_96[i] < fc_96[i - 1]:
            fc_96[i] = fc_96[i - 1]
        if ec_96[i] < ec_96[i - 1]:
            ec_96[i] = ec_96[i - 1]

    # ---------------- Stage 2: Row-sum-preserving 3x3 relative color matrix ----------------
    grid_m = [0.12, 0.28, 0.44, 0.60, 0.76, 0.90]
    XtX = [[0.0] * 3 for _ in range(3)]
    XtY = [[0.0] * 3 for _ in range(3)]
    for r in grid_m:
        for g in grid_m:
            for b in grid_m:
                gr, gg, gb = eval_gray_01(r), eval_gray_01(g), eval_gray_01(b)
                ro, go, bo = eval_rgb(r, g, b)
                # Weight midtones & unclipped pixels higher
                w = 2.0 if (0.04 < ro < 0.96 and 0.04 < go < 0.96 and 0.04 < bo < 0.96) else 0.5
                tx = [gr, gg, gb]
                ty = [ro, go, bo]
                for i in range(3):
                    for j in range(3):
                        XtX[i][j] += w * tx[i] * tx[j]
                        XtY[i][j] += w * tx[i] * ty[j]
    # Small ridge regularization for numerical stability on monochrome / narrow-gamut LUTs
    for i in range(3):
        XtX[i][i] += 1e-4
    M = [[0.0] * 3 for _ in range(3)]
    for ch in range(3):
        row = solve_3x3(XtX, [XtY[0][ch], XtY[1][ch], XtY[2][ch]])
        rs = sum(row)
        # Preserve true per-channel R/G/B color cast & white-balance shift directly in A0/A1/B2!
        # Only guard against extreme numeric runaway while keeping overall luma gain = 1.0.
        if rs > 1.48:
            sc = 1.48 / rs
            row = [v * sc for v in row]
        elif 0.0 < rs < 0.52:
            sc = 0.52 / rs
            row = [v * sc for v in row]
        M[ch] = row
    luma_gain = 0.299 * sum(M[0]) + 0.587 * sum(M[1]) + 0.114 * sum(M[2])
    if luma_gain > 0.2 and not flat_curve:
        inv_lg = 1.0 / luma_gain
        for ch in range(3):
            M[ch] = [v * inv_lg for v in M[ch]]

    a0 = compose_stock_matrix_q10(M, COLOR_A0_STOCK)
    a1 = compose_stock_matrix_q10(M, COLOR_A1_STOCK)
    b2 = compose_stock_matrix_q10(M, COLOR_B2_STOCK)

    def stage12_rgb(r: float, g: float, b: float):
        gr, gg, gb = eval_gray_01(r), eval_gray_01(g), eval_gray_01(b)
        ro = clamp(M[0][0] * gr + M[0][1] * gg + M[0][2] * gb, 0.0, 1.0)
        go = clamp(M[1][0] * gr + M[1][1] * gg + M[1][2] * gb, 0.0, 1.0)
        bo = clamp(M[2][0] * gr + M[2][1] * gg + M[2][2] * gb, 0.0, 1.0)
        return ro, go, bo

    # ---------------- Stage 3: Full 5x9x9 YCbCr RefAdr[0] 3D LUT residual ----------------
    dY = [0] * 405
    dCb = [0] * 405
    dCr = [0] * 405
    nonzero_nodes = 0
    flags = 0

    if enable_refadr:
        # Splat in-gamut RGB residuals (13^3 = 2,197 samples) onto the 5x9x9 YCbCr lattice
        # using trilinear basis weights so out-of-gamut corners stay smoothly at 0.
        acc_w = [0.0] * 405
        acc_dy = [0.0] * 405
        acc_db = [0.0] * 405
        acc_dr = [0.0] * 405

        n_s = 13
        for ir in range(n_s):
            r = ir / (n_s - 1)
            for ig in range(n_s):
                g = ig / (n_s - 1)
                for ib in range(n_s):
                    b = ib / (n_s - 1)
                    br, bg, bb = stage12_rgb(r, g, b)
                    tr, tg, tb = eval_rgb(r, g, b)
                    by, bcb, bcr = rgb_to_ycc255(br, bg, bb)
                    ty, tcb, tcr = rgb_to_ycc255(tr, tg, tb)
                    ry, rcb, rcr = ty - by, tcb - bcb, tcr - bcr

                    fy = clamp(by / 64.0, 0.0, 4.0)
                    fcb = clamp((bcb + 128.0) / 32.0, 0.0, 8.0)
                    fcr = clamp((bcr + 128.0) / 32.0, 0.0, 8.0)
                    y0 = min(3, int(fy)); wy1 = fy - y0
                    c0 = min(7, int(fcb)); wc1 = fcb - c0
                    k0 = min(7, int(fcr)); wk1 = fcr - k0

                    # Emphasize neutral & skin tones slightly
                    sw = 2.0 if (abs(bcb) < 28.0 and abs(bcr) < 28.0) else 1.0
                    for dy_i, wy in ((0, 1.0 - wy1), (1, wy1)):
                        yy = (y0 + dy_i) * 81
                        for dc_i, wc in ((0, 1.0 - wc1), (1, wc1)):
                            cc = (c0 + dc_i) * 9
                            wyc = sw * wy * wc
                            for dk_i, wk in ((0, 1.0 - wk1), (1, wk1)):
                                w = wyc * wk
                                idx = yy + cc + (k0 + dk_i)
                                acc_w[idx] += w
                                acc_dy[idx] += w * ry
                                acc_db[idx] += w * rcb
                                acc_dr[idx] += w * rcr

        # 2-pass residual refinement (re-eval with trilinear interpolation to sharpen fit)
        for _pass in range(2):
            for i in range(405):
                if acc_w[i] > 0.05:
                    # Shrink tiny weights slightly toward 0 to prevent sparse-edge overshoot
                    damp = acc_w[i] / (acc_w[i] + 0.15)
                    dY[i] = clamp(int(round((acc_dy[i] / acc_w[i]) * damp)), -63, 63)
                    dCb[i] = clamp(int(round((acc_db[i] / acc_w[i]) * damp)), -63, 63)
                    dCr[i] = clamp(int(round((acc_dr[i] / acc_w[i]) * damp)), -63, 63)
            if _pass == 0:
                # Re-accumulate remaining residual error once
                err_w = [0.0] * 405
                err_dy = [0.0] * 405
                err_db = [0.0] * 405
                err_dr = [0.0] * 405
                for ir in range(n_s):
                    r = ir / (n_s - 1)
                    for ig in range(n_s):
                        g = ig / (n_s - 1)
                        for ib in range(n_s):
                            b = ib / (n_s - 1)
                            br, bg, bb = stage12_rgb(r, g, b)
                            tr, tg, tb = eval_rgb(r, g, b)
                            by, bcb, bcr = rgb_to_ycc255(br, bg, bb)
                            ty, tcb, tcr = rgb_to_ycc255(tr, tg, tb)
                            py, pcb, pcr = eval_refadr_trilinear(dY, dCb, dCr, by, bcb, bcr)
                            ry = ty - (by + py)
                            rcb = tcb - (bcb + pcb)
                            rcr = tcr - (bcr + pcr)
                            fy = clamp(by / 64.0, 0.0, 4.0)
                            fcb = clamp((bcb + 128.0) / 32.0, 0.0, 8.0)
                            fcr = clamp((bcr + 128.0) / 32.0, 0.0, 8.0)
                            y0 = min(3, int(fy)); wy1 = fy - y0
                            c0 = min(7, int(fcb)); wc1 = fcb - c0
                            k0 = min(7, int(fcr)); wk1 = fcr - k0
                            for dy_i, wy in ((0, 1.0 - wy1), (1, wy1)):
                                yy = (y0 + dy_i) * 81
                                for dc_i, wc in ((0, 1.0 - wc1), (1, wc1)):
                                    cc = (c0 + dc_i) * 9
                                    wyc = wy * wc
                                    for dk_i, wk in ((0, 1.0 - wk1), (1, wk1)):
                                        w = wyc * wk
                                        idx = yy + cc + (k0 + dk_i)
                                        err_w[idx] += w
                                        err_dy[idx] += w * ry
                                        err_db[idx] += w * rcb
                                        err_dr[idx] += w * rcr
                for i in range(405):
                    if err_w[i] > 0.2:
                        acc_dy[i] = (dY[i] + 0.65 * (err_dy[i] / err_w[i])) * acc_w[i]
                        acc_db[i] = (dCb[i] + 0.65 * (err_db[i] / err_w[i])) * acc_w[i]
                        acc_dr[i] = (dCr[i] + 0.65 * (err_dr[i] / err_w[i])) * acc_w[i]

        nonzero_nodes = sum(1 for i in range(405) if dY[i] or dCb[i] or dCr[i])
        if nonzero_nodes > 0:
            flags |= FLUT_FLAG_REFADR

    # ---------------- Delta-E76 quality evaluation (9^3 = 729 RGB test points) ----------------
    de_base = []
    de_full = []
    for ir in range(9):
        r = ir / 8.0
        for ig in range(9):
            g = ig / 8.0
            for ib in range(9):
                b = ib / 8.0
                tgt = eval_rgb(r, g, b)
                s12 = stage12_rgb(r, g, b)
                de_base.append(delta_e76(tgt, s12))
                if flags & FLUT_FLAG_REFADR:
                    by, bcb, bcr = rgb_to_ycc255(*s12)
                    py, pcb, pcr = eval_refadr_trilinear(dY, dCb, dCr, by, bcb, bcr)
                    s123 = ycc255_to_rgb(by + py, bcb + pcb, bcr + pcr)
                    de_full.append(delta_e76(tgt, s123))
                else:
                    de_full.append(de_base[-1])
    de_full_sorted = sorted(de_full)
    report = {
        "mean_de_stage12": sum(de_base) / len(de_base),
        "mean_de_full": sum(de_full) / len(de_full),
        "p95_de_full": de_full_sorted[int(0.95 * (len(de_full_sorted) - 1))],
        "nonzero_3d_nodes": nonzero_nodes,
        "flags": flags,
    }

    # Pack 1,215-byte RefAdr[0]: 3 planes (405 dY + 405 dCb + 405 dCr) as int8
    refadr = struct.pack("<405b", *dY) + struct.pack("<405b", *dCb) + struct.pack("<405b", *dCr)
    assert len(refadr) == 1215
    pad = bytes(11)
    payload = (
        struct.pack("<96I", *ec_96)
        + struct.pack("<96H", *fc_96)
        + struct.pack("<9h", *a0)
        + struct.pack("<9h", *a1)
        + struct.pack("<9h", *b2)
        + refadr
        + pad
    )
    assert len(payload) == 1856
    name_b = b""
    for ch in name:
        cb = ch.encode("utf-8")
        if len(name_b) + len(cb) > 15:
            break
        name_b += cb
    name_b = name_b.ljust(16, b"\x00")
    hdr = struct.pack("<IHH16sII", FLUT_MAGIC, 1, flags, name_b, fnv1a_32(payload), 0)
    out = hdr + payload
    assert len(out) == 1888
    return out, report


def build_demo_pack(out_dir: Path):
    """Build 6 curated ready-to-shoot FLUT .bin files with unmistakable hardware ISP + 5x9x9 RefAdr looks."""
    out_dir.mkdir(parents=True, exist_ok=True)

    def classic_neg(r, g, b):
        # Fuji Classic Neg: bold filmic S-curve, cool cyan-green shadows, warm copper-amber highlights, deep reds
        def scurve(x):
            y = x + 0.175 * (x * (1.0 - x) * (2.0 * x - 1.0)) * 4.0
            return clamp(0.048 + 0.905 * y, 0.0, 1.0)
        luma = 0.299 * r + 0.587 * g + 0.114 * b
        sh = (1.0 - luma) ** 2.0
        hi = luma ** 1.6
        r1 = scurve(clamp(r * 1.14 - g * 0.08 + 0.055 * hi - 0.055 * sh, 0.0, 1.0))
        g1 = scurve(clamp(g * 0.96 + b * 0.06 + 0.030 * sh - 0.010 * hi, 0.0, 1.0))
        b1 = scurve(clamp(b * 0.84 + g * 0.12 - r * 0.04 + 0.075 * sh - 0.055 * hi, 0.0, 1.0))
        return (r1, g1, b1)

    def sony_fl(r, g, b):
        # Sony Creative Look FL: moody matte lifted blacks, cool deep emerald/teal blues, muted editorial reds
        def fl_curve(x):
            y = x + 0.145 * (x * (1.0 - x) * (2.0 * x - 1.0)) * 4.0
            return clamp(0.055 + 0.890 * y, 0.0, 1.0)
        luma = 0.299 * r + 0.587 * g + 0.114 * b
        # Desaturate reds/midtones slightly while pushing cool teal-blue shadows
        rs = luma + (r - luma) * 0.82
        gs = luma + (g - luma) * 0.92
        bs = luma + (b - luma) * 1.05
        sh = (1.0 - luma) ** 1.8
        r1 = fl_curve(clamp(rs * 0.93 - g * 0.03 + 0.025 * luma - 0.035 * sh, 0.0, 1.0))
        g1 = fl_curve(clamp(gs * 1.02 + b * 0.02 + 0.025 * sh, 0.0, 1.0))
        b1 = fl_curve(clamp(bs * 1.13 - r * 0.05 + 0.045 * sh, 0.0, 1.0))
        return (r1, g1, b1)

    def gr_positive(r, g, b):
        # Ricoh GR Positive Film: punchy high-contrast crushed shadows, vibrant deep blues & warm golden midtones
        def gr_curve(x):
            y = x + 0.215 * (x * (1.0 - x) * (2.0 * x - 1.0)) * 4.0
            return clamp(0.004 + 0.992 * (y ** 1.08), 0.0, 1.0)
        luma = 0.299 * r + 0.587 * g + 0.114 * b
        # Boost chroma + crisp positive slide separation
        rs = luma + (r - luma) * 1.24
        gs = luma + (g - luma) * 1.16
        bs = luma + (b - luma) * 1.28
        mid = 4.0 * luma * (1.0 - luma)
        r1 = gr_curve(clamp(rs * 1.08 - g * 0.04 + 0.035 * mid, 0.0, 1.0))
        g1 = gr_curve(clamp(gs * 1.00 - b * 0.02, 0.0, 1.0))
        b1 = gr_curve(clamp(bs * 0.96 + 0.030 * (1.0 - luma), 0.0, 1.0))
        return (r1, g1, b1)

    def classic_chrome_v2(r, g, b):
        # Documentary Classic Chrome+: crisp low-saturation matte magazine look, cool slate shadows, creamy whites
        def cc_curve(x):
            y = x + 0.130 * (x * (1.0 - x) * (2.0 * x - 1.0)) * 4.0
            return clamp(0.052 + 0.895 * y, 0.0, 1.0)
        luma = 0.299 * r + 0.587 * g + 0.114 * b
        sat = 0.64
        rs = luma + (r - luma) * sat
        gs = luma + (g - luma) * sat
        bs = luma + (b - luma) * sat
        sh = (1.0 - luma) ** 2.0
        r1 = cc_curve(clamp(rs * 1.05 + 0.020 * luma - 0.030 * sh, 0.0, 1.0))
        g1 = cc_curve(clamp(gs * 1.00 + 0.010 * luma, 0.0, 1.0))
        b1 = cc_curve(clamp(bs * 0.94 + 0.045 * sh - 0.020 * luma, 0.0, 1.0))
        return (r1, g1, b1)

    def kodachrome_64(r, g, b):
        # Kodachrome 64: unmistakable warm golden-amber vintage slide film, rich deep crimson, crisp dark shadows
        def k_curve(x):
            y = x + 0.175 * (x * (1.0 - x) * (2.0 * x - 1.0)) * 4.0
            return clamp(0.008 + 0.980 * (y ** 1.06), 0.0, 1.0)
        luma = 0.299 * r + 0.587 * g + 0.114 * b
        hi = luma ** 1.5
        r1 = k_curve(clamp(r * 1.20 - g * 0.06 + 0.045 * hi, 0.0, 1.0))
        g1 = k_curve(clamp(g * 1.01 + r * 0.03 - b * 0.05, 0.0, 1.0))
        b1 = k_curve(clamp(b * 0.78 - r * 0.04 + 0.025 * (1.0 - luma), 0.0, 1.0))
        return (r1, g1, b1)

    def cine_teal_orange(r, g, b):
        # Cinema Teal & Orange: unmistakable blockbuster split-tone (deep cyan-teal shadows, warm golden-orange skin/highlights)
        def c_curve(x):
            y = x + 0.155 * (x * (1.0 - x) * (2.0 * x - 1.0)) * 4.0
            return clamp(0.042 + 0.915 * y, 0.0, 1.0)
        luma = 0.299 * r + 0.587 * g + 0.114 * b
        sh = (1.0 - luma) ** 2.0
        hi = luma ** 1.4
        r1 = c_curve(clamp(r * 1.18 - b * 0.10 + 0.085 * hi - 0.095 * sh, 0.0, 1.0))
        g1 = c_curve(clamp(g * 0.98 + b * 0.04 + 0.015 * hi + 0.025 * sh, 0.0, 1.0))
        b1 = c_curve(clamp(b * 0.88 + g * 0.12 - r * 0.10 - 0.085 * hi + 0.115 * sh, 0.0, 1.0))
        return (r1, g1, b1)

    for fn, disp, fn_eval in [
        ("Classic-Neg.bin", "Classic Neg", classic_neg),
        ("Sony-FL-Look.bin", "Sony FL Look", sony_fl),
        ("GR-Positive.bin", "GR Positive", gr_positive),
        ("Classic-Chrome.bin", "Classic Chr+", classic_chrome_v2),
        ("Kodachrome64.bin", "Kodachrome 64", kodachrome_64),
        ("Teal-Orange.bin", "Cine TealOrg", cine_teal_orange),
    ]:
        data, rep = fit_eval_fn_to_flut(fn_eval, disp, enable_refadr=True)
        dst = out_dir / fn
        dst.write_bytes(data)
        print(
            f"OK {dst.name:<20} ({len(data)} B, name='{disp}', "
            f"dE {rep['mean_de_stage12']:.2f}->{rep['mean_de_full']:.2f}, "
            f"p95={rep['p95_de_full']:.2f}, 3D={rep['nonzero_3d_nodes']}/405)"
        )


def _pick_cube_label(src_stem: str, title: str, disp_name: str) -> str:
    if disp_name:
        return disp_name
    t = (title or "").strip()
    tl = t.lower()
    is_generic = (
        not t
        or tl.startswith("generated by ")
        or tl.startswith("colorfinale")
        or tl.startswith("adobe ")
        or tl in ("lut", "untitled", "3d lut")
    )
    raw = src_stem if is_generic else t
    out = ""
    used = 0
    for ch in raw:
        n = len(ch.encode("utf-8"))
        if used + n > 15:
            break
        out += ch
        used += n
    return out


def convert_single_cube(src: Path, out_path: Path, disp_name: str, no_3d: bool = False, flat_curve: bool = False):
    size, title, dmin, dmax, entries = parse_cube(src)
    label = _pick_cube_label(src.stem, title, disp_name)

    def eval_fn(r, g, b):
        return eval_cube_trilinear(size, dmin, dmax, entries, r, g, b)

    blob, rep = fit_eval_fn_to_flut(eval_fn, label, enable_refadr=(not no_3d), flat_curve=flat_curve)
    out_path.parent.mkdir(parents=True, exist_ok=True)
    out_path.write_bytes(blob)
    print(
        f"OK '{src.name}' ({size}^3) -> '{out_path.name}' (1888 B, label='{label}', "
        f"mean dE {rep['mean_de_stage12']:.2f} -> {rep['mean_de_full']:.2f}, "
        f"p95={rep['p95_de_full']:.2f}, 3D nodes={rep['nonzero_3d_nodes']}/405)"
    )


def main():
    ap = argparse.ArgumentParser(description=__doc__)
    ap.add_argument("input", nargs="?", help="Input .cube file OR folder containing .cube files")
    ap.add_argument("output", nargs="?", help="Output .bin path (or output folder in batch mode)")
    ap.add_argument("--name", default="", help="Display name on camera (max 15 UTF-8 bytes)")
    ap.add_argument("--no-3d", action="store_true", help="Disable 5x9x9 RefAdr 3D residual (EC/FC + 3x3 only)")
    ap.add_argument("--flat-curve", action="store_true", help="Keep stock EC/FC curves and map tone via 3x3 + RefAdr dY")
    ap.add_argument("--demo-pack", default="", help="Generate 6 curated starter .bin LUTs in dir")
    args = ap.parse_args()

    if args.demo_pack:
        build_demo_pack(Path(args.demo_pack))
        return

    if not args.input:
        ap.print_help()
        sys.exit(2)

    src = Path(args.input)
    if src.is_dir():
        cubes = sorted(p for p in src.iterdir() if p.is_file() and p.suffix.lower() == ".cube")
        if not cubes:
            print(f"ERROR: No .cube files found in '{src}'")
            sys.exit(1)
        out_dir = Path(args.output) if args.output else (src / "A6400_LUT_BIN")
        for c in cubes:
            convert_single_cube(c, out_dir / c.with_suffix(".bin").name, "", no_3d=args.no_3d, flat_curve=args.flat_curve)
        print(f"\nDone! Converted {len(cubes)} LUTs -> {out_dir}")
        print("Copy up to 8 .bin files to your SD card (FAT32 or exFAT) at: /A6400/LUT/")
        return

    out_path = Path(args.output) if args.output else src.with_suffix(".bin")
    convert_single_cube(src, out_path, args.name, no_3d=args.no_3d, flat_curve=args.flat_curve)
    print("Copy this .bin file to your camera SD card (FAT32 or exFAT) at: /A6400/LUT/")


if __name__ == "__main__":
    main()
