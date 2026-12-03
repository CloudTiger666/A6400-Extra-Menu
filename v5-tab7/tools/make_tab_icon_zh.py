"""Generate crisp 96x66 Chinese '模組' tab icon RLE for ModsTabLook."""
import argparse
import base64
import shutil
import struct
import subprocess
import tempfile
import zlib
from pathlib import Path

VISIBLE_W, H = 91, 66
W = 96
BAND_TOP, BAND_BOTTOM = 40, 62
STATES = {
    "inactive": ((0, 40, 38, 0), (0, 132, 120, 255)),
    "active": ((0, 112, 103, 90), (12, 228, 201, 255)),
    "focused": ((0, 133, 122, 135), (94, 255, 228, 255)),
}
FALLBACK_RLE_Z_B64 = "eNptU7tuU0EQnd2ZvQ8bxzzCI4kpKGhCEa5DByWkA0qIi1BBA4iOpAoNBfkEzCfE/AAi+QPgD5KPQEJCQrqcmR2DjdHoaO/unp3HmbkDWo5E39u2/dn+aH+1RNe44SFv8i25K/dkS7bSo/Q4baftYlQ8h70oX5b75X71ppp997R8Vr4ud6vdaq96Vx/A3nfGsA+dw+6kO1n7ODgaHA+Or36Dzb7bA/9gRW28Ol4frx/egN2e3PkMO7r/Bfb1wcnOyc7pk9NXLaldpxAeUoxMxCGSBMJBJC6xJ6yEDYVaKGyCRRSD8TgEcCOlGETPGVdcY59ZlJbUo+A7zN/09TzpS4+YmPP+JkXlC3ZiJ4zVGFgtC/VGKWeVs+WcLd5SKvTtfBWSPAZlz/97w92cvXs3Ni0w8Ra1QqbMLpVrrGQvhqS3dmaqpFwTmBohuAJDPVDvyCYlVw0fiOKMBndi+eY4EVnFaT7MrnlD9UwMMT2Dfi+qwh2PpGq7ujHMsTawIgfueRdLjT8Xb8Pju/4i8AFptSepwn2dOcoN1n0R72my2qN51OxQkLGRmXZRJyL0o3bL7jUjsQ7LX221Cr37wzWF/q0iTxcLq1+bEdYpyLMarTsLfO263eT5QEU+m+J6psUIqqB3kXOnQv4vTFuBLtlTY/mKz5ZxxdXR3APUloame62wmM6qx8MiWRPncj6pXS0dm0S9oH/xJxoVQqMSqAD8rqMO0AXOAD1gCegDZ4FzwHngArAMXAQuAZeBK8AKsAqstfSWfgOJ5GPz"


def rasterize_label_alpha(text: str = "模組") -> bytes:
    """Use macOS AppKit/CoreGraphics via swift to rasterize 96x66 white alpha mask."""
    with tempfile.TemporaryDirectory() as td:
        raw_path = Path(td) / "mask.rgba"
        swift_src = f'''
import AppKit
import Foundation

let w = {W}, h = {H}, visW = {VISIBLE_W}
let cs = CGColorSpaceCreateDeviceRGB()
guard let ctx = CGContext(data: nil, width: w, height: h, bitsPerComponent: 8, bytesPerRow: w * 4,
                          space: cs, bitmapInfo: CGImageAlphaInfo.premultipliedLast.rawValue) else {{ exit(1) }}
ctx.clear(CGRect(x: 0, y: 0, width: w, height: h))
let nsCtx = NSGraphicsContext(cgContext: ctx, flipped: false)
NSGraphicsContext.current = nsCtx

let font = NSFont(name: "PingFang TC Semibold", size: 25)
    ?? NSFont(name: "STHeitiTC-Medium", size: 25)
    ?? NSFont.boldSystemFont(ofSize: 25)
let attrs: [NSAttributedString.Key: Any] = [
    .font: font,
    .foregroundColor: NSColor.white,
]
let s = NSAttributedString(string: "{text}", attributes: attrs)
let sz = s.size()
let x = floor((CGFloat(visW) - sz.width) * 0.5)
let y = floor((CGFloat(h) - sz.height) * 0.5) + 12.0
s.draw(at: NSPoint(x: x, y: y))
nsCtx.flushGraphics()

let ptr = ctx.data!
let data = Data(bytes: ptr, count: w * h * 4)
try data.write(to: URL(fileURLWithPath: "{raw_path}"))
'''
        sp = Path(td) / "gen.swift"
        sp.write_text(swift_src, encoding="utf-8")
        subprocess.run(["swift", str(sp)], check=True)
        return raw_path.read_bytes()


def quantize_channel(v: int) -> int:
    return (v * 15 + 127) // 255


