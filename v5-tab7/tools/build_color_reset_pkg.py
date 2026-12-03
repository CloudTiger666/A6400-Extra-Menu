#!/usr/bin/env python3
"""Build lightweight (~13 KB) Universal Factory Color Reset Script Patch
for Sony ILCE-6400 (FW 2.00, 2019 & 2021 Universal).

Drop the extracted files into an existing Win-NoWSL OR WSL2 installer folder:
  - color-reset-package/ (a6400-film-boot-v15.tar, bootstrap-local.sh, manifest.json)
  - 一鍵恢復原廠色彩_免WSL版.bat
  - 一鍵恢復原廠色彩_WSL2版.bat
  - 使用說明.txt
"""
import datetime
import hashlib
import io
import json
import pathlib
import shutil
import subprocess
import sys
import tarfile
import zipfile

TOOLS_DIR = pathlib.Path(__file__).resolve().parent
V5_ROOT = TOOLS_DIR.parent
MODS_SRC = V5_ROOT / "mods"
OUT_BASE = pathlib.Path(sys.argv[1]).resolve() if len(sys.argv) > 1 else (V5_ROOT / "build" / "color-reset-dist")


def sha256_bytes(data: bytes) -> str:
    return hashlib.sha256(data).hexdigest()


def sha256_file(path: pathlib.Path) -> str:
    return sha256_bytes(path.read_bytes())


def compile_reset_elf(out_elf: pathlib.Path) -> bytes:
    cmd = [
        *(["zig", "cc"] if shutil.which("zig") else [sys.executable, "-m", "ziglang", "cc"]),
        "-target", "arm-linux-gnueabi",
        "-mcpu=cortex_a5",
        "-mfloat-abi=softfp",
        "-static", "-Os", "-ffreestanding", "-fno-builtin",
        "-nostdlib", "-e", "_start",
        "-Wl,--gc-sections", "-ffunction-sections", "-fdata-sections",
        f"-I{MODS_SRC}",
        str(TOOLS_DIR / "reset_stock_isp.c"),
        "-o", str(out_elf),
    ]
    subprocess.run(cmd, check=True)
    return out_elf.read_bytes()


def build_tar_gz(elf_bytes: bytes) -> bytes:
    buf = io.BytesIO()
    with tarfile.open(fileobj=buf, mode="w:gz", format=tarfile.USTAR_FORMAT) as tf:
        ti = tarfile.TarInfo("reset_stock_isp.elf")
        ti.size = len(elf_bytes)
        ti.mode = 0o755
        ti.mtime = 0
        ti.uid = 0
        ti.gid = 0
        ti.uname = "root"
        ti.gname = "root"
        tf.addfile(ti, io.BytesIO(elf_bytes))
    return buf.getvalue()


