#!/usr/bin/env python3
"""Generate film_sim_tab7_data.h and SD LUT .bin packs for the 10 films from
camera/author_film.c + camera/author_curves.h.
"""
import argparse
import os
import re
import struct
from pathlib import Path

REPO_ROOT = Path(__file__).resolve().parents[2]
V5_ROOT = Path(__file__).resolve().parents[1]
AUTHOR_CURVES_H = REPO_ROOT / "camera" / "author_curves.h"
AUTHOR_FILM_C = REPO_ROOT / "camera" / "author_film.c"
OUT_DIR = V5_ROOT / "mods"
DEFAULT_PACK_DIR = V5_ROOT / "build" / "lut_packs"

PACKS = [
    ("Sony-Fuji-Film-13.bin", "ALL-10 MY FILM", list(range(11))),
    ("Fuji-Classics-7.bin",   "FUJI+POLAROID",  [0, 3, 6, 8, 9, 10]),
    ("Kodak-Cinema-5.bin",    "KODAK+AGFA",     [0, 1, 2, 4, 5, 7]),
    ("Mono-Acros-2.bin",      "MONO B&W",       [0, 5, 9]),
]


def emit_packs(pack_dir: Path) -> None:
    pack_dir.mkdir(parents=True, exist_ok=True)
    for fname, label, slots in PACKS:
        lbl_b = label.encode("ascii")[:15].ljust(16, b"\x00")
        idxs = (slots + [0] * 16)[:16]
        blob = struct.pack("<4sI16s16B", b"FSLP", len(slots), lbl_b, *idxs)
        (pack_dir / fname).write_bytes(blob)


def main() -> None:
    ap = argparse.ArgumentParser()
    ap.add_argument("--packs-only", action="store_true", help="Only generate SD .bin LUT pack selectors")
    ap.add_argument("--pack-dir", type=Path, default=DEFAULT_PACK_DIR)
    ap.add_argument("--live-data", type=Path, default=None,
                    help="Path to upstream film_sim_live_data.h (required when regenerating film_sim_tab7_data.h)")
    args = ap.parse_args()
    if args.packs_only:
        emit_packs(args.pack_dir)
        print(f"Generated {len(PACKS)} SD LUT packs in {args.pack_dir}")
        return
    src_h = args.live_data or (Path(os.environ["BIONZ_X_RESEARCH"]) / "mods/film_sims/live_picker/film_sim_live_data.h"
                               if "BIONZ_X_RESEARCH" in os.environ else None)
    if src_h is None or not src_h.exists():
        raise SystemExit("Pass --live-data /path/to/film_sim_live_data.h or --packs-only")
    _generate_full(src_h, args.pack_dir)


