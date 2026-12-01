# A6400 Extra-Menu

<p align="center">
  <a href="README.md">繁體中文</a> · <a href="README.zh-CN.md">简体中文</a> · <b>English</b>
</p>

| Native Transparent Live-View Hardware LUT (`Portra 400 · 100%`) | Native Sony MENU Tab 7 "Mods" (`SD LUT Pack / 10 Films`) |
| --- | --- |
| <img src="docs/images/a6400-v523-live-lut.jpg" alt="Sony A6400 V5.2.3 native transparent ViewCreativeStyle live hardware ISP LUT (Portra 400)" width="440"> | <img src="docs/images/a6400-v523-tab7-menu.jpg" alt="Sony A6400 V5.2.3 native MENU Tab 7 Mods and SD LUT Pack manager" width="440"> |

*Sony A6400 **V5.2.3 Universal (Native Tab 7 Mods Edition)** on real hardware: live zero-latency hardware ISP film LUT preview & capture directly inside Sony's native transparent **Creative Style** overlay (10 built-in films + custom SD `.cube` packs), plus a native **Tab 7 "Mods"** menu for Contrast / Saturation / LUT Strength, 3-slot shutter sounds (`0x33/0x34/0x35`), and **L2 / L3 / L4 full native MENU touch (`MTF2 v3`)**.*

