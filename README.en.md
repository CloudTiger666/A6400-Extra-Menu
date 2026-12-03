<div align="center">

# A6400 Extra-Menu

### Sony α6400 Native Tab 7 Mods · Live Hardware Film LUTs · 60fps Rear LCD · RAM-Only 5GHz Wi-Fi · Full Menu Touch

<p>
  <a href="https://github.com/PCIEARIA/A6400-Extra-Menu/releases/latest"><img src="https://img.shields.io/github/v/release/PCIEARIA/A6400-Extra-Menu?label=Latest%20Release&color=f97316&style=flat-square" alt="Latest Release" /></a>
  <a href="https://github.com/PCIEARIA/A6400-Extra-Menu/stargazers"><img src="https://img.shields.io/github/stars/PCIEARIA/A6400-Extra-Menu?color=eab308&style=flat-square" alt="GitHub Stars" /></a>
  <a href="https://github.com/PCIEARIA/A6400-Extra-Menu/releases"><img src="https://img.shields.io/github/downloads/PCIEARIA/A6400-Extra-Menu/total?color=22c55e&style=flat-square" alt="Downloads" /></a>
  <img src="https://img.shields.io/badge/Target-ILCE--6400%20FW%202.00%20(2019%2F2021)-0ea5e9?style=flat-square" alt="Target" />
  <img src="https://img.shields.io/badge/Mode-100%25%20RAM--Only%20Safe-10b981?style=flat-square" alt="RAM-Only" />
  <a href="https://github.com/sponsors/PCIEARIA"><img src="https://img.shields.io/github/sponsors/PCIEARIA?label=Sponsor&logo=githubsponsors&color=ea4aaa&style=flat-square" alt="GitHub Sponsors" /></a>
  <a href="LICENSE"><img src="https://img.shields.io/badge/License-PolyForm%20Noncommercial%201.0.0-6366f1?style=flat-square" alt="License" /></a>
</p>

<p>
  <a href="README.md">繁體中文</a> &nbsp;·&nbsp; <a href="README.zh-CN.md">简体中文</a> &nbsp;·&nbsp; <b>English</b>
</p>

<p>
  <a href="https://github.com/PCIEARIA/A6400-Extra-Menu/releases/latest"><b>📦 Download V5.2.7</b></a> &nbsp;|&nbsp;
  <a href="#-built-in-10-film-simulations-family-showcase"><b>🎨 10 Film Showcase</b></a> &nbsp;|&nbsp;
  <a href="https://github.com/PCIEARIA/A6400-Extra-Menu/releases/download/v5.2.7-universal/A6400-Factory-Color-Reset-Patch-NoWSL-WSL2.zip"><b>🩺 Stock Color Reset</b></a> &nbsp;|&nbsp;
  <a href="docs/部署與操作規範.md"><b>📖 Docs & Guide</b></a> &nbsp;|&nbsp;
  <a href="SPONSOR.md"><b>☕ Sponsor</b></a>
</p>

</div>

---

| Native Transparent Live-View Hardware LUT (`Portra 400 · 100%`) | Native Sony MENU Tab 7 "Mods" (`SD LUT Pack / 10 Films`) |
| :---: | :---: |
| <img src="docs/images/a6400-v523-live-lut.jpg" alt="Sony A6400 V5.2.6 native transparent ViewCreativeStyle live hardware ISP LUT (Portra 400)" width="440"> | <img src="docs/images/a6400-v523-tab7-menu.jpg" alt="Sony A6400 V5.2.6 native MENU Tab 7 Mods and SD LUT Pack manager" width="440"> |

<p align="center">
  <em>Sony ILCE-6400 <b>V5.2.7 Universal (Native Tab 7 Mods Edition)</b> on real hardware: <b>Long-press <code>MENU</code> (>= 0.55s) to summon the transparent live hardware ISP LUT overlay anywhere</b>, full-pipeline 5-point ISP keepalive + shutter half-press auto-lock, 60fps rear LCD, RAM-only 5GHz Wi-Fi, L2/L3/L4 full native menu touch, and 3-slot custom shutter sounds.</em>