def _generate_full(SRC_H: Path, PACK_DIR: Path) -> None:
    text = SRC_H.read_text(encoding="utf-8")


    def parse_array(src_txt: str, name: str):
        m = re.search(rf"{re.escape(name)}[^=]*=\s*(\{{.*?\}});", src_txt, re.S)
        if not m:
            raise RuntimeError(f"Could not find {name}")
        raw = m.group(1)
        inner = raw[1:-1].strip()
        if inner.startswith("{"):
            rows = []
            for rm in re.finditer(r"\{([^}]*)\}", inner):
                rows.append([int(x.strip(), 0) for x in rm.group(1).split(",") if x.strip()])
            return rows
        return [int(x.strip(), 0) for x in inner.split(",") if x.strip()]


    ec_stock = parse_array(text, "EC_GAMMA_STOCK")
    fc_stock = parse_array(text, "FC_GAMMA_STOCK")
    a0_stock = parse_array(text, "COLOR_A0_STOCK")
    a1_stock = parse_array(text, "COLOR_A1_STOCK")
    b2_stock = parse_array(text, "COLOR_B2_STOCK")
    refadr_orig = parse_array(text, "LIVE_REFADR")  # 12 calibrated BIONZ-X 5x9x9 3D LUTs

    # Load exact curves & cube tables from A6400-Extra-Menu/camera/author_curves.h & author_film.c
    curves_txt = AUTHOR_CURVES_H.read_text(encoding="utf-8")
    film_txt = AUTHOR_FILM_C.read_text(encoding="utf-8")
    film_curve_toe = parse_array(curves_txt, "film_curve_toe")
    film_curve_shoulder = parse_array(curves_txt, "film_curve_shoulder")
    acros_curve = parse_array(film_txt, "acros_curve")

    # Parse cube_curves[4][3][17] and cube_matrix[4][12]
    cube_m = re.search(r"cube_curves\[4\]\[3\]\[17\]\s*=\s*(\{.*?\});", film_txt, re.S)
    cube_rows = [
        [int(x.strip(), 0) for x in rm.group(1).split(",") if x.strip()]
        for rm in re.finditer(r"\{([0-9,\s]+)\}", cube_m.group(1))
    ]
    assert len(cube_rows) == 12
    cube_curves = [cube_rows[i * 3 : (i + 1) * 3] for i in range(4)]
    cube_matrix = parse_array(film_txt, "cube_matrix")
    assert len(cube_matrix) == 4


    def clamp(v, lo=0, hi=255):
        return lo if v < lo else (hi if v > hi else v)


    def interp17(k17, i):
        idx = (i * 16) // 255
        if idx >= 16:
            return k17[16]
        rem = (i * 16) % 255
        return (k17[idx] * (255 - rem) + k17[idx + 1] * rem + 127) // 255


    def author_eval_rgb(preset: int, r0: int, g0: int, b0: int):
        """Exact Python replica of A6400-Extra-Menu/camera/author_film.c film_init + film_pixels."""
        slot_map = {5: 0, 6: 1, 7: 2, 9: 3}
        if preset in slot_map:
            sl = slot_map[preset]
            m = cube_matrix[sl]
            zr = clamp((m[0] * r0 + m[1] * g0 + m[2] * b0 + m[9] + 128) >> 8)
            zg = clamp((m[3] * r0 + m[4] * g0 + m[5] * b0 + m[10] + 128) >> 8)
            zb = clamp((m[6] * r0 + m[7] * g0 + m[8] * b0 + m[11] + 128) >> 8)
            return (
                interp17(cube_curves[sl][0], zr),
                interp17(cube_curves[sl][1], zg),
                interp17(cube_curves[sl][2], zb),
            )
        if preset == 4:  # Tri-X 400 (Rec.601 B&W + shoulder)
            lum = (77 * r0 + 150 * g0 + 29 * b0) >> 8
            v = film_curve_shoulder[clamp(lum)]
            return (v, v, v)
        if preset == 8:  # Fuji Acros (orthochromatic B&W + acros_curve)
            alum = clamp((79 * r0 + 97 * g0 + 80 * b0) >> 8)
            v = interp17(acros_curve, alum)
            return (v, v, v)
        if preset == 0:  # Portra 400
            return (
                film_curve_toe[clamp(((r0 * 276) >> 8) + 6)],
                film_curve_toe[clamp(((g0 * 261) >> 8) + 2)],
                film_curve_toe[clamp(((b0 * 241) >> 8) + 4)],
            )
        if preset == 1:  # CineStill 800T
            return (
                film_curve_toe[clamp((r0 * 243) >> 8)],
                film_curve_toe[clamp((g0 * 251) >> 8)],
                film_curve_toe[clamp(((b0 * 286) >> 8) + 5)],
            )
        if preset == 2:  # Fuji Provia
            return (
                clamp((film_curve_shoulder[r0] * 246) >> 8),
                clamp((film_curve_shoulder[g0] * 271) >> 8),
                clamp((film_curve_shoulder[b0] * 276) >> 8),
            )
        if preset == 3:  # Kodak Gold
            return (
                film_curve_toe[clamp(((r0 * 294) >> 8) + 8)],
                film_curve_toe[clamp(((g0 * 266) >> 8) + 4)],
                film_curve_toe[clamp((b0 * 225) >> 8)],
            )
        raise ValueError(preset)


    def solve_3x3(A, b):
        """Gaussian elimination for 3x3 linear system."""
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


    def mat3_mul_q10(M_float, stock_q10):
        """Compose float 3x3 matrix M with Sony's Q10 3x3 stock matrix."""
        out = []
        for r in range(3):
            for c in range(3):
                val = sum(M_float[r][k] * stock_q10[k * 3 + c] for k in range(3))
                out.append(clamp(int(round(val)), -2048, 3072))
        return out


    def fit_isp_for_author_preset(preset: int):
        """Fit exact 96-knot EC/FC tone curves and 3x3 color matrix M from author_film.c."""
        # 1. Neutral gray curve: v_in (0..255) -> neutral luma output y_out (0..255)
        gray_lut = []
        for v in range(256):
            ro, go, bo = author_eval_rgb(preset, v, v, v)
            y = (77 * ro + 150 * go + 29 * bo) / 256.0
            gray_lut.append(y)

        def eval_gray_10(v10: float) -> int:
            # Map 10-bit 0..1023 through gray_lut with linear interpolation
            pos = max(0.0, min(255.0, v10 * 255.0 / 1023.0))
            i0 = int(pos)
            i1 = min(255, i0 + 1)
            f = pos - i0
            y8 = gray_lut[i0] * (1.0 - f) + gray_lut[i1] * f
            return clamp(int(round(y8 * 1023.0 / 255.0)), 0, 1023)

        fc_96 = [eval_gray_10(fc_stock[i]) for i in range(96)]
        ec_96 = [eval_gray_10(ec_stock[i] >> 6) << 6 for i in range(96)]

        # 2. 3x3 color matrix M
        if preset == 4:  # Tri-X 400 exact Rec.601 luma
            M = [[77 / 256.0, 150 / 256.0, 29 / 256.0]] * 3
        elif preset == 8:  # Fuji Acros exact orthochromatic luma
            M = [[79 / 256.0, 97 / 256.0, 80 / 256.0]] * 3
        else:
            # Build inverse gray map to isolate pure color transform from tone curve
            # Fit linear 3x3 matrix mapping normalized RGB -> target RGB in midtone/color cube (32..224)
            grid = [32, 64, 96, 128, 160, 192, 224]
            XtX = [[0.0] * 3 for _ in range(3)]
            XtY = [[0.0] * 3 for _ in range(3)]
            for r in grid:
                for g in grid:
                    for b in grid:
                        ro, go, bo = author_eval_rgb(preset, r, g, b)
                        # Remove neutral tone scaling at same luma so FC/EC + M don't double-apply curve
                        yin = max(1.0, (77 * r + 150 * g + 29 * b) / 256.0)
                        ygray = max(1.0, gray_lut[clamp(int(round(yin)))])
                        undo = yin / ygray
                        tx = [r / 255.0, g / 255.0, b / 255.0]
                        ty = [
                            min(1.5, (ro * undo) / 255.0),
                            min(1.5, (go * undo) / 255.0),
                            min(1.5, (bo * undo) / 255.0),
                        ]
                        for i in range(3):
                            for j in range(3):
                                XtX[i][j] += tx[i] * tx[j]
                                XtY[j][i] += tx[i] * ty[j]
            M = [solve_3x3(XtX, XtY[ch]) for ch in range(3)]

        a0_9 = mat3_mul_q10(M, a0_stock)
        a1_9 = mat3_mul_q10(M, a1_stock)
        b2_9 = mat3_mul_q10(M, b2_stock)
        return ec_96, fc_96, a0_9, a1_9, b2_9


    # User's exact 10 films from A6400-Extra-Menu/camera/film_menu.c (plus slot 0 = 原廠關閉)
    USER_FILMS = [
        # (display_name, short_badge, author_preset_idx, refadr_src_idx_or_None, swatch_rgb888)
        ("Stock",           "Std.", None, None, ((118, 124, 134), (176, 182, 190), (228, 232, 238))),
        ("Portra 400",      "P400", 0,    2,    ((236, 186, 134), (214, 148, 128), (156, 166, 132))),
        ("CineStill 800T",  "800T", 1,    4,    ((232,  68,  56), ( 72, 184, 198), ( 44,  68, 122))),
        ("Fuji Provia",     "PRV",  2,    10,   (( 56, 168, 124), ( 78, 152, 214), (226, 178,  92))),
        ("Kodak Gold",      "GOLD", 3,    3,    ((242, 192,  58), (214, 118,  64), (156, 108,  72))),
        ("Tri-X 400",       "TRIX", 4,    None, ((236, 236, 236), (124, 124, 124), ( 28,  28,  28))),
        ("Classic Chrome",  "CC",   5,    0,    (( 88, 134, 136), (184, 132,  86), ( 62,  74,  86))),
        ("Agfa Ultra 100",  "AGFA", 6,    9,    ((218,  54,  58), ( 56, 174,  96), ( 54, 122, 212))),
        ("Polaroid 669",    "P669", 7,    1,    (( 78, 142, 158), (178, 164, 134), ( 52,  82,  98))),
        ("Fuji Acros",      "ACR",  8,    11,   ((244, 246, 248), (148, 154, 162), ( 52,  56,  62))),
        ("Polaroid PX680+", "P680", 9,    6,    ((192, 162, 122), (148, 136, 118), ( 78,  74,  76))),
    ]

    names = [x[0] for x in USER_FILMS]
    short_badges = [x[1] for x in USER_FILMS]
    swatches = [x[4] for x in USER_FILMS]

    ec_list, fc_list, a0_list, a1_list, b2_list = [], [], [], [], []
    refadr_list = []
    lut_idx = [-1]  # slot 0 = Stock

    for idx, (nm, sh, ap, rsrc, _) in enumerate(USER_FILMS[1:], start=1):
        ec96, fc96, a09, a19, b29 = fit_isp_for_author_preset(ap)
        ec_list.append(ec96)
        fc_list.append(fc96)
        a0_list.append(a09)
        a1_list.append(a19)
        b2_list.append(b29)
        if rsrc is not None:
            lut_idx.append(len(refadr_list))
            refadr_list.append(refadr_orig[rsrc])
        else:
            lut_idx.append(-1)


    def rgb888_to_4444(r, g, b, a=255):
        q = lambda v: (v * 15 + 127) // 255
        return (q(r) << 12) | (q(g) << 8) | (q(b) << 4) | q(a)


    swatch_rows = [
        "{" + ",".join(f"0x{rgb888_to_4444(*c):04x}u" for c in row) + "}"
        for row in swatches
    ]


    def fmt_arr(vals, hex_mode=False):
        if hex_mode:
            return ",".join(f"0x{v:x}" for v in vals)
        return ",".join(str(v) for v in vals)


    n_pres = len(USER_FILMS)      # 11 (Stock + 10 user films)
    n_looks = n_pres - 1          # 10
    n_ref = len(refadr_list)      # 9

    header = f"""/* Auto-generated for A6400 Tab 7 FilmSimLUT: User's 10 Films (from A6400-Extra-Menu/author_film.c) */
    #ifndef FILM_SIM_TAB7_DATA_H
    #define FILM_SIM_TAB7_DATA_H
    #include <stdint.h>

    #define EC_GAMMA_PA  0x03e3e6ccu
    #define FC_GAMMA_PA  0x03e784f0u
    #define COLOR_A0_PA  0x0442d968u
    #define COLOR_A1_PA  0x0442d97au
    #define COLOR_B2_PA  0x0442e88cu
    #define CC_TUNING_PA 0x0442d8c2u
    #define REFADR0_PA   0x04490025u

    #define LIVE_N_PRESETS {n_pres}u

    __attribute__((section(".rodata.tab7_tbl"), used))
    static const char LIVE_NAMES[{n_pres}][16] = {{{",".join(f'"{n}"' for n in names)}}};

    __attribute__((section(".rodata.tab7_tbl"), used))
    static const char LIVE_SHORT[{n_pres}][6] = {{{",".join(f'"{s}"' for s in short_badges)}}};

    __attribute__((section(".rodata.tab7_tbl"), used))
    static const uint16_t LIVE_SWATCH[{n_pres}][3] = {{{",".join(swatch_rows)}}};

    __attribute__((section(".rodata.tab7_tbl"), used))
    static const int8_t LIVE_LUT_IDX[{n_pres}] = {{{fmt_arr(lut_idx)}}};

    __attribute__((section(".rodata.tab7_tbl"), used))
    static const uint32_t EC_GAMMA_STOCK[96] = {{{fmt_arr(ec_stock, True)}}};

    __attribute__((section(".rodata.tab7_tbl"), used))
    static const uint16_t FC_GAMMA_STOCK[96] = {{{fmt_arr(fc_stock)}}};

    __attribute__((section(".rodata.tab7_tbl"), used))
    static const int16_t COLOR_A0_STOCK[9] = {{{fmt_arr(a0_stock)}}};

    __attribute__((section(".rodata.tab7_tbl"), used))
    static const int16_t COLOR_A1_STOCK[9] = {{{fmt_arr(a1_stock)}}};

    __attribute__((section(".rodata.tab7_tbl"), used))
    static const int16_t COLOR_B2_STOCK[9] = {{{fmt_arr(b2_stock)}}};

    __attribute__((section(".rodata.tab7_tbl"), used))
    static const uint32_t LIVE_EC[{n_looks}][96] = {{{",".join("{" + fmt_arr(r, True) + "}" for r in ec_list)}}};

    __attribute__((section(".rodata.tab7_tbl"), used))
    static const uint16_t LIVE_FC[{n_looks}][96] = {{{",".join("{" + fmt_arr(r) + "}" for r in fc_list)}}};

    __attribute__((section(".rodata.tab7_tbl"), used))
    static const int16_t LIVE_A0[{n_looks}][9] = {{{",".join("{" + fmt_arr(r) + "}" for r in a0_list)}}};

    __attribute__((section(".rodata.tab7_tbl"), used))
    static const int16_t LIVE_A1[{n_looks}][9] = {{{",".join("{" + fmt_arr(r) + "}" for r in a1_list)}}};

    __attribute__((section(".rodata.tab7_tbl"), used))
    static const int16_t LIVE_B2[{n_looks}][9] = {{{",".join("{" + fmt_arr(r) + "}" for r in b2_list)}}};

    __attribute__((section(".rodata.tab7_tbl"), used))
    static const uint8_t LIVE_REFADR[{n_ref}][1215] = {{{",".join("{" + fmt_arr(r, True) + "}" for r in refadr_list)}}};

    #endif
    """

    OUT_DIR.mkdir(parents=True, exist_ok=True)
    (OUT_DIR / "film_sim_tab7_data.h").write_text(header, encoding="utf-8")

    # Emit SD Card .bin LUT packs matching the user's 10 films

    emit_packs(PACK_DIR)
    print(f"Generated film_sim_tab7_data.h ({n_looks} films + Stock, {n_ref} RefAdr 3D LUTs) and {len(PACKS)} SD packs OK")


if __name__ == "__main__":
    main()
