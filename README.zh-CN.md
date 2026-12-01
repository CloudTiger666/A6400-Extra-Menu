# A6400 Extra-Menu

<p align="center">
  <a href="README.md">繁體中文</a> · <b>简体中文</b> · <a href="README.en.md">English</a>
</p>

| 原生透明实时取景硬件 LUT（`Portra 400 · 100%`） | 原生系统 MENU 第 7 标签页「模组」（`SD LUT 包 / 10 款胶片`） |
| --- | --- |
| <img src="docs/images/a6400-v523-live-lut.jpg" alt="Sony A6400 V5.2.3 原生透明 ViewCreativeStyle 实时硬件 ISP LUT（Portra 400）" width="440"> | <img src="docs/images/a6400-v523-tab7-menu.jpg" alt="Sony A6400 V5.2.3 原生系统 MENU 第 7 标签页模组与 SD LUT 包管理" width="440"> |

*Sony A6400 **V5.2.3 Universal（Tab 7 原生模组版）** 实机画面：直接于原厂 **创意风格** 透明取景界面实时切换 10 款内置胶片与 SD 卡自定义 `.cube` 硬件 ISP LUT（**零延迟实时预览 ＋ 原片直出保活**），并于原厂系统 MENU 新增第 7 标签页 **「模组」** 管理 SD LUT 包、对比度／饱和度／套用强度、三组快门音（`0x33/0x34/0x35`）与 **二／三／四级菜单原生全触控（MTF2 v3）**。*