def make_bootstrap_sh(pkg_id: str, tar_sha: str, tar_bytes: int) -> bytes:
    script = f"""#!/bin/sh
# Sony ILCE-6400 (FW 2.00, 2019/2021 Universal)
# One-Shot Factory Stock ISP Color Reset & Deep Mod Cleanup
set -u
umask 077
export PATH=/usr/bin:/bin:/sbin:/usr/sbin
BB=/bin/busybox
RAM=/tmp_bt
SOURCE=/tmp/a6400-film-boot-v15.tar
STAGE=$RAM/color_reset_stage
PERSISTLOG=/tmp/a6400-color-reset.log
BUNDLE_SHA={tar_sha}
BUNDLE_BYTES={tar_bytes}

test -d "$RAM" && test ! -L "$RAM" || exit 1
if ! "$BB" grep -q " $RAM tmpfs " /proc/mounts 2>/dev/null; then
    "$BB" mount -t tmpfs -o size=4096k tmpfs "$RAM" || exit 1
fi

if ! "$BB" mkdir "$RAM/a6400-color-reset.lock" 2>/dev/null; then
    exit 0
fi

: > "$PERSISTLOG" 2>/dev/null || true
log() {{
    echo "$1" >> "$PERSISTLOG" 2>/dev/null || true
}}

log "COLOR_RESET_BEGIN package={pkg_id} pid=$$"

hash_is() {{
    test -f "$1" && test ! -L "$1" || return 1
    if _h=$("$BB" sha256sum "$1" 2>/dev/null); then
        test "${{_h%% *}}" = "$2"
        return $?
    fi
    _h=$(/usr/bin/openssl dgst -sha256 "$1" 2>/dev/null) || return 1
    test "${{_h##* }}" = "$2"
}}

self_clean() {{
    "$BB" rm -rf "$STAGE" 2>/dev/null || true
    "$BB" rm -f \
        /etc/ld.so.preload \
        /etc/a6400-autoexec.so \
        /etc/a6400-autoexec.so.pre-v3c-backup \
        /etc/a6400-autoexec.so.pre-compat-backup \
        /tmp/a6400-autoexec.so \
        /tmp/a6400-autoexec.so.pre-v3c-backup \
        /tmp/a6400-autoexec.so.pre-compat-backup \
        /tmp/autoexec.sh \
        /tmp/a6400-film-boot-v15.tar \
        /tmp/a6400-lut.cfg \
        /tmp/a6400-lut-last.log \
        /tmp/a6400-stock-mat.bin \
        /tmp/a6400-lcd60.cfg \
        /tmp/a6400-wifi5g.cfg \
        /tmp/a6400-mtf.cfg \
        /tmp/a6400-ss.cfg \
        /tmp/a6400-fb.cfg \
        /tmp/a6400-boot.guard \
        /tmp/a6400-hook-err.log \
        /tmp/a6400-film-boot.log \
        /tmp/disable_hook \
        /tmp/a6400-mlv2.disable 2>/dev/null || true
    "$BB" sync 2>/dev/null || true
}}

if ! hash_is "$SOURCE" "$BUNDLE_SHA"; then
    log "COLOR_RESET_ERR bundle_sha_mismatch"
    self_clean
    exit 1
fi
_sz=$("$BB" wc -c < "$SOURCE" 2>/dev/null || echo 0)
set -- $_sz
if test "$#" != 1 || test "$1" != "$BUNDLE_BYTES"; then
    log "COLOR_RESET_ERR bundle_size_mismatch"
    self_clean
    exit 1
fi

find_im_pid() {{
    for _p in /proc/[0-9]*; do
        if test -r "$_p/comm"; then
            _c=$("$BB" cat "$_p/comm" 2>/dev/null || true)
            if test "$_c" = "im.elf"; then
                echo "${{_p#/proc/}}"
                return 0
            fi
        fi
    done
    return 1
}}

_rem=90
IMP=""
while test "$_rem" -gt 0; do
    IMP=$(find_im_pid || true)
    if test -n "$IMP" &&
       "$BB" grep -q '/viewUnified2\\.so$' "/proc/$IMP/maps" 2>/dev/null &&
       "$BB" grep -q '/libObj\\.so$' "/proc/$IMP/maps" 2>/dev/null; then
        break
    fi
    _rem=$((_rem - 1))
    "$BB" sleep 1
done

if test -n "$IMP"; then
    log "COLOR_RESET_IM_READY pid=$IMP rem=$_rem"
    "$BB" sleep 2
    "$BB" rm -rf "$STAGE"
    "$BB" mkdir -p "$STAGE"
    if "$BB" tar -xzf "$SOURCE" -C "$STAGE" 2>/dev/null; then
        "$BB" chmod 700 "$STAGE/reset_stock_isp.elf"
        _out=$("$STAGE/reset_stock_isp.elf" 2>&1) || true
        log "${{_out:-ISP_RESET_NO_OUTPUT}}"
    else
        log "COLOR_RESET_ERR tar_extract"
    fi
else
    log "COLOR_RESET_ERR wait_im_timeout"
fi

log "COLOR_RESET_SELF_CLEAN_START"
self_clean
log "COLOR_RESET_DONE"
"$BB" sync 2>/dev/null || true
exit 0
"""
    return script.encode("utf-8")


def write_bat(path: pathlib.Path, lines: list[str]) -> None:
    content = "\r\n".join(lines) + "\r\n"
    path.write_bytes(content.encode("ascii"))


def lint_bat_tree(root_dir: pathlib.Path) -> None:
    for p in sorted(root_dir.rglob("*.bat")):
        raw = p.read_bytes()
        text = raw.decode("ascii")
        if "\n" in text.replace("\r\n", ""):
            raise RuntimeError(f"LF-only line ending in {p}")
        for idx, line in enumerate(text.splitlines(), 1):
            low = line.strip().lower()
            if low.startswith("if ") and "(" in line and ")" in line and "powershell" not in low:
                raise RuntimeError(f"Suspicious parens in if-line {p}:{idx}: {line}")
        print(f"  [LINT PASS] {p.relative_to(root_dir)} ({len(raw)} B, ASCII+CRLF)")