> **Latest Release: V5.2.3 Universal (`v5.2.3-universal`, `package_id=649ce3b558adc0c4`)** — Universal for both 2019 & 2021 FW 2.00 hardware revisions! 👉 **[Download V5.2.3 Universal on GitHub Releases (Win No-WSL / WSL2 One-Click)](https://github.com/PCIEARIA/A6400-Extra-Menu/releases/latest)**

Below is the complete architecture & evolution record including the V4.3 SLEM (`hany`) standalone overlay branch:

A RAM-only research project for **Sony A6400 / A6100 (`ILCE-6400` / `ILCE-6100`, with community ports verified on `ILCE-6600` & `A7R4A`)**. Summoned via **MENU + Magnifier**, it provides an on-camera touch overlay to manage LUT toggling, 10 built-in film simulations, **3-tier output resolution (`1.7MP Fast` / `6MP HD` / `12MP Ultra`)**, independent **Film Details (Grain `0–3` & Halation `ON/OFF`)**, **100% preserved stock Sony Playback (`▶`) with flicker-free native instant preview & dedicated SD LUT Gallery**, and **native Sony MENU full touch control (`MTF2`)**.

**Latest Public Release: V4.3 SLEM (`hany`) (2026-11-25)**

- **V4.3 SLEM (`hany`) Highlights (`With Touch` / `With no Touch` Dual Editions)**:
  - **Two Editions to Choose From**: `With Touch` enables touch on both the custom overlay and Sony's native system MENU (`MTF2`); `With no Touch` keeps full touch on the custom menu, LUT Gallery, and Double Exposure while leaving Sony's native MENU completely untouched for maximum stability.
  - **Persistent SD "LUT Gallery" + 16-Slot RAM LRU Cache (PR #15 + Performance Upgrade)**: Reads up to `1,024` processed photos from SD `/A6400/TEST/F*.JPG` (persists across battery pulls), renders in `448×400` 3:2 aspect ratio with automatic EXIF portrait rotation, features a 16-slot `tmpfs` LRU cache, pre-warms the latest photo on boot, prefetches 4 adjacent photos in the background, and decodes 12MP images via `1/8` DC fast preview (`~25 ms`) with process-group cleanup and `umount2` lazy-unmount retry.
  - **Double Exposure (`DEXP`) 1.7MP OOM Fix + One-Tap "Cancel DEXP 1/2"**: Supports Screen, Lighten, and Average blend modes; locked to `1.7MP` embedded previews (`1616×1080`) to prevent RAM exhaustion; after shot 1/2, the top-right tile turns orange ("Cancel DEXP 1/2") for instant cancellation.
  - **52% Smaller `gzip` Boot Bundle + Stability & Windows Upgrade Fixes**: RAM boot package compressed with `gzip` (`~120 KB`, extracted via `tar -xzf`); adds a 1.2 s green `V4.3 SLEM Ready` boot badge, `tid` / `ticker_layer` anti-freeze recovery, 180 s slow-SD scan timeout, and fixes Windows WSL2 `sync_deployer_scripts` delayed expansion during upgrades.
  - **V4.3 Sound Lite (Pure Shutter-Sound Branch, Source Build)**: Build via [`tools/build_sound_lite.sh`](tools/build_sound_lite.sh) (`A6400_SOUND_LITE=1`) for a minimalist cream-white & matte-black Sound Deck UI (16 slots, real SDS waveform visualization, SD `/A6400/SOUNDS/*.pcm` loaded via Sony MPR + IFSYS and bound to independent Sony APP BeepIDs, full touch paging/audition/Hi+ burst toggle) plus drag-and-drop converter [`tools/convert_sound_to_pcm.ps1`](tools/convert_sound_to_pcm.ps1) (WAV/MP3 → 24 kHz Sony SDS ADPCM).
- **V4.1 SLEM (`hany`) Baseline**:
  - Hasselblad-style 2×2 grid menu (no 20 s auto-hide), 100% preserved stock Sony playback (`▶`), flicker-free `240×160` native `RGBA4444` instant preview popup, `12MP Ultra` (`4240×2826`), native MENU full touch (`MTF2`), zero-cooldown Hi+ burst shutter sound, and cross-firmware dynamic scanning for A6400 / A6100.
- **V3.9 SSLF Baseline (Legacy Stable)**:
  - Bit-exact `vendor/picojpeg.c` acceleration without NEON (32-bit MSB bit-buffer, register-cached AC decoding, DC-only EOB fast path, word-aligned `memset`): host 6MP `decode_ms` dropped from **`249 ms → 138 ms`** (44.6% faster, 100% bit-identical).
  - Multi-slot 24 kHz Sony SDS ADPCM shutter sounds (`0x33` / `0x34` / `0x35` + SD `/A6400/CHARO.PCM`), live queue HUD (`a6400_ui_status_v1`), shared `/dev/nflasha10` inode protection, and Windows/A6100 `--safe-serial` deployer with `--rollback` & `--diag`.
- **V3.5.1 Fast SP Real-Camera Benchmarks**:
  - **`1.7MP Fast (1616×1080)`**: `5,650 ~ 5,950 ms` per photo (down from `8.16 s` in V3.5 Fast)
  - **`6MP HD (3000×2000)`**: `17,490 ms` per photo (down from `33.41 s` in V3.4 and `20.96 s` in V3.5)

> **Active Research Project.** Source-available under **PolyForm Noncommercial 1.0.0** (free for personal/non-commercial use; see [LICENSE](LICENSE)). For verified features, hardware constraints (including Cortex-A5 without NEON), and architecture details, see [docs/功能狀態.md](docs/功能狀態.md) and [docs/開發與架構細節.md](docs/開發與架構細節.md).

> ### 📘 Quick Links
> - **[GitHub Releases — Download Prebuilt Packages (`v4.3-slem`)](https://github.com/PCIEARIA/A6400-Extra-Menu/releases/latest)** — Available in `WithTouch` and `WithNoTouch` editions (Windows WSL2 One-Click, Windows No-WSL, and macOS/Linux). **Important: Camera `Bluetooth Function = On` (Airplane Mode = Off, no phone pairing needed) and `Touch Operation = On` are required for auto-boot!**
> - **[Windows WSL2 Offline One-Click FAQ & Troubleshooting](docs/WINDOWS-WSL2-FAQ.md)** — Covers Bluetooth/Touch prerequisites, Win11 `HCS_E_SERVICE_NOT_AVAILABLE`, `DISM` `/LimitAccess`, parentheses in folder paths, and `usbipd unbind --all`.
> - **[Build, Deployment & Operating Guide](docs/部署與操作規範.md)** — Cross-compilation from source, automated PMCA deployment, `--rollback` / `--diag` recovery, SD `/A6400/CHARO.PCM` custom shutter sound, and full troubleshooting handbook.
> - **[CHANGELOG.md](CHANGELOG.md)** — Complete version history from V0 through V4.3 SLEM & Sound Lite.
> - **[Sponsor / Buy Me a Coffee (SPONSOR.md)](SPONSOR.md)** — 100% free and open-source; voluntary tips help fund real-camera testing and reverse-engineering research.

---

## Sample Photos Straight Out of Camera

| Backlit Flowers & Blue Sky (with Halation) | Sunlit Cirrus Clouds & Highlight Bloom |
| --- | --- |
| <img src="docs/images/sample-bougainvillea-sky.jpg" alt="Sony A6400 in-camera film simulation sample: backlit flowers and sky" width="420"> | <img src="docs/images/sample-clouds-sunlight.jpg" alt="Sony A6400 in-camera film simulation sample: sunlit clouds" width="420"> |

### Built-in 10 Film Simulations Family Showcase

> Hardware ISP comparison across all 10 built-in film presets (`EC` curve + `3×3` color matrix + `FC` curve + `5×9×9 RefAdr0` 3D LUT): `Stock OFF`, `Portra 400`, `CineStill 800T`, `Fuji Provia`, `Kodak Gold`, `Tri-X 400`, `Classic Chrome`, `Agfa Ultra 100`, `Polaroid 669`, `Fuji Acros`, `Polaroid PX680+`.

![Sony ILCE-6400 Built-in 10 Film Simulations Family Comparison](docs/images/a6400-10films-family.png)

---

## UI Evolution & Community Ports

| Version / Camera | Description & On-Camera Photo |
| --- | --- |
| **V4.3 SLEM (`hany`, 2×2 Grid UI)** | Hasselblad-style 2×2 touch grid (no auto-hide), persistent SD `LUT Gallery` (16-slot RAM cache), `12MP Ultra`, Double Exposure (`Cancel DEXP 1/2`), and `With Touch / With no Touch` editions.<br><img src="docs/images/a6400-extra-menu-v43-slem.jpg" alt="A6400 V4.3 SLEM 2x2 grid touch menu" width="460"> |
| **V3.9 SSLF (4-Row Card + Status HUD)** | Live processed count & `/1024` queue HUD, Row 3 Film Details (Grain / Halation), Row 4 multi-slot shutter sounds, and bottom-left Toast HUD.<br><img src="docs/images/a6400-extra-menu-v39-sslf.jpg" alt="A6400 V3.9 SSLF 4-row card menu" width="460"> |
| **V3.1 CLite (Translucent Card Baseline)** | Translucent dark floating card, Sony Alpha orange top bar, orange-gold active highlight, dedicated `Close` / `Back` button, and Toast HUD.<br><img src="docs/images/a6400-extra-menu-v3-clite.jpg" alt="A6400 V3 CLite translucent card menu" width="460"> |
| **V3.2 CLite (Optional Custom Shutter Sound)** | Adds `Shutter: Charo (ON)` toggle when `assets/a6400-charo-shutter.pcm` is provided at build time (no private audio files are bundled in this public repo).<br><img src="docs/images/a6400-extra-menu-v32-charo.jpg" alt="A6400 V3.2 CLite custom shutter sound menu" width="460"> |
| **V1 Beta & V0 Prototype** | Early full-screen dark English button menu (`V1 Beta`) and initial OSD touch proof-of-concept (`V0`).<br><img src="docs/images/a6400-extra-menu-camera.jpg" alt="A6400 V1 Beta early touch menu" width="225"> <img src="docs/images/a6400-extra-menu-v0-early.jpg" alt="A6400 V0 early OSD touch prototype" width="225"> |
| **Community Port: Sony α6100 (`ILCE-6100`)** | Verified on real hardware (2026-11-21, thanks to **ASFC-CYJ**); built-in `--safe-serial` deployment support.<br><img src="docs/images/a6100-extra-menu-camera.jpg" alt="Sony a6100 on-camera touch menu" width="460"> |
| **Community Port: Sony α6600 (`ILCE-6600`)** | Verified on real hardware booting V4.2.1 SLEM with full LUT rendering (2026-11-24, thanks to **子康**).<br><img src="docs/images/a6600-extra-menu-camera.jpg" alt="Sony a6600 on-camera touch menu" width="460"> |
| **Community Port: Sony A7R4A** | Community proof-of-concept port based on this architecture (2026-11-17; non-A6400 addresses require manual calibration).<br><img src="docs/images/community-a7r4a-film-menu.jpg" alt="Community A7R4A Film Menu test" width="460"> |

---

## Core Architecture & Features

- **Touch Overlay & Live Toast HUD (`camera/film_menu.*`, `camera/film_native_view.*`, `camera/native_film_ui_trial3.c`)**:
  - Preserves the `_Static_assert(sizeof(ui) == 1120)` snapshot ABI and communicates safely with the background daemon via dedicated exported symbols (`a6400_ui_toast_v1`, `a6400_ui_hires_v1`, `a6400_ui_status_v1`).
- **10 In-House Fixed-Point Film Simulations + Fast Public-Domain JPEG Codec (`camera/author_film.c`, `author_curves.h`, `film_jpeg.cpp`, `vendor/picojpeg.*`, `vendor/jpge.*`)**:
  - Pure fixed-point color matrices, 3D LUT / tone curves, pre-scaled grain LUT, and `O(1)` sliding-window halation paired with optimized Public Domain `picojpeg` and `jpge`. Zero unlicensed third-party filter engines.
  - **10 Presets**: `Portra 400`, `CineStill 800T`, `Fuji Provia`, `Kodak Gold`, `Tri-X 400`, `Classic Chrome`, `Agfa Ultra 100`, `Polaroid 669`, `Fuji Acros`, `Polaroid PX680+`.
- **One-Command Cross-Compile & Automated PMCA Deployer (`tools/build_v3_clite.sh`, `tools/pmca_deploy_v3_clite.py`)**:
  - Produces a pure-RAM boot bundle `a6400-film-boot-v15.tar` (`< 196 KiB`) without modifying `/usr` (`nflasha15`) or `WBI1` (`nflasha5`).
- **Native exFAT & FAT32 SD Access (`camera/film_capture_daemon.c`, `film_ram_job.sh`)**:
  - Accesses the SD card through Sony's native `mwf_monio` `IFSYS` layer — works seamlessly on both `FAT32` and large `exFAT` (64GB / 128GB+ SDXC) cards with a `1024`-photo persistent queue.

---

## Hardware & Real-Camera Verification Summary

| Item | Verified Status / Measurements |
| --- | --- |
| CPU Hardware (`/proc/cpuinfo`) | **`ARMv7 Cortex-A5` (`0xc05`)**, `Features: vfpv3 vfpv3d16 tls vfpv4` — **No NEON SIMD** |
| `1.7MP Fast` End-to-End Cold-Boot Time | **`5.65 – 5.95 s`** (V3.5.1 Fast SP, grain/halation off) / **`6.69 s`** (V3.9 SSLF, `Portra 400` 2/1) |
| `6MP HD` End-to-End Cold-Boot Time | **`17.49 s`** (V3.5.1 Fast SP; down from `33.41 s` in V3.4 and `20.96 s` in V3.5) |
| Auto-Boot Prerequisite | **Camera `Bluetooth Function = On` (`Airplane Mode = Off`, no phone pairing needed) and `Touch Operation = On`** are required so the Bluetooth child process triggers `/etc/ld.so.preload`. |
| Windows 10 / 11 Deployment Tip | Due to Win11 Core Isolation / driver signing issues with Zadig, **WSL2 + `usbipd-win --auto-attach`** (or the official No-WSL one-click package) is recommended. |

---

## Running Host Tests Locally

Requires Python 3.10+, a C compiler (`cc`), and a standard POSIX environment. Host tests operate strictly on synthetic data in temporary directories — **they never connect to a camera, modify memory, or mount an SD card**.

```sh
git clone https://github.com/PCIEARIA/A6400-Extra-Menu.git
cd A6400-Extra-Menu
python3 -m unittest discover -p 'test_*.py' -v
python3 tools/check_public_tree.py
```

---

## Sponsorship

This project is **100% free and open-source** with no paywalls. If you find it useful, feel free to support ongoing hardware testing and reverse-engineering research via WeChat Tip (see [SPONSOR.md](SPONSOR.md)):

<p align="center">
  <img src="docs/images/wechat-sponsor.jpg" alt="WeChat Sponsor QR" width="220" />
</p>

## License & Acknowledgements

- Original code in this repository: **[PolyForm Noncommercial 1.0.0](LICENSE)** (commercial use requires separate permission).
- Third-party MIT / Public Domain components: see [THIRD_PARTY.md](THIRD_PARTY.md).
- Special thanks to **ASFC-CYJ** (A6100 & Win10 `--safe-serial` testing), **阿杰** (Windows driver/upgrade playbook), **子康** (A6600 real-camera verification), **杰** (A6400 FW 2.00 Tab 7 hardware testing & 2021 `libObj.so` offset findings), **杜** (repeated real-camera verification), and **[CloudTiger666 (Even)](https://github.com/CloudTiger666)** (PR #15 persistent SD LUT Gallery). Full credits in [ACKNOWLEDGEMENTS.md](ACKNOWLEDGEMENTS.md). Sony, Kodak, Fujifilm, and CineStill are trademarks of their respective owners; this project is not affiliated with or endorsed by them.