> **最新发布版本：V5.2.3 Universal (`v5.2.3-universal`, `package_id=649ce3b558adc0c4`)** — 双版 FW 2.00（2019 / 2021）通用！👉 **[前往 GitHub Releases 下载 V5.2.3 Universal（Win 免 WSL / WSL2 一键包）](https://github.com/PCIEARIA/A6400-Extra-Menu/releases/latest)**

以下同时完整保留 V4.3 SLEM (`hany`) 独立浮层套色方案之开发记录与历史版本演进：

以 **MENU＋放大镜** 召唤自制触控浮层菜单，在 Sony A6400 / A6100（`ILCE-6400` / `ILCE-6100`）机身上纯 RAM 挂载管理 LUT 开关、10 款胶片模拟、**`1.7MP 极速` / `6MP 高清` / `12MP 超清` 三段画质切换**、**「胶片细节」颗粒强度 (`0–3`) 与底片光晕 (`开/关`) 独立调节**、**100% 保留 Sony 原厂相册＋原生零闪屏实时预览小窗与专属套色相册**，以及 **原生 MENU 全触控（MTF2）** 的研究项目。

**最新版本：V4.3 SLEM (`hany`)（2026-11-25）**

- **V4.3 SLEM (`hany`) 重点升级（双版本：`With Touch` / `With no Touch` 稳定版）**：
  - **双版本自由选择**：`With Touch` 版启用自制菜单触控 ＋ Sony 原生系统 MENU 全触控（MTF2）；`With no Touch` 稳定版保留自制菜单／相册／双重曝光完整触控，但不介入 Sony 原生 MENU 触控，极致稳定。
  - **SD 卡永久「套色相册」＋ 16 槽位 RAM 极速缓存秒开（PR #15 + 性能升级）**：改读 SD 卡 `/A6400/TEST/F*.JPG` 最多 `1,024` 张（拔电池重启不消失），`448×400` 3:2 比例显示并依 EXIF 自动转正直拍；内置 16 张 `tmpfs` LRU 秒开缓存、开机预热最新 1 张、浏览后台预抓相邻 4 张、12MP 大图 `1/8` DC 极速预览（`~25 ms`），并加入相册后台读回进程组回收、`umount2` 延迟卸载重试与残留挂载自愈。
  - **双重曝光（DEXP）1.7MP 防 OOM 修复 ＋ 一键「取消双曝 1/2」**：支持滤色（Screen）／变亮（Lighten）／平均（Average）三种混合模式，固定采用 `1.7MP` 内嵌预览（`1616×1080`）合成避免 `6MP/12MP` 同时解码爆 RAM；拍完第 1 张进入 `1/2` 时，首页右上角自动变为橘底「取消双曝 1/2」一键重拍。
  - **开机包 `gzip` 瘦身 52% ＋ 稳定性与 Windows 升级修复**：RAM 开机包以 `gzip` 压缩（`~120 KB`、`tar -xzf` 解压）；新增开机右上角 1.2 秒绿色微提示 `V4.3 SLEM 已就绪`、防刚呼出假死（`tid` 自愈 ＋ `ticker_layer` 重启）、慢速存储卡 180 秒扫描防超时，并修复 Windows WSL2 `sync_deployer_scripts` 延迟展开问题，确保从 V4.1/V4.2 升级时自动切换最新 V4.3 部署脚本。
  - **同步收录 V4.3 Sound Lite 纯净快门音分支版（源码构建）**：通过 [`tools/build_sound_lite.sh`](tools/build_sound_lite.sh)（`A6400_SOUND_LITE=1`）构建极简奶油白＋雾黑 Sound Deck 纯快门音界面（16 槽位、真实 SDS 波形可视化、SD 卡 `/A6400/SOUNDS/*.pcm` 通过 Sony MPR + IFSYS 加载并绑定独立 Sony APP BeepID、全触控翻页／试听／Hi+ 连拍开关），并附带 Windows 拖拽转档脚本 [`tools/convert_sound_to_pcm.ps1`](tools/convert_sound_to_pcm.ps1)（WAV/MP3 → 24 kHz Sony SDS ADPCM）。
- **V4.1 SLEM (`hany`) 基准（前代大改版）**：
  - **哈苏瑞士工业风 2×2 田字格菜单（无自动隐藏）**：左上 `LUT 设置`、右上 `套色相册`、左下 `快门声`／`细节设置`、右下 `画质`，操作直观且不再 20 秒自动收合。
  - **100% 保留原厂回看相册（`▶`）＋ 原生零闪屏 `RGBA4444` 预览**：彻底不劫持 Sony 原厂播放键；拍完右下角自动弹出 `240×160` 实时预览小窗。
  - **新增 `12MP 超清`（`4240×2826`）＋ 原生 MENU 全触控（MTF2）＋ 零冷却 Hi+ 连拍快门音**，并强化 A6400 / A6100 跨固件动态扫描兼容性与真原厂回滚。
- **V3.9 SSLF 基准（历史稳定版）**：
  - **`vendor/picojpeg.c` 位等价倍速优化（无 NEON）**：实现 32-bit MSB 位缓冲、寄存器缓存 AC 解码、DC-only EOB 快速通道与 `rt.c` 32-bit 字组 `memset`，`6MP` 解码 CPU 于主机 `A6409675-original.JPG` 实测 **`decode_ms: 249 ms → 138 ms`**（全流程 `304 ms → 194 ms`，与 V3.5.1 输出 JPEG 位完全一致）。
  - **开机挂载与必开蓝牙说明（`/etc/a6400-autoexec.so`）**：`HOOK_STUB` 与 `bootstrap-local.sh` 内置 `/tmp_bt` 挂载备援与 `/tmp/a6400-hook-err.log` 单行诊断；**实机确认 Sony A6400 / A6100 仍必须开启「蓝牙功能 = 开」（飞行模式 = 关，无需配对手机）**，开机时系统才会启动蓝牙子进程触发 `/etc/ld.so.preload`（同时须开启「触控操作 = 开」）。
  - **多组自定义快门音（Sony 24 kHz SDS ADPCM）／队列 HUD／防截断与 A6100/Windows 安全部署工具**：可选支持三组音频槽位循环切换（`0x33 日文 Charo`、`0x34 Bling Bling / SD自定义`、`0x35 iPhone 快门`）与 `A:/A6400/CHARO.PCM`（须为 Sony 24 kHz SDS 32-byte ADPCM、`<= 29,760` B 原地安全覆写）；新增 `a6400_ui_status_v1` 显示实时转档数／`1024` 队列进度；`pmca_deploy_v3_clite.py` 全命令 `<= 180` 字符分块、挂载独立 `2048k tmpfs` 并保护 `/etc` 与 `/tmp` 共享 `/dev/nflasha10` Inode，并内置 Windows 自动启用（亦可用 `--safe-serial` 手动启用）之 **`100 B / 20 ms` 分片写入、`echo` + `wc -l` 幂等防重复写入与 `__B64_L__` 行数校对**（实测支持 Sony A6100，含 `--rollback`、`--diag` 与 `/disable_hook` 升级指引）。
- **V3.5.1 Fast SP（最近一期实机实拍数据）**：
  - **`1.7MP 极速 (1616×1080)` 实测**：`RAM_JOB_TIMING = 5,650 ~ 5,950 ms`（V3.5 Fast 为 `8.16 s`）
  - **`6MP 高清 (3000×2000)` 实测**：`RAM_JOB_TIMING = 17,490 ms`（V3.4 为 `33.41 s`、V3.5 为 `20.96 s`）

> **本项目仍在持续开发与演进。** 授权采用 **PolyForm Noncommercial 1.0.0**（非商业用途之源代码公开授权，正式条款见 [LICENSE](LICENSE)，中文重点见 [授权说明](docs/授權說明.md)）。已验证的功能、硬件限制（含 Cortex-A5 无 NEON 实测确认）与操作边界请参阅 [功能状态与限制](docs/功能狀態.md) 与 [开发与架构细节](docs/開發與架構細節.md)。

> ### 📘 快速入口：从 GitHub 源代码完整构建／部署 V4.3 SLEM (`hany`) ＋ 开发细节
> - **[Windows WSL2 全离线一键包 — 常见问题与排错指南（docs/WINDOWS-WSL2-FAQ.md）](docs/WINDOWS-WSL2-FAQ.md)** — 收录 **必开相机「蓝牙功能 = 开」与「触控操作 = 开」**、Win11 `HCS_E_SERVICE_NOT_AVAILABLE`（TIA Portal / `hypervisorlaunchtype off` / `vmcompute 1060`）、`DISM` / `OptionalFeatures` 卡「正在寻找所需文件」（`/LimitAccess` 解法）、文件夹含 `(1)` 括号提权闪退与 `usbipd unbind --all` 复原读卡器等实战排错。
> - **[从源代码构建、部署与操作规范（docs/部署與操作規範.md）](docs/部署與操作規範.md)** — 收录从源码交叉编译、全自动 PMCA 写入（自动检测并修补全新机身开机挂钩 `/etc/a6400-autoexec.so`）、`--rollback` / `--diag` 一键救援、**SD 卡 `/A6400/CHARO.PCM` 自定义音效**、**日常使用限制（最新文件夹 1,024 张上限／15.94 MiB／exFAT 与 FAT32 皆可用／`/A6400/TEST/`）**，以及 **[第六节完整实战排雷手册](docs/部署與操作規範.md#六完整實戰排雷手冊部署過程中所有常見異常與解決對策)**。
> - **[更新日志（CHANGELOG.md）](CHANGELOG.md)** — 完整记录 V0 → V4.3 SLEM (`hany`) 与 Sound Lite 的版本演进、性能数据与实机修复项目。
> - **[开发与架构细节（docs/開發與架構細節.md）](docs/開發與架構細節.md)** — 完整记录 V3.1 → V4.3 演进脉络、硬件 `/proc/cpuinfo`（无 NEON）、解码/编码/Shell 各阶段拆解、`1120-byte` UI 快照 ABI 与 `manifest.json` 字段说明。
> - **[社区实战指南：A6400-V3.x 升级工作流程与经验教训（docs/A6400-V3.x升級工作流程與經驗教訓.md）](docs/A6400-V3.x升級工作流程與經驗教訓.md)** — 感谢 **阿杰** 贡献同一台 A6400 连续四次升级实战笔记（Windows 驱动包累积排查、SCSI INQUIRY 判据、上传确认机制与排错速查表）。
> - **📦 [前往 GitHub Releases 下载最新预编译包（V4.3 SLEM `hany` 双版本 `v4.3-slem`）](https://github.com/PCIEARIA/A6400-Extra-Menu/releases/latest)**（提供 `WithTouch` 与 `WithNoTouch` 两版，皆含 Windows WSL2 轻量双语包、Windows 免 WSL2 双语包与 macOS/Linux 繁简单包；**请注意：繁体版须将相机系统语言设为「繁體中文」，简体版须设为「简体中文」以免原厂字库缺字，并务必开启相机「蓝牙功能 = 开」与「触控操作 = 开」**）
> - **🔊 自定义快门音效（公开版默认不含音效，`charo=0`）**：公开仓库与 Release 默认未随附私人 `.pcm` 音效文件；**AI 或操作者在部署前应先询问用户是否需要导入快门音效（最多 3 个 `.mp3`）**——不需要则直接跳过，需要则由 AI 自动转成 **单声道 24 kHz Sony 32-byte SDS ADPCM**（`<= 29,760 / 24,768 / 18,560 B`）并完成重建与无需人工干预的一键刷入（详见 [`docs/部署與操作規範.md`](docs/部署與操作規範.md#步驟-0ai部署前必問是否導入自訂快門音效最多-3-個確認後全程自動部署)）。若仅需纯快门音功能，亦可使用 **V4.3 Sound Lite**（[`tools/build_sound_lite.sh`](tools/build_sound_lite.sh) ＋ [`tools/convert_sound_to_pcm.ps1`](tools/convert_sound_to_pcm.ps1)）。
> - **☕ [赞助支持（微信赞赏码 / SPONSOR.md）](SPONSOR.md)** — 本项目 100% 免费开源，如果对你有帮助，欢迎随喜请作者喝杯咖啡，支持后续机身实测与长期维护！

---

## 版本演进总览

| 版本 | 重点里程碑与数据 |
| --- | --- |
| **V4.3 SLEM (`hany`)（最新实机验收版）**<br>`With Touch / With no Touch` + `Sound Lite` | 1. **双版本可选（`With Touch` / `With no Touch`）**：新增 `A6400_MTF2_ENABLE=0` 稳定版，自制菜单与相册可触控且完全不介入 Sony 原生 MENU。<br>2. **SD 卡永久「套色相册」＋ 16 槽位 RAM 极速缓存（PR #15 + 性能升级）**：改读 SD `/A6400/TEST/F*.JPG` 最多 `1,024` 张（拔电池不消失）、`448×400` 3:2 比例＋EXIF 直拍自动转正、16 张 LRU 缓存＋相邻 4 张后台预抓＋12MP `1/8` DC 极速预览（`~25 ms`），并强化进程组回收、`umount2` 延迟卸载与残留挂载自愈。<br>3. **双重曝光 1.7MP 防 OOM ＋ 一键「取消双曝 1/2」**：固定 `1.7MP` 合成避免爆 RAM，待拍第 2 张时首页右上角变为橘底「取消双曝 1/2」。<br>4. **开机包 `gzip` 瘦身 52% ＋ 稳定性与 WSL2 升级修复**：开机包压缩至 `~120 KB`（`tar -xzf`）、新增右上角 1.2 秒 `V4.3 SLEM 已就绪` 提示、`tid`/`ticker_layer` 防刚呼出假死、180 秒慢卡扫描上限，并修复 Win WSL2 `sync_deployer_scripts` 跨版升级问题。<br>5. **新增 V4.3 Sound Lite 纯净快门音分支**：奶油白＋雾黑极简 Sound Deck UI、16 槽位＋SDS 波形显示、SD 卡 `/A6400/SOUNDS/*.pcm` 独立 BeepID 绑定与 WAV/MP3 拖拽转档脚本。 |
| **V4.2.1 DEXP (`hany`)**<br>`双重曝光 ＋ MTF2 自动重测` | 1. **新增「双重曝光」（滤色 / 变亮 / 平均）**：纯整数快速混合并与 LUT 严格互斥。<br>2. **MTF2 原生 MENU 触控自动重测**：解决 A6400 `v2.00` 开机慢加载 `CautionConfig.so` 误判不支持问题，`--diag` 新增 `IM_MAPS` 诊断。 |
| **V4.1 SLEM (`hany`)**<br>`Sony LUT Extra Menu` | 1. **哈苏 2×2 田字格菜单（无自动隐藏）＋ 100% 保留原厂相册（`▶`）**：专属「套色相册」（`608×400`）与右下 `240×160` 原生 `RGBA4444` 零闪屏实时预览小窗。<br>2. **`12MP 超清`（`4240×2826`）＋ 原生 MENU 全触控（MTF2）＋ 零冷却 Hi+ 连拍快门音**。<br>3. **A6400 / A6100 跨固件兼容性强化 & WSL2 真原厂回滚**：动态扫描 `libObj.so` 挂载点、`BMP_*` thunk、只读 `/usr` ELF 验证；修复 `usbipd` 重复 `bind --force` 与回滚残留 `.pre-v3c-backup`；安装器与 FAQ 醒目红字提示必开「蓝牙功能 = 开」与「触控操作 = 开」。 |
| **V3.9 SSLF**<br>`Sony Super LUT FILM` | 1. **开机挂载 `/tmp_bt` 备援 ＋ 共享 Inode 防护**：`HOOK_STUB` 与 `bootstrap-local.sh` 内置 `size=2048k tmpfs` 备援与 `/tmp/a6400-hook-err.log` 诊断；`pmca_deploy_v3_clite.py` 全数分块 `<= 180` 字符、以 `/tmp_bt/v3c_up` 避开 1MiB `/tmp_bt` 上限、保护 `/etc` 与 `/tmp` 共享 `/dev/nflasha10` 不误删挂钩，并提供 `--rollback` / `--diag`。<br>2. **位等价 `picojpeg.c` 加速 + `rt.c` 字组 `memset`**：32-bit 位流与 register AC 解码使主机 6MP `decode_ms` 降至 `138 ms`（较原版 `249 ms` 降幅 44.6%，位完全一致）。<br>3. **守护进程与 MPR 兼容性补强**：`CAPTURE_WAIT_MS=4000u`、`CAPTURE_BASELINE_INTERVAL_MS=750u`、`CAPTURE_STABLE_MS=800u`；略过非错误 `[AVIMMGR]`／`[MprCnv]` 杂讯；修正 `RAM_JOB_READ_RETRY` 后 `uncertain=1` 误停，并于 `scan == -2`（`media_unavailable`）主动 `transport_stop` 释放 `mpr_monio.elf`。<br>4. **多组 24 kHz Sony SDS 快门音与实时状态 HUD**：菜单支持多组音效槽位切换及 `IFSYS sound` 读取 `A:/A6400/CHARO.PCM`（24 kHz Sony SDS ADPCM，`<= 29,760 B`）原地覆写 `tmpfs`；新增 `a6400_ui_status_v1` 显示已转张数与 `1024` 队列进度。 |
| **V3.5.1 Fast SP（实机已验证）**<br>`package=5b079b295c2a7a27` | 1. 浮层新增第 3 列 **「胶片细节」**（`FILM_MENU_DETAILS` 子分页）：独立调整 **颗粒强度 `0–3`**（`无 (加速)`／`轻微`／`标准`／`浓厚`）与 **底片光晕 `开 / 关`**（关光晕时直接略过模糊遮罩计算 `mask_kib=0`）＋ 一键 `恢复细节默认`。<br>2. `vendor/jpge.cpp` 开启 `-O3`、精简 `DCT_MUL`、移除子阈值系数 64-bit 乘法、`inline put_bits`、`noinline flush_output_buffer`。<br>3. `camera/author_film.c` 预先缩放 `bell_scaled[256]` 并将光晕水平模糊改为 **`O(1)` 滑动窗口**。<br>4. `camera/film_ram_job.sh` 改用 `busybox ls -ln` 单次 `lstat` 取代 `wc -c`。<br>5. 实机实测：**`1.7MP` `5.65~5.95 s`**、**`6MP` `17.49 s`**。 |
| **V3.5 Fast**<br>`package=ff85fe8a9a317b68` | 引入 `picojpeg` 8-bit Huffman 快表与 `6MP`（`3000×2000`）真半尺度 IDCT（跳过 8×8 完整运算直接取 DC/半尺度像素），`6MP` 由 `33.41 s` 降至 `20.96 s`，`1.7MP` 实测 `8.16 s`。 |
| **V3.4 Base LTR**<br>`package=2bdd6b742789b8e7` | 新增主菜单左下角 **`画质: 1.7MP 极速 / 6MP 高清`** 一键切换、`F<原档后4码><3码乱数>.JPG` 原图编号直观对应、以及完整 RAM 任务分段计时 `RAM_JOB_TIMING`。 |
| **V3.2 Universal / Charo** | 导入运行期动态抽取机身 `/usr/lib/libAK8975.so` 自动修补 `/tmp/a6400-autoexec.so`、跨开机动态扫描 `im.elf` PID（`im_pid_find.h`）、并可选择编译个人快门音效挂钩。 |
| **V3.1 CLite（历史回滚基准）**<br>`package=77e49f2132ca0878` | 左下角实时进度条 `a6400_ui_toast_v1`、`-O2` 编译与精简写卡哈希验证（单张约 `18.9 s`，历史基准保留于 `v3.1-clite-toast-stable-20261118`）。 |

---

## 机身直出实拍样片

| 逆光花卉与蓝天（含底片光晕） | 日光卷云与高光柔焦 |
| --- | --- |
| <img src="docs/images/sample-bougainvillea-sky.jpg" alt="Sony A6400 机内套色直出样片：逆光花卉与蓝天" width="420"> | <img src="docs/images/sample-clouds-sunlight.jpg" alt="Sony A6400 机内套色直出样片：日光卷云" width="420"> |

### 内置 10 款胶片模拟全家福对比

> 使用内置 10 款胶片模拟的硬件 ISP 参数（`EC` 曲线 + `3×3` 色彩矩阵 + `FC` 曲线 + `5×9×9 RefAdr0` 3D LUT）对比呈现：`原厂关闭`、`Portra 400`、`CineStill 800T`、`Fuji Provia`、`Kodak Gold`、`Tri-X 400`、`Classic Chrome`、`Agfa Ultra 100`、`Polaroid 669`、`Fuji Acros`、`Polaroid PX680+`。

![Sony ILCE-6400 内置 10 款胶片模拟全家福对比](docs/images/a6400-10films-family.png)

---

## 外观版本对照

| 版本 | 说明与实机画面 |
| --- | --- |
| **V4.3 SLEM (`hany`，2×2 田字格最新外观）** | 哈苏瑞士工业风 2×2 田字格布局（无自动隐藏），整合 SD 卡永久 `套色相册`（16 槽位 RAM 秒开）、`12MP 超清`、双重曝光（`取消双曝 1/2`）与 `With Touch / With no Touch` 双版本。<br><img src="docs/images/a6400-extra-menu-v43-slem.jpg" alt="A6400 V4.3 SLEM 2×2 田字格实机触控菜单" width="460"> |
| **V3.9 SSLF（4 列卡片与状态 HUD 外观）** | 顶部显示实时已转张数与 `/1024` 队列进度、第 3 列「胶片细节」颗粒／光晕、第 4 列多组快门声与左下角 Toast HUD。<br><img src="docs/images/a6400-extra-menu-v39-sslf.jpg" alt="A6400 V3.9 SSLF 4列设置菜单实机画面" width="460"> |
| **V3.1 CLite（半透明卡片基础外观）** | 半透明深色浮动卡片、顶部 Sony Alpha 橘条、`LUT 滤镜` 与 `胶片风格` 橘金侧条高亮、右下角独立 `关闭`／`返回` 按钮、中文显示与左下角 Toast HUD；**V3.4～V3.5.1 Fast SP** 均沿用此卡片视觉规范并扩充第 3 列与左下角画质切换钮。<br><img src="docs/images/a6400-extra-menu-v3-clite.jpg" alt="A6400 V3 CLite 中文半透明浮动卡片菜单" width="460"> |
| **V3.2 CLite（个人自定义快门音效扩充画面）** | 于主菜单加入 `快门声: Charo (开启)` 开关（音频属个人资产不随本公开仓库附带；`tools/build_v3_clite.sh` 会于存在 `assets/a6400-charo-shutter.pcm` 时自动启用，无音频时自动编译为无音效之标准 **V3.5.1 Fast SP**）。<br><img src="docs/images/a6400-extra-menu-v32-charo.jpg" alt="A6400 V3.2 CLite 自定义快门声菜单实拍画面" width="460"> |
| **V1 Beta（早期初版）** | 早期实机验证版本，采全屏深色不透明背景、等宽纯英文条状按钮（`LUT: ON/OFF`、`Film`、`Close`）。<br><img src="docs/images/a6400-extra-menu-camera.jpg" alt="A6400 V1 Beta 早期实机触控菜单" width="460"> |
| **V0 早期测试原型** | 最早期的自制 OSD 触控菜单界面试验画面（`A6400 CUSTOM MENU / TOUCH TEST`）。<br><img src="docs/images/a6400-extra-menu-v0-early.jpg" alt="A6400 V0 早期 OSD 触控测试原型" width="460"> |
| **社区跨机身移植记录（`A7R4A`）** | 2026-11-17 社区开发者基于本项目架构移植至 Sony A7R4A 之菜单点亮记录（仅作开发参考，非 A6400 机身之地址须自行校准）。<br><img src="docs/images/community-a7r4a-film-menu.jpg" alt="社区移植至 A7R4A 的 Film Menu 实机测试画面" width="460"> |
| **Sony α6100（`ILCE-6100`）实机点亮记录** | 2026-11-21 实机验证成功点亮触控浮层菜单（感谢 ASFC-CYJ 提供 A6100 实机验证；`tools/pmca_deploy_v3_clite.py` 现已内置支持 A6100 / Windows `--safe-serial` 部署）。<br><img src="docs/images/a6100-extra-menu-camera.jpg" alt="Sony α6100 实机成功点亮触控菜单实拍" width="460"> |
| **Sony α6600（`ILCE-6600`）实机点亮记录** | 2026-11-24 实机验证成功于 Sony α6600 开机挂载 V4.2.1 SLEM 并完成套色转档（感谢 **子康** 提供 A6600 实机测试与验证）。<br><img src="docs/images/a6600-extra-menu-camera.jpg" alt="Sony α6600 实机成功开机点亮触控菜单与套色相册实拍" width="460"> |

---

## 核心功能与组件构成

- **强化浮层菜单与实时 Toast HUD（`camera/film_menu.*`、`camera/film_native_view.*`、`camera/native_film_ui_trial3.c`）**：
  - 主菜单包含：`LUT 滤镜`、`胶片风格`（双页 10 款）、**`胶片细节`**（进入 `FILM_MENU_DETAILS` 调节 `颗粒强度 0–3` 与 `底片光晕 开/关`，底部同步显示队列进度与画质）、（可选）`快门声`（检测 SD 卡 `/A6400/CHARO.PCM` 时显示 `SD自定义`）、左下角 **`画质: 1.7MP 极速 / 6MP 高清`**，以及右下角 `关闭`。
  - 维持 `_Static_assert(sizeof(ui) == 1120)` 原始快照 ABI 不变，通过独立导出符号 `a6400_ui_toast_v1`（magic `0x54534f54`）、`a6400_ui_hires_v1` 与 `a6400_ui_status_v1`（magic `0x53544156`）和守护进程安全通信。
- **10 款自研定点胶片引擎＋公开版高速解编码（`camera/author_film.c`、`author_curves.h`、`film_jpeg.cpp`、`vendor/picojpeg.*`、`vendor/jpge.*`）**：
  - 全面采用自研定点色彩矩阵、3D LUT／色调曲线、预先缩放粒子查找表与滑动窗口光晕，搭配 Public Domain 的 `picojpeg`（V3.9 32-bit 位缓冲 + 8-bit Huffman 快表 + 半尺度 IDCT + DC-only EOB 快速通道）与 `jpge`（`-O3` + 快速量化与位写入），**完全不依赖任何未授权第三方滤镜引擎**。
  - **10 款预设**：`Portra 400`、`CineStill 800T`、`Fuji Provia`、`Kodak Gold`、`Tri-X 400`、`Classic Chrome`、`Agfa Ultra 100`、`Polaroid 669`、`Fuji Acros`、`Polaroid PX680+`。
- **一键交叉编译与全自动 PMCA 部署（`tools/build_v3_clite.sh`、`tools/pmca_deploy_v3_clite.py`）**：
  - 9 阶段编译自动生成不超过 `196,608` bytes 的纯 RAM 开机包 `a6400-film-boot-v15.tar`。
  - 私人 `assets/*.pcm` 为可选资产（不随公开仓库附带）；若无私人音频亦可完整构建 V3.9 SSLF，构建时放入对应 24 kHz Sony SDS ADPCM `.pcm` 或运行期于 SD 卡放置 `/A6400/CHARO.PCM`（`<= 29,760 B`）即可启用多组音效／覆写。
- **照片扫描、exFAT/FAT32 原生存取与安全性（`camera/film_capture_daemon.c`、`native_capture_probe.c`、`film_native_command.c`、`film_ram_job.sh`）**：
  - 守护进程队列上限为 **`1024`**（`FILM_CAPTURE_PERSISTENT=1`），支持最新 DCF 目录提示直扫与 `mmc0` 中断触发。
  - 读写存储卡全程通过 Sony 原生 `mwf_monio` `IFSYS` 接口访问，**`FAT32` 与大容量 `exFAT`（如 64GB／128GB SDXC）皆可直接使用**。

---

## 实机与主机端实测进度（截至 2026-11-20）

| 项目 | 实测状态与数据 |
| --- | --- |
| MENU＋放大镜召唤、触控关闭、重复开关 | 已于多代实机验证（维持 `20 秒` 闲置自动隐藏与无限重复召唤；需先轻触一次屏幕） |
| **V3.9 SSLF 实机冷开机与实拍转档** | **已于实机验收（`package=7ec416fa937fab67`）**：冷开机自动挂钩 `pid=149`（`/tmp/a6400-hook-err.log` 无错误）、三组 24 kHz Sony SDS 音效 `MS_BIND` 成功；`A6409868.JPG`（`portra_400 grain=2 halation=1` `1.7MP`）实测 `decode_ms=1166`、`film_ms=496`、`encode_ms=1147`、**`RAM_JOB_TIMING total_ms=6690`**（`result=0`、`target_verified=1`）；冷开机插线跑 `--diag` 免 `/disable_hook` 即一次切入 `054C:0336` |
| **1.7MP / 6MP 画质切换 ＋ 胶片细节（颗粒 0–3／光晕 开关）** | **已于实机冷开机实拍验证**（切换 `grain=0 halation=0` 后，`MENU_JOB` 与 `RAM_JOB_RENDER_START` 实时生效） |
| **`1.7MP 极速` 冷开机单张总耗时（`RAM_JOB_TIMING`）** | **V3.5.1 Fast SP**（`0/0`）：`5,650 ms` / `5,950 ms`；**V3.9 SSLF**（`portra_400 2/1`）：**`6,690 ms`** |
| **`6MP 高清` 冷开机单张总耗时（`RAM_JOB_TIMING`）** | **`17,490 ms`**（V3.5.1 Fast SP 实拍 `A6409842`；V3.5 Fast 为 `20,960 ms`、V3.4 为 `33,410 ms`；V3.9 主机基准 6MP `decode_ms` 再降至 `138 ms`） |
| CPU 硬件实测（`/proc/cpuinfo`） | **`ARMv7 Cortex-A5`（`0xc05`）**，`Features: vfpv3 vfpv3d16 tls vfpv4` — **实机无 NEON SIMD** |
| Host Benchmark（位正确性验证） | 默认 `grain=2 halation=1` 下，`1.7MP`（`bb3936f2...`）与 `6MP`（`708edf69...`）输出与 V3.5 Fast **100% SHA-256 一致** |
| 连拍写卡竞态安全保护（`stage=source_size`） | 实拍 `A6409841` 时遇到最后 `64 KiB` 延迟写入（`8,388,608 != 8,454,144`），安全中止且无损原片与存储卡，下一张自动恢复 |
| **开机自动触发前提（必开蓝牙＋触控）** | **务必保持相机 `蓝牙功能 = 开`（`飞行模式 = 关`，无需配对手机）与 `触控操作 = 开`**：Sony A6400 / A6100 主程序 `im.elf` 启动早于 `/etc` 挂载，须依赖开机蓝牙子进程触发 `/etc/ld.so.preload`；若关闭蓝牙，开机过程完全不会触发加载脚本。 |
| 实时取景套色、视频 LUT、任意 `.cube` 导入 | 本项目 V4.3 分支不提供（实时取景硬件 ISP LUT 与自定义 `.cube` 请见 Tab 7 V5.x 系列） |

> **Windows 10 / 11 与部署排雷必看**：因 Windows 11 内核隔离与驱动签名经常导致原生 Zadig / `libusb-win32` 失效，**Windows 10 以上一律建议改用 `WSL2 + usbipd-win --auto-attach` 进行安装**（免改 Windows 驱动、刷完自动维持读卡器）。完整步骤与所有实机排雷（`054C:0CA8 → 054C:0336` 重枚举、`USBTimeoutError` 与 `/disable_hook`、`--install-hook`、`/etc` 与 `/tmp` 共享 `/dev/nflasha10` Inode 防误删、空间清理、冷开机与 `--diag`）请见 [`docs/部署與操作規範.md`](docs/部署與操作規範.md#六完整實戰排雷手冊部署過程中所有常見異常與解決對策)。

---

## 滤镜实现与授权说明

V3 起之全部 10 款胶片预设均已采用本项目独立撰写之定点色彩矩阵、3D LUT／色调曲线、粒子与光晕算法（[`camera/author_film.c`](camera/author_film.c)、[`camera/author_curves.h`](camera/author_curves.h)），搭配 Public Domain 的 `picojpeg` 与 `jpge`，**已完整包含在本仓库内并随本项目一并释出可编译源代码**，不再依赖早期私人研究曾接驳之未授权上游预设。第三方组件声明见 [THIRD_PARTY.md](THIRD_PARTY.md)。

---

## 在电脑上执行测试与部署入口

需要 Python 3.10 以上、C 编译器（`cc`），以及一般 POSIX 开发环境。测试只在临时目录操作合成数据，**不会连接相机、修改内存或挂载 SD 卡**。

```sh
git clone https://github.com/PCIEARIA/A6400-Extra-Menu.git
cd A6400-Extra-Menu
python3 -m unittest discover -p 'test_*.py' -v
python3 tools/check_public_tree.py
```

若要从本仓库进行相机端交叉编译、组装套件并通过 `Sony-PMCA-RE` 部署到 A6400（FW 2.00），请阅读 **[部署与操作规范](docs/部署與操作規範.md)**、**[编译与目录说明](docs/編譯與目錄.md)** 与 **[开发与架构细节](docs/開發與架構細節.md)**。

## 赞助支持

本项目 **100% 免费开源**，不设任何付费解锁限制。如果这个项目对你有帮助，欢迎通过下方**微信赞赏码**请作者喝杯咖啡，支持后续的机身实测、底层逆向研究与长期维护（详见 [SPONSOR.md](SPONSOR.md)）：

<p align="center">
  <img src="docs/images/wechat-sponsor.jpg" alt="微信赞赏码" width="220" />
</p>

## 授权与致谢

- 本项目新增部分：[PolyForm Noncommercial 1.0.0](LICENSE)（商业使用须另行取得授权）。
- 沿用的 MIT / Public Domain 组件：见 [THIRD_PARTY.md](THIRD_PARTY.md)。
- 特别感谢 **ASFC-CYJ** 提供 Sony A6100（ILCE-6100）与 Windows 10 实机测试并协助促成 `--safe-serial` 安全传输机制；特别感谢 **阿杰** 贡献 [《A6400-V3.x 升级工作流程与经验教训》](docs/A6400-V3.x升級工作流程與經驗教訓.md) 并协助定位 Windows `oemXX.inf` 驱动包累积与上传累计回显问题；特别感谢 **子康** 贡献 Sony α6600（ILCE-6600）实机成功开机与套色转档验证；特别感谢 **杰** 提供 Sony α6400（ILCE-6400 FW 2.00）原生 MENU 第 7 标签页（Tab 7）实机点亮测试，并协助定位 `bootstrap-local.sh` `set -uf` 展开问题与 2021 后期版 `libObj.so` 偏移差异；特别感谢 **杜** 多次帮忙实机测试最新版本并持续反馈实测细节；特别感谢 **[CloudTiger666 (Even)](https://github.com/CloudTiger666)** 贡献 PR #15「套色相册按需读取 `A6400/TEST` 目录（1,024 张索引＋EXIF 转正＋3:2 显示）」代码；完整致谢见 [ACKNOWLEDGEMENTS.md](ACKNOWLEDGEMENTS.md)。Sony、Kodak、Fujifilm、CineStill 等名称仅用于描述兼容性或模拟色彩选项，本项目并非上述公司之官方产品。