</p>

---

## ✨ V5.2.7 Universal Highlights (`v5.2.7-universal`)

<table>
  <tr>
    <td width="50%" valign="top">
      <h3>🎨 Long-Press MENU LUT Summon + Full-Pipeline Keepalive</h3>
      <ul>
        <li><b>★ New in V5.2.7 — Hold <code>MENU</code> (>= 0.55s) to Summon LUT</b>: open the native transparent Creative Style LUT overlay directly without navigating 7 menu tabs; short-press <code>MENU</code> remains 100% stock with zero delay.</li>
        <li><b>★ Fixed LUT Drop After Repeated Switches</b>: upgraded background keepalive to monitor & atomically re-arm the <b>entire ISP pipeline</b> every 60 ms (<code>EC + FC + A0/A1/B2 + CC_TUNING + RefAdr0</code>), and <b>shutter half-press now auto-locks the previewed LUT</b> (only pressing <code>MENU</code> cancels).</li>
        <li>Includes <b>10 tuned film simulations</b> + mountless read-only SD card <code>.cube</code> LUT import and 7-slot live adjustments.</li>
      </ul>
    </td>
    <td width="50%" valign="top">
      <h3>👆 L2 / L3 / L4 Full Native MENU Touch (MTF2 v3)</h3>
      <ul>
        <li>Unlocks complete touch control across Sony A6400's native system menus.</li>
        <li>Supports <b>tab taps, page dots, horizontal swipe paging, single-page swipe-back, and bottom-right <code>MENU ↩</code> back button</b>.</li>
        <li>Tap-to-highlight, tap-again to enter L2/L3 submenus, and one-tap apply & close in L4 popups.</li>
      </ul>
    </td>
  </tr>
  <tr>
    <td width="50%" valign="top">
      <h3>🔊 3-Slot Custom Shutter Sounds (<code>0x33/0x34/0x35</code>)</h3>
      <ul>
        <li>Switch between 3 slots of 24 kHz Sony SDS ADPCM shutter/AF/UI sounds with zero Hi+ burst cooldown.</li>
        <li>No private audio files are bundled in this public repo (<code>charo=0</code>); easily customize with your own WAV/MP3 files.</li>
      </ul>
    </td>
    <td width="50%" valign="top">
      <h3>🛡️ 2019/2021 Universal + Multi-Layer Safety</h3>
      <ul>
        <li>Auto-detects both <b>2019</b> and <b>2021</b> <code>ILCE-6400</code> FW 2.00 factory revisions with strict fail-closed ISP fingerprinting before touching DRAM.</li>
        <li><b>100% RAM-only</b> (never modifies <code>/usr</code> or <code>WBI1</code>); includes <code>freekb.elf</code> flash shield and 2-strike <code>boot.guard</code> auto-fuse.</li>
        <li>Ships with a 15 KB <b><a href="https://github.com/PCIEARIA/A6400-Extra-Menu/releases/download/v5.2.7-universal/A6400-Factory-Color-Reset-Patch-NoWSL-WSL2.zip">One-Click Stock Color Reset Patch</a></b> to return to 100% pure stock anytime.</li>
      </ul>
    </td>
  </tr>
</table>

---

## 📦 Quick Download & Prerequisites

> [!IMPORTANT]
> **Required Camera Settings for Auto-Boot**:
> 1. **`Bluetooth Function = On`** (`Airplane Mode = Off`, **no phone pairing needed** — A6400 relies on the Bluetooth child process to trigger `/etc/ld.so.preload`).
> 2. **`Touch Operation = On`**, and USB Connection set to **`Mass Storage`**.
> 3. After installing or rolling back: **Unplug USB → Power Off → Pull Battery for 10 seconds** → Power On.