def make_nowsl_patch_bat() -> list[str]:
    return [
        "@echo off",
        "setlocal",
        'set "A6400_DIR=%~dp0"',
        'set "A6400_SELF=%~f0"',
        'if not exist "%~dp0a6400_win_deploy.exe" goto :err_missing_exe',
        'if not exist "%~dp0color-reset-package\\manifest.json" goto :err_missing_pkg',
        "fltmc >nul 2>&1",
        "if %errorlevel% equ 0 goto :run_now",
        "echo [*] Requesting Windows Administrator permission [UAC]...",
        'set "PS_EXE=%SystemRoot%\\System32\\WindowsPowerShell\\v1.0\\powershell.exe"',
        'if not exist "%PS_EXE%" set "PS_EXE=powershell.exe"',
        '"%PS_EXE%" -NoProfile -Command "try { $s=$env:A6400_SELF; $q=[char]34; $arg=\'/c call \'+$q+$s+$q; Start-Process -FilePath \'cmd.exe\' -Verb RunAs -ArgumentList $arg -ErrorAction Stop } catch { exit 1 }"',
        "if %errorlevel% neq 0 goto :err_uac",
        "exit /b 0",
        ":err_missing_exe",
        "echo ====================================================================",
        "echo   [ERROR] Missing a6400_win_deploy.exe in this folder!",
        "echo   Please copy ALL files from this patch into your existing",
        "echo   A6400-Tab7-LUT-3Sound-Win-NoWSL folder first, then run again.",
        "echo ====================================================================",
        "echo.",
        "pause",
        "exit /b 1",
        ":err_missing_pkg",
        "echo ====================================================================",
        "echo   [ERROR] Missing color-reset-package\\manifest.json !",
        "echo   Please extract BOTH the .bat file AND color-reset-package folder.",
        "echo ====================================================================",
        "echo.",
        "pause",
        "exit /b 1",
        ":err_uac",
        "echo ====================================================================",
        "echo   [ERROR] Admin elevation was cancelled or blocked.",
        'echo   Please RIGHT-CLICK this .bat file and choose "Run as administrator".',
        "echo ====================================================================",
        "echo.",
        "pause",
        "exit /b 1",
        ":run_now",
        "chcp 65001 >nul",
        'cd /d "%~dp0"',
        'set "HAD_ORIG=0"',
        'if exist "local-boot-package.bak_mod" rmdir /s /q "local-boot-package.bak_mod"',
        'if exist "local-boot-package" set "HAD_ORIG=1"',
        'if "%HAD_ORIG%"=="1" ren "local-boot-package" "local-boot-package.bak_mod"',
        'if errorlevel 1 goto :err_swap',
        'xcopy /e /i /y /q "color-reset-package" "local-boot-package\\" >nul',
        'if errorlevel 1 goto :restore_fail',
        "echo [*] Deploying One-Shot Factory Color Reset package [Win-NoWSL]...",
        "a6400_win_deploy.exe",
        'set "RC=%errorlevel%"',
        'rmdir /s /q "local-boot-package" >nul 2>&1',
        'if "%HAD_ORIG%"=="1" ren "local-boot-package.bak_mod" "local-boot-package"',
        "echo.",
        "echo ====================================================================",
        "echo [Color Reset] Step 1: Unplug USB and turn camera OFF.",
        "echo [Color Reset] Step 2: Pull battery for 10 seconds, then re-insert.",
        "echo [Color Reset] Step 3: Turn camera ON and wait 8 seconds [auto-resets",
        "echo                       DRAM ISP to factory stock and self-deletes].",
        "echo [Color Reset] Step 4: Turn OFF and ON once more - 100%% pure stock!",
        "echo ====================================================================",
        "echo.",
        "echo [Done] Exit code=%RC%. Press any key to close...",
        "pause",
        "exit /b %RC%",
        ":restore_fail",
        'if exist "local-boot-package" rmdir /s /q "local-boot-package" >nul 2>&1',
        'if "%HAD_ORIG%"=="1" ren "local-boot-package.bak_mod" "local-boot-package"',
        ":err_swap",
        "echo [ERROR] Could not stage color-reset-package. Close any open files and retry.",
        "pause",
        "exit /b 1",
    ]