def build_states(label_rgba: bytes) -> list[list[int]]:
    out = []
    for top, bot in STATES.values():
        px = []
        for y in range(H):
            bg_r = bg_g = bg_b = bg_a = 0
            if BAND_TOP <= y < BAND_BOTTOM:
                t = (y - BAND_TOP) / (BAND_BOTTOM - BAND_TOP - 1)
                bg_r = round(top[0] + (bot[0] - top[0]) * t)
                bg_g = round(top[1] + (bot[1] - top[1]) * t)
                bg_b = round(top[2] + (bot[2] - top[2]) * t)
                bg_a = round(top[3] + (bot[3] - top[3]) * t)
            for x in range(W):
                i = (y * W + x) * 4
                fa = round((label_rgba[i + 3] / 255.0) * 5.0) / 5.0
                if x < VISIBLE_W:
                    br, bg, bb, ba = bg_r, bg_g, bg_b, bg_a / 255.0
                else:
                    br = bg = bb = 0
                    ba = 0.0
                oa = fa + ba * (1.0 - fa)
                if oa > 1e-6:
                    # unpremultiplied foreground (255,255,255) over background
                    r = (255.0 * fa + br * ba * (1.0 - fa)) / oa
                    g = (255.0 * fa + bg * ba * (1.0 - fa)) / oa
                    b = (255.0 * fa + bb * ba * (1.0 - fa)) / oa
                else:
                    r = g = b = 0.0
                # Quantize early into 4-bit channels so palette stays compact (<= 256)
                qr = quantize_channel(min(255, max(0, round(r))))
                qg = quantize_channel(min(255, max(0, round(g))))
                qb = quantize_channel(min(255, max(0, round(b))))
                qa = quantize_channel(min(255, max(0, round(oa * 255.0))))
                px.append((qr << 12) | (qg << 8) | (qb << 4) | qa)
        out.append(px)
    return out


def rle_encode(states: list[list[int]]):
    tuples = list(zip(*states))
    pal = []
    pal_idx = {}
    runs = bytearray()
    i = 0
    while i < len(tuples):
        v = tuples[i]
        n = 1
        while i + n < len(tuples) and tuples[i + n] == v and n < 256:
            n += 1
        idx = pal_idx.get(v)
        if idx is None:
            idx = len(pal)
            pal.append(v)
            pal_idx[v] = idx
        runs += bytes((n - 1, idx))
        i += n
    if len(pal) > 256:
        raise ValueError(f"palette overflow: {len(pal)}")
    return pal, bytes(runs)


def main():
    ap = argparse.ArgumentParser(description="Generate mods_tab_icon_zh.rle")
    ap.add_argument("--out-dir", type=Path, default=Path(__file__).resolve().parent.parent / "build")
    ap.add_argument("--preview", action="store_true")
    args = ap.parse_args()
    args.out_dir.mkdir(parents=True, exist_ok=True)
    out_rle = args.out_dir / "mods_tab_icon_zh.rle"
    if shutil.which("swift"):
        raw = rasterize_label_alpha("模組")
        states = build_states(raw)
        pal, runs = rle_encode(states)
        palettes = [struct.pack(f"<{len(pal)}H", *colors) for colors in zip(*pal)]
        blob = struct.pack("<HH", len(pal), len(runs) // 2) + b"".join(palettes) + runs
        out_rle.write_bytes(blob)
        if args.preview:
            rgb_rows = []
            st = states[2]
            for y in range(H):
                row = bytearray([0])
                for x in range(W):
                    c = st[y * W + x]
                    a = (c & 0xf) * 17
                    r = ((c >> 12) & 0xf) * 17
                    g = ((c >> 8) & 0xf) * 17
                    b = ((c >> 4) & 0xf) * 17
                    row += bytes((r * a // 255, g * a // 255, b * a // 255))
                rgb_rows.append(bytes(row))
            def chunk(k, d):
                return struct.pack(">I", len(d)) + k + d + struct.pack(">I", zlib.crc32(k + d))
            ihdr = struct.pack(">IIBBBBB", W, H, 8, 2, 0, 0, 0)
            png = b"\x89PNG\r\n\x1a\n" + chunk(b"IHDR", ihdr) + chunk(b"IDAT", zlib.compress(b"".join(rgb_rows))) + chunk(b"IEND", b"")
            (args.out_dir / "mods_tab_icon_zh_preview.png").write_bytes(png)
        print(f"OK palette={len(pal)} runs={len(runs)//2} bytes={len(blob)}")
    else:
        blob = zlib.decompress(base64.b64decode(FALLBACK_RLE_Z_B64))
        out_rle.write_bytes(blob)
        print(f"OK fallback_rle bytes={len(blob)}")


if __name__ == "__main__":
    main()