| Package | Platform | Download |
| :--- | :--- | :--- |
| **V5.2.7 Universal (Win No-WSL)** | Windows 10 / 11 (No WSL needed) | Double-click `.bat` to install / rollback / diag 👉 **[Download Win-NoWSL](https://github.com/PCIEARIA/A6400-Extra-Menu/releases/download/v5.2.7-universal/A6400-Tab7-LUT-3Sound-Win-NoWSL-V5.2.7.zip)** |
| **V5.2.7 Universal (WSL2 One-Click)** | Windows 10 / 11 (Recommended on Win11) | Zero Windows driver swaps, auto-restores Mass Storage 👉 **[Download WSL2](https://github.com/PCIEARIA/A6400-Extra-Menu/releases/download/v5.2.7-universal/A6400-Tab7-LUT-3Sound-WSL2-OneClick-V5.2.7.zip)** |
| **Factory Color Reset Patch (15 KB)** | Win No-WSL & WSL2 Universal | Clears DRAM ISP `RefAdr0` / `CC_TUNING` & self-deletes all mod residues 👉 **[Download Reset Patch](https://github.com/PCIEARIA/A6400-Extra-Menu/releases/download/v5.2.7-universal/A6400-Factory-Color-Reset-Patch-NoWSL-WSL2.zip)** |
| **V4.3 SLEM (Standalone Overlay)** | A6400 / A6100 / A6600 | 2×2 grid overlay, 1.7MP/6MP/12MP LUT Gallery & Double Exposure 👉 **[Browse Releases](https://github.com/PCIEARIA/A6400-Extra-Menu/releases)** |

---

## 🎨 Built-in 10 Film Simulations Family Showcase

> Hardware ISP full-pipeline comparison (`EC` curve + `3×3` color matrix + `FC` curve + `5×9×9 RefAdr0` 3D LUT): `Stock OFF`, `Portra 400`, `CineStill 800T`, `Fuji Provia`, `Kodak Gold`, `Tri-X 400`, `Classic Chrome`, `Agfa Ultra 100`, `Polaroid 669`, `Fuji Acros`, `Polaroid PX680+`.

![Sony ILCE-6400 Built-in 10 Film Simulations Family Comparison](docs/images/a6400-10films-family.png)

### Straight-Out-of-Camera Samples

| Backlit Flowers & Blue Sky (with Halation) | Sunlit Cirrus Clouds & Highlight Bloom |
| :---: | :---: |
| <img src="docs/images/sample-bougainvillea-sky.jpg" alt="Sony A6400 film sample: flowers and sky" width="420"> | <img src="docs/images/sample-clouds-sunlight.jpg" alt="Sony A6400 film sample: sunlit clouds" width="420"> |

---

## 🕰️ Version Evolution & Community Ports (V0 → V5.2.6)

<details>
<summary><b>Expand: V0 → V4.3 SLEM Release History & Benchmarks</b></summary>

<br>

| Version | Milestones & Measurements |
| :--- | :--- |
| **V5.2.6 Universal (Latest)**<br>`package=dc4eb6229c4e1594` | Native Tab 7 Mods, live transparent `ViewCreativeStyle` hardware ISP LUT (10 films + custom `.cube`), L2/L3/L4 full menu touch (`MTF2 v3`), `EC/FC` capture keepalive, 3-slot shutter sound, `freekb.elf` + `boot.guard`, 2019/2021 universal. |
| **V4.3 SLEM (`hany`)**<br>`With Touch / With no Touch` + `Sound Lite` | Hasselblad-style 2×2 touch grid, persistent SD LUT Gallery (16-slot RAM LRU cache + EXIF rotation), 1.7MP Double Exposure, 52% smaller `gzip` boot bundle, plus Sound Lite branch. |
| **V4.1 – V4.2.1 SLEM** | 100% preserved stock Sony playback (`▶`) + `240×160` native preview popup, `12MP Ultra`, Double Exposure, and MTF2 native menu touch. |
| **V3.9 SSLF** | Bit-exact non-NEON `picojpeg.c` acceleration (`6MP decode_ms: 249 → 138 ms`), multi-slot 24 kHz Sony SDS shutter sounds, `--safe-serial`, and A6100 support. |
| **V3.1 – V3.5.1 Fast SP** | Grain (`0–3`) / Halation toggles, `O(1)` sliding-window halation, half-scale IDCT (`1.7MP`: `5.65–5.95 s`, `6MP`: `17.49 s` on Cortex-A5 without NEON). |

</details>

<details>
<summary><b>Expand: Legacy UI Gallery & Community Camera Ports (A6100 / A6600 / A7R4A)</b></summary>

<br>

| Version / Camera | Notes & On-Camera Photos |
| :--- | :--- |
| **V4.3 SLEM (2×2 Grid Overlay)** | Hasselblad-style 2×2 touch overlay, persistent SD LUT Gallery, and Double Exposure.<br><img src="docs/images/a6400-extra-menu-v43-slem.jpg" alt="A6400 V4.3 SLEM" width="440"> |
| **V3.9 SSLF / V3.1 CLite / V3.2 Charo** | 4-row card HUD and early custom shutter sound UI.<br><img src="docs/images/a6400-extra-menu-v39-sslf.jpg" alt="V3.9 SSLF" width="215"> <img src="docs/images/a6400-extra-menu-v3-clite.jpg" alt="V3.1 CLite" width="215"> <img src="docs/images/a6400-extra-menu-v32-charo.jpg" alt="V3.2 Charo" width="215"> |
| **V1 Beta / V0 Prototype** | Early full-screen English button menu and initial OSD touch prototype.<br><img src="docs/images/a6400-extra-menu-camera.jpg" alt="V1 Beta" width="215"> <img src="docs/images/a6400-extra-menu-v0-early.jpg" alt="V0 Prototype" width="215"> |
| **Community Camera Ports** | Verified on Sony **α6100** (ASFC-CYJ), **α6600** (子康), and **A7R4A**.<br><img src="docs/images/a6100-extra-menu-camera.jpg" alt="Sony a6100" width="215"> <img src="docs/images/a6600-extra-menu-camera.jpg" alt="Sony a6600" width="215"> <img src="docs/images/community-a7r4a-film-menu.jpg" alt="Sony A7R4A" width="215"> |

</details>

---

## 🛠️ Local Host Tests

Requires Python 3.10+ and a C compiler (`cc`). Tests run strictly on synthetic data in temp directories — **never connecting to a camera or SD card**:

```sh
git clone https://github.com/PCIEARIA/A6400-Extra-Menu.git
cd A6400-Extra-Menu
python3 -m unittest discover -p 'test_*.py' -v
python3 tools/check_public_tree.py
```

---

## ☕ Sponsorship

This project is **100% free and open-source** with no paywalls. If it breathes new life into your camera, voluntary tips via WeChat help support hardware testing and maintenance (see [SPONSOR.md](SPONSOR.md)):

<p align="center">
  <a href="https://github.com/sponsors/PCIEARIA"><img src="https://img.shields.io/badge/Sponsor%20%40PCIEARIA-GitHub%20Sponsors-ea4aaa?style=for-the-badge&logo=githubsponsors&logoColor=white" alt="Sponsor @PCIEARIA on GitHub" /></a>
</p>

<p align="center">
  <img src="docs/images/wechat-sponsor.jpg" alt="WeChat Sponsor QR" width="210" />
</p>

## 📜 License & Acknowledgements

- **License**: **[PolyForm Noncommercial 1.0.0](LICENSE)** (free for personal/non-commercial use). Third-party MIT / Public Domain components (`picojpeg`, `jpge`, etc.) are listed in [THIRD_PARTY.md](THIRD_PARTY.md).
- **Special Thanks**: **ASFC-CYJ** (A6100 & `--safe-serial`), **阿杰** (Windows driver/upgrade guide), **子康** (A6600 verification), **杰** (A6400 Tab 7 testing & 2021 `libObj.so` offsets), **杜** (real-camera testing), **[CloudTiger666 (Even)](https://github.com/CloudTiger666)** (PR #15 persistent SD LUT Gallery), and all contributors in [ACKNOWLEDGEMENTS.md](ACKNOWLEDGEMENTS.md).
- Sony, Kodak, Fujifilm, and CineStill are trademarks of their respective owners; this project is not affiliated with or endorsed by them.