def make_wsl_patch_bat() -> list[str]:
    return [
        "@echo off",
        "setlocal",
        'set "A6400_DIR=%~dp0"',
        'set "A6400_SELF=%~f0"',
        'if not exist "%~dp0tools\\wsl_deploy.cmd" goto :err_missing_wsl',
        'if not exist "%~dp0color-reset-package\\manifest.json" goto :err_missing_pkg',
        "fltmc >nul 2>&1",
        "if %errorlevel% equ 0 goto :run_now",
        "echo [*] Requesting Windows Administrator permission [UAC]...",
        'set "PS_EXE=%SystemRoot%\\System32\\WindowsPowerShell\\v1.0\\powershell.exe"',
        'if not exist "%PS_EXE%" set "PS_EXE=powershell.exe"',
        '"%PS_EXE%" -NoProfile -Command "try { $s=$env:A6400_SELF; $q=[char]34; $arg=\'/c call \'+$q+$s+$q; Start-Process -FilePath \'cmd.exe\' -Verb RunAs -ArgumentList $arg -ErrorAction Stop } catch { exit 1 }"',
        "if %errorlevel% neq 0 goto :err_uac",
        "exit /b 0",
        ":err_missing_wsl",
        "echo ====================================================================",
        "echo   [ERROR] Missing tools\\wsl_deploy.cmd in this folder!",
        "echo   Please copy ALL files from this patch into your existing",
        "echo   A6400-Tab7-LUT-3Sound-WSL2-OneClick folder first, then run again.",
        "echo ====================================================================",
        "echo.",
        "pause",
        "exit /b 1",
        ":err_missing_pkg",
        "echo ====================================================================",
        "echo   [ERROR] Missing color-reset-package\\manifest.json !",
        "echo   Please extract BOTH the .bat file AND color-reset-package folder.",
        "echo ====================================================================",
        "echo.",
        "pause",
        "exit /b 1",
        ":err_uac",
        "echo ====================================================================",
        "echo   [ERROR] Admin elevation was cancelled or blocked.",
        'echo   Please RIGHT-CLICK this .bat file and choose "Run as administrator".',
        "echo ====================================================================",
        "echo.",
        "pause",
        "exit /b 1",
        ":run_now",
        'cd /d "%~dp0"',
        'set "HAD_ORIG=0"',
        'if exist "local-boot-package.bak_mod" rmdir /s /q "local-boot-package.bak_mod"',
        'if exist "local-boot-package" set "HAD_ORIG=1"',
        'if "%HAD_ORIG%"=="1" ren "local-boot-package" "local-boot-package.bak_mod"',
        'if errorlevel 1 goto :err_swap',
        'xcopy /e /i /y /q "color-reset-package" "local-boot-package\\" >nul',
        'if errorlevel 1 goto :restore_fail',
        "echo [*] Deploying One-Shot Factory Color Reset package [WSL2]...",
        'call "%~dp0tools\\wsl_deploy.cmd" install',
        'set "RC=%errorlevel%"',
        'rmdir /s /q "local-boot-package" >nul 2>&1',
        'if "%HAD_ORIG%"=="1" ren "local-boot-package.bak_mod" "local-boot-package"',
        "echo.",
        "echo ====================================================================",
        "echo [Color Reset] Step 1: Unplug USB and turn camera OFF.",
        "echo [Color Reset] Step 2: Pull battery for 10 seconds, then re-insert.",
        "echo [Color Reset] Step 3: Turn camera ON and wait 8 seconds [auto-resets",
        "echo                       DRAM ISP to factory stock and self-deletes].",
        "echo [Color Reset] Step 4: Turn OFF and ON once more - 100%% pure stock!",
        "echo ====================================================================",
        "echo.",
        "echo [Done] Exit code=%RC%. Press any key to close...",
        "pause",
        "exit /b %RC%",
        ":restore_fail",
        'if exist "local-boot-package" rmdir /s /q "local-boot-package" >nul 2>&1',
        'if "%HAD_ORIG%"=="1" ren "local-boot-package.bak_mod" "local-boot-package"',
        ":err_swap",
        "echo [ERROR] Could not stage color-reset-package. Close any open files and retry.",
        "pause",
        "exit /b 1",
    ]


def make_readme(pkg_id: str) -> str:
    return f"""====================================================================
  Sony ILCE-6400 (FW 2.00 / 2019 & 2021 通用)
  一鍵恢復原廠色彩與徹底清理腳本補丁包（免 WSL / WSL2 通用）
  Package ID: {pkg_id}
====================================================================

【使用方式（直接丟進原本的安裝資料夾即可，無需重下大檔！）】
1. 解壓縮本檔案，將裡面的：
     - color-reset-package 資料夾
     - 一鍵恢復原廠色彩_免WSL版.bat（免 WSL 安裝包用）
     - 一鍵恢復原廠色彩_WSL2版.bat（WSL2 安裝包用）
   複製到您原本的安裝包資料夾（與 a6400_win_deploy.exe 或 tools/ 同層）。
   ※ 腳本會自動暫時切換並於結束後還原您原本的 local-boot-package，
     完全不破壞您原有的安裝包。

2. 相機關機 -> 接 USB 線 -> 開機（USB 連線設為「大容量儲存裝置」）。
3. 雙擊對應版本的「一鍵恢復原廠色彩_*.bat」，等顯示成功。
4. 拔除 USB 線 -> 關機 -> 【拔出電池等 10 秒】再裝回電池：
   - 第一次開機：靜待約 8 秒（自動將 DRAM 硬體 ISP 的 EC/FC/A0/A1/B2
     寫回原廠數值、CC_TUNING 設回 0xFFFF 原廠關閉、1,215 B RefAdr0 歸零，
     並自動刪除所有 Mod/Hook/設定檔殘留）。
   - 【重要】務必「正常撥開關關機」一次（這次不要拔電池！讓 Sony 系統把
     還原好的純正原廠矩陣寫回 CamShadow 覆蓋掉舊濾鏡快取）。
   - 第二次開機：相機已 100% 回復純淨原廠色彩！

【若色彩仍有輕微偏差，請檢查相機內建設定】
- MENU -> 創意風格 ->「標準（Std.）」，對比/飽和/銳利皆設 0
- MENU -> 相片設定檔（PP）->「關（Off）」
- MENU -> 白平衡 -> 確認白平衡偏移 [A-B / G-M] 為 [0, 0]
- 或直接 MENU -> 設定頁 ->「重設設定」->「重設攝影設定」（不刪照片）
"""


def main() -> int:
    OUT_BASE.mkdir(parents=True, exist_ok=True)
    elf_path = V5_ROOT / "build" / "reset_stock_isp.elf"
    elf_path.parent.mkdir(parents=True, exist_ok=True)
    elf_bytes = compile_reset_elf(elf_path)
    elf_sha = sha256_bytes(elf_bytes)
    tar_bytes = build_tar_gz(elf_bytes)
    tar_sha = sha256_bytes(tar_bytes)
    pkg_id = tar_sha[:16]
    boot_sh_bytes = make_bootstrap_sh(pkg_id, tar_sha, len(tar_bytes))
    boot_sha = sha256_bytes(boot_sh_bytes)
    manifest = {
        "package_id": pkg_id,
        "edition": "Factory-Stock-Color-Reset-OneShot-Universal",
        "built_utc": datetime.datetime.now(datetime.timezone.utc).strftime("%Y-%m-%dT%H:%M:%SZ"),
        "target_firmware": "ILCE-6400 FW 2.00 (2019/2021 Universal One-Shot Stock ISP Reset & Deep Cleanup)",
        "bootstrap_sha256": boot_sha,
        "boot_tar_sha256": tar_sha,
        "boot_tar_bytes": len(tar_bytes),
        "extra_persistent_files": [],
        "artifacts": [
            {
                "dest": "reset_stock_isp.elf",
                "mode": 493,
                "role": "reset_isp",
                "size": len(elf_bytes),
                "sha256": elf_sha,
            }
        ],
    }
    manifest_bytes = (json.dumps(manifest, indent=2) + "\n").encode("utf-8")

    patch_dir = OUT_BASE / "A6400-原廠色彩一鍵恢復腳本包_NoWSL與WSL2通用"
    if patch_dir.exists():
        shutil.rmtree(patch_dir)
    pkg_sub = patch_dir / "color-reset-package"
    pkg_sub.mkdir(parents=True)
    (pkg_sub / "a6400-film-boot-v15.tar").write_bytes(tar_bytes)
    (pkg_sub / "bootstrap-local.sh").write_bytes(boot_sh_bytes)
    (pkg_sub / "manifest.json").write_bytes(manifest_bytes)

    write_bat(patch_dir / "一鍵恢復原廠色彩_免WSL版.bat", make_nowsl_patch_bat())
    write_bat(patch_dir / "一鍵恢復原廠色彩_WSL2版.bat", make_wsl_patch_bat())
    (patch_dir / "使用說明.txt").write_text(make_readme(pkg_id), encoding="utf-8")
    lint_bat_tree(patch_dir)

    out_zip = OUT_BASE / "A6400-原廠色彩一鍵恢復腳本包_NoWSL與WSL2通用.zip"
    if out_zip.exists():
        out_zip.unlink()
    with zipfile.ZipFile(out_zip, "w", compression=zipfile.ZIP_DEFLATED, compresslevel=9) as zf:
        for p in sorted(patch_dir.rglob("*")):
            if p.is_file():
                zf.write(p, p.relative_to(patch_dir).as_posix())

    print("\n=== LIGHTWEIGHT SCRIPT PATCH COMPLETE ===")
    print(f"package_id : {pkg_id}")
    print(f"ZIP        : {out_zip} ({out_zip.stat().st_size:,} B)")
    print(f"SHA-256    : {sha256_file(out_zip)}")
    return 0


if __name__ == "__main__":
    sys.exit(main())
