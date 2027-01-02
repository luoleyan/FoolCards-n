<div align="center">

<a href="#实机画廊">
  <img src="docs/assets/readme-hero-banner.svg" alt="FoolCards-n · Fate Theater Hero Banner" width="100%" />
</a>

<br/>

<img src="docs/assets/readme-badges.svg" alt="FoolCards-n Release, Engine, Performance, Gates and MIT License Badges" width="100%" />

<p>
  <a href="#下载即玩"><strong>📥 下载即玩</strong></a> &nbsp;·&nbsp;
  <a href="#实机画廊"><strong>✨ 实机画廊</strong></a> &nbsp;·&nbsp;
  <a href="#核心特性与玩法设计"><strong>🃏 核心玩法</strong></a> &nbsp;·&nbsp;
  <a href="#性能与内存实测"><strong>⚡ 性能实测</strong></a> &nbsp;·&nbsp;
  <a href="#系统架构"><strong>🏗️ 系统架构</strong></a> &nbsp;·&nbsp;
  <a href="#品牌视觉与桌面图标"><strong>🎨 图标与启动屏</strong></a> &nbsp;·&nbsp;
  <a href="#快速构建与运行"><strong>🚀 快速构建</strong></a> &nbsp;·&nbsp;
  <a href="#文档中心"><strong>📚 文档中心</strong></a>
</p>

</div>

> [!NOTE]
> **FoolCards-n（愚者牌 · N Edition）** 是基于 **Unreal Engine 5.9（纯 C++20 规则核心 + Slate/UMG）** 与 **Blender 5.3** 实景资产管线打造的单人离线 2.5D 策略卡牌游戏。当前公开正式发行版为 **[`v1.3.0-rc1`](https://github.com/luoleyan/FoolCards-n/releases/tag/v1.3.0-rc1)**；源码最新已验收候选迭代 **`v1.4.0-rc1`**（本地已验收、待发布 Release）在严格冻结 `G0 v1.0` 经典对战规则与 **`0` 新增着色器/PSO** 的前提下，新增 **6 大确定性命运试炼（0–18★）、4 步实战导览 `[G]`、手牌 3 档排序 `[S]`、成牌与大小王实时替身徽标、5×2 一屏零滚动图鉴、战局 5 档回合筛选 `[L]`、`FR-021` 3 套动态键位预设与音效试听、陈列室进度条与自动缓转 `[A]`、10 项视觉与 3D 动效精修、XInput 双马达力反馈/摇杆操控、低配核显 3 档品质预设及商业数字签名管线**，已完成 **`14 / 14` UE 自动化回归、双分辨率 25 幕（50 张截图）全流程深度走查（6 项闭环）、独显 `730–752 FPS`（1080p）与实机 2-CU 核显 `106–115 FPS`（720p）独立包性能验收**。

<p align="center"><img src="docs/assets/divider-fate-gold.svg" alt="" width="100%" /></p>

## 📥 下载即玩

> 面向 Windows 10 / 11（64 位 · DirectX 12 SM6）的最新公开 **Win64 Shipping** 正式发行包位于 **[GitHub Releases (`v1.3.0-rc1`)](https://github.com/luoleyan/FoolCards-n/releases/tag/v1.3.0-rc1)**，剔除全部调试符号与 `.pdb`（解压后仅 29 个含说明文件 / `445.93 MB`），单人离线零联网开玩（`v1.4.0-rc1` 已于本地完成全量验收，待授权后构建并发布新安装包）。

| 发行资产 | 大小 | SHA-256（前 16 位） | 说明 |
| --- | ---: | --- | --- |
| **[FoolCards-n-v1.3.0-rc1-Windows-x64-Setup.exe](https://github.com/luoleyan/FoolCards-n/releases/download/v1.3.0-rc1/FoolCards-n-v1.3.0-rc1-Windows-x64-Setup.exe)** | `295.28 MB` | `ecd820c1a3fe394c` | **推荐 · 图形化安装向导**：命运剧场主题界面、免管理员权限安装、桌面/开始菜单快捷方式与 Windows 应用一键卸载 |
| **[FoolCards-n-v1.3.0-rc1-Windows-x64-Portable.zip](https://github.com/luoleyan/FoolCards-n/releases/download/v1.3.0-rc1/FoolCards-n-v1.3.0-rc1-Windows-x64-Portable.zip)** | `295.06 MB` | `b76e4d593944ec71` | **免安装便携版**：解压至任意目录，双击 `FoolCardsN.exe` 即可运行 |
| **[SHA256SUMS.txt](https://github.com/luoleyan/FoolCards-n/releases/download/v1.3.0-rc1/SHA256SUMS.txt)** | `227 B` | — | 完整 SHA-256 校验值清单 |

<p align="center"><img src="docs/assets/divider-fate-gold.svg" alt="" width="100%" /></p>

## ✨ 实机画廊

> 以下画面均直接采集自脱离编辑器运行的 Windows 独立打包成品 `Packaged/Windows/FoolCardsN.exe`（Direct3D 12 SM6 · 1000 nit HDR 管线）。

<table>
  <tr>
    <td width="50%" align="center">
      <img src="docs/assets/screenshots/showcase_main_menu.jpg" alt="主菜单 2.5D 命运剧场牌桌" width="100%" /><br/>
      <sub><strong>主菜单 · 2.5D 命运剧场</strong> — 3D 徽章光环、饰金玻璃卡、5 张随光微倾的 Blender 悬浮塔罗卡与单 DC 星尘</sub>
    </td>
    <td width="50%" align="center">
      <img src="docs/assets/screenshots/showcase_battle_fullboard.jpg" alt="三场地 26 张同屏卡牌实时预演对局" width="100%" /><br/>
      <sub><strong>三场地策略对局（第 4 回合满桌面 26 卡）</strong> — 实时只读落点增分预演、三路场地效果与 4/4 满场提示</sub>
    </td>
  </tr>
  <tr>
    <td width="50%" align="center">
      <img src="docs/assets/screenshots/showcase_deck_tracker.jpg" alt="54 张共享牌库隐私安全追踪器" width="100%" /><br/>
      <sub><strong>54 张共享牌库追踪器 <code>[D]</code></strong> — 亮卡显示未知池，暗卡标注已公开牌，严格禁止泄露对手未揭示底牌</sub>
    </td>
    <td width="50%" align="center">
      <img src="docs/assets/screenshots/showcase_match_result.jpg" alt="三场地双王替代表注与逐项可复核结算" width="100%" /><br/>
      <sub><strong>可复核对局结算页</strong> — 同屏核对双方明牌投入、牌型/点数/特殊加成与大小王替代注记（如 <code>[小王 → 权杖9]</code>）</sub>
    </td>
  </tr>
  <tr>
    <td width="50%" align="center">
      <img src="docs/assets/screenshots/06_card_showroom.jpg" alt="v1.1 全套 55 张原创塔罗 3D 交互陈列室" width="100%" /><br/>
      <sub><strong>v1.1 全套 55 张 3D 塔罗陈列室 <code>[C]</code></strong> — 左侧 6 组花色筛选与生涯投入统计，右侧实景 3D 塔罗卡支持鼠标微倾光照与 <code>[F]</code> 180° 翻转卡背</sub>
    </td>
    <td width="50%" align="center">
      <img src="docs/assets/screenshots/07_career_vault.jpg" alt="v1.1 愚者生涯档案与 20 局同种子一键复盘库" width="100%" /><br/>
      <sub><strong>v1.1 愚者生涯档案与复盘库 <code>[V]</code></strong> — 本地持久化胜率、三档 AI 战绩、8 项命运成就、10 大牌型点亮图鉴与 20 局同种子一键复盘</sub>
    </td>
  </tr>
</table>

<p align="center"><img src="docs/assets/divider-fate-gold.svg" alt="" width="100%" /></p>

## 🃏 核心特性与玩法设计

<table>
  <tr>
    <td width="50%" valign="top">
      <h4>⚖️ 纯 C++20 权威规则核心（G0 v1.0 冻结）</h4>
      <ul>
        <li><strong>单一共享 54 张塔罗牌库</strong>：4 花色 × 13 点 + 大小王，无放回严格守恒。</li>
        <li><strong>4 回合三场地多数胜</strong>：每场地 2 张公共牌 + 每方最多 4 张，提交前可随时撤回，换牌公开入弃牌堆。</li>
        <li><strong>全维度确定性裁决</strong>：10 种冻结牌型、短牌型边界与大小王无重复通配，同分按既定字典序唯一决定结果。</li>
      </ul>
    </td>
    <td width="50%" valign="top">
      <h4>🧠 三档合法视野离线 AI（AT-12 零作弊）</h4>
      <ul>
        <li><strong>休闲 / 标准 / 专家三档分层</strong>：1,800 局压测 <code>0</code> 非法行动，胜率梯队清晰（标准对休闲 <code>82.3%</code>、专家对标准 <code>61.7%</code>）。</li>
        <li><strong>严格隐藏信息隔离</strong>：AI 仅读取 <code>FAIObservationView</code>，替换玩家底牌或重排剩余牌库时决策完全不可区分。</li>
        <li><strong>固定种子复现</strong>：支持主菜单输入测试种子精确复现任意牌局与场地效果组合。</li>
      </ul>
    </td>
  </tr>
  <tr>
    <td width="50%" valign="top">
      <h4>✨ 零开销 3D 实景、3 主题联动与 10 项精修</h4>
      <ul>
        <li><strong>Blender 5.3 原创 3D 资产</strong>：5 套厘米级精度牌桌/卡牌/发牌盒/底座网格 + 55 张原创塔罗卡面 + 13 条 48 kHz 音频。</li>
        <li><strong>3 套 UI+3D 全联动光影主题</strong>：<code>午夜青金 / 绯红歌剧 / 翠玉星殿</code> 实时切换，连同弹窗遮罩、输入底色、目标路相机微倾、揭晓彗星流与 48 实例 1-DC 星尘完全统一（0 新增 PSO）。</li>
        <li><strong>博物馆级 Art-Deco 精修</strong>：双线冠带弹窗、5×2 一屏零滚动牌型图鉴、我方 4 对称空槽、手牌悬停避让分流、落子涟漪/反超流光与结算双星冠。</li>
      </ul>
    </td>
    <td width="50%" valign="top">
      <h4>♿ 命运试炼、深度操控、核显分级与 HDR</h4>
      <ul>
        <li><strong>命运试炼与实战导览</strong>：6 大固定种子试炼剧本（0–18★ 本地评星）、<code>[G]</code> 4 步互动导览条、手牌 3 档排序 <code>[S]</code>、成牌与大小王实时替身徽标、结算对比条与 5 档战局筛选 <code>[L]</code>。</li>
        <li><strong>全方式操控自定义</strong>：<code>FR-021</code> 3 套动态键位预设（<code>QWE / ASD / UIO</code>）、拖拽弧线、右键放大镜、XInput 双马达力反馈与左摇杆/<code>LT/RT/L3</code> 导航。</li>
        <li><strong>核显分级 &amp; 1000 nit HDR</strong>：新增 <code>极速核显 / 剧场均衡 / 旗舰光影</code> 3 档画质（2-CU 核显 720p 实测 <code>106–115 FPS</code>），并内置原生 HDR 与无障碍双提示。</li>
      </ul>
    </td>
  </tr>
</table>

<details>
<summary><strong>📖 展开查看：10 种冻结牌型分值 &amp; 8 条冻结场地效果速览</strong></summary>

<br/>

| 牌型（中文名） | 构成说明 | 牌型加分 |
| --- | --- | ---: |
| **完美同色序列**（Perfect Same-Suit Straight） | 固定 5 张同花色 `10-J-Q-K-A`（不受缩减效果影响） | `+150` |
| **完美序列**（Perfect Straight） | 固定 5 张任意花色 `10-J-Q-K-A`（不受缩减效果影响） | `+135` |
| **同色序列**（Same-Suit Straight） | 5 张同花色连续（`EFF_STRAIGHT_4` 下为 4 张，含 `J-Q-K-A`） | `+120` |
| **四骑士**（Four of a Kind） | 4 张同点数（短牌型 4 张起判） | `+80` |
| **同色**（Flush） | 5 张同花色（`EFF_FLUSH_4` 下为 4 张） | `+60` |
| **序列**（Straight） | 5 张连续点数（`EFF_STRAIGHT_4` 下为 4 张，禁跨 A 回绕） | `+60` |
| **满座**（Full House） | 三贤者 + 偶星（`3+2`，固定 5 张） | `+55` |
| **三贤者**（Three of a Kind） | 3 张同点数（短牌型 3 张起判） | `+30` |
| **双偶星**（Two Pair） | 两组不同点数对子（短牌型 4 张起判） | `+30` |
| **偶星**（One Pair） | 一组同点数对子（短牌型 2 张起判） | `+15` |

| 效果 ID | 名称 | 效果摘要（第 1/2/3 回合开始依次揭晓左/中/右场） |
| --- | --- | --- |
| `EFF_STRAIGHT_4` | 简短星轨 | 序列与同色序列仅需 4 张组成（不含完美序列） |
| `EFF_FLUSH_4` | 聚色星阵 | 同色仅需 4 张组成（不影响同色序列） |
| `EFF_COURT_BONUS` | 宫廷加冕 | 本场我方/公共池内每张实体 `J / Q / K` 额外 `+15` 分 |
| `EFF_SUIT_SWORDS` | 宝剑共鸣 | 本场内每张实体宝剑（`◆`）牌额外 `+15` 分 |
| `EFF_SUIT_CUPS` | 奖杯共鸣 | 本场内每张实体奖杯（`♥`）牌额外 `+15` 分 |
| `EFF_PAIR_FAMILY_BONUS` | 贤者礼赞 | 本场最高牌型为偶星 / 双偶星 / 三贤者时额外 `+20` 分 |
| `EFF_EXTRA_PLAY` | 疾速落子 | 揭晓后首次向本场投牌，当回合出牌上限 `+1`（全对局限 1 次，撤回可收回） |
| `EFF_EXTRA_SWAP` | 命运再铸 | 本场揭晓时双方各获 `+2` 次换牌次数（上限 7 次） |

</details>

<details>
<summary><strong>⌨️ 展开查看：完整键鼠与 P1 键盘快捷键对照表</strong></summary>

<br/>

| 界面 | 按键 | 操作说明 |
| --- | --- | --- |
| 主菜单 | `Enter` / `T` / `P` / `G` / `C` / `V` / `H` | 开始单人对局 / 今日命运挑战 / **命运试炼（0–18★）** / **4 步新手导览** / 55 卡 3D 陈列室 / 生涯档案 / 牌型图鉴；右上 3 色圆点直切主题 |
| 陈列室 | `←` / `→` / `A` / `F` / `Esc` | 切换上下张卡牌 / **3D 展台自动缓转** / 180° 翻转卡背 / 返回主菜单（另支持 `已上场` 筛选与 `X/54` 收集进度） |
| 对局中 | `1` – `7` / `S` / 拖拽 | 选定手牌（同步预演、`★ 最佳增量` 与悬停分流）/ **手牌 3 档纯表现排序** / 拖出金色贝塞尔弧线直投场地 |
| 对局中 | `Q` / `W` / `E`（可切换 `ASD` / `UIO`） | 将已选手牌暂存投入 **左场（星月庭）/ 中场（潮汐庭）/ 右场（赤曜庭）**（支持设置页 3 套动态键位预设） |
| 对局中 | `Z` / `R` / `G` / 右键 | 撤回暂存 / 换牌（不可撤回）/ 开关 4 步实战导览条 / 任意卡牌右键弹出详览放大镜 |
| 对局中 | `Space` | 提交本回合出牌并同步摊牌结算（空过时弹出二次确认） |
| 对局中 | `D` / `L` / `H` / `Esc` | 54 卡追踪器（点击左侧未知余量微卡亦可直达）/ **战局公开记录（5 档回合筛选）** / 5×2 一屏牌型图鉴 / 暂停与系统设置（含图形品质、键位、音效试听与手柄震动） |
| 结算页 | `Enter` / `L` / `V` / `Esc` | 再来一局（或重战试炼）/ 直达战局公开记录 / 打开生涯与试炼档案 / 返回主菜单（支持一键复制 Markdown 战报） |
| 手柄 | `左摇杆/DPad` · `LB/RB` · `LT/RT` · `L3` · `A/B/X/Y` | 死区连发焦点导航 / 手牌与页签轮换 / **三路焦点切换** / **手牌排序** / 投牌・取消・撤回（陈列室自动旋转・结算战局记录）・图鉴，并支持双马达力反馈 |

</details>

<p align="center"><img src="docs/assets/divider-fate-gold.svg" alt="" width="100%" /></p>

## ⚡ 性能与内存实测

<div align="center">
  <img src="docs/assets/readme-perf-card.svg" alt="FoolCards-n v1.4.0-rc1 1080p 730–752 FPS、实机 2-CU 核显 720p 106–115 FPS 与 5 局零泄漏内存遥测卡片" width="100%" />
</div>

> [!TIP]
> 在保持原生 1000 nit HDR、Blender 3D 牌桌、3 套全联动光影主题、10 项视觉与 3D 动效精修及单 Draw Call 48 枚星尘全部开启的前提下，终版 **`v1.4.0-rc1`** 独立包不仅在 RX 9070 XT 独显下跑出 **`730–752 FPS`（1080p）** 与 **`639–792 FPS`（720p）** 的新高记录、连续 5 局 GC 内存负增长（**`-8.32 MB`**），更在本机真实 **`2-CU / 485 MB VRAM` 入门核显（`AMD Radeon(TM) Graphics`）** 上启用 `极速核显` 达成 `1280×720` 全绿过检（**`105.9–114.6 FPS`**，`InstancedStaticMeshesWarnings=0`）。

<details>
<summary><strong>📊 展开查看：独显 + 实机 2-CU 核显双硬件基准、5 局内存与 1,800 局 AI 平衡压测明细</strong></summary>

<br/>

#### 1. `v1.4.0-rc1` 终版独立打包双硬件实测（宿主：`Win11 26H2 · Ryzen 7 9800X3D · 31.1 GB RAM · DX12 SM6`）

| 硬件与档位 | 分辨率 | 进局延迟（`≤3000 ms`） | `S1` 主菜单（`≥60 / 1% ≥45`） | `S2` 满桌面 26 卡（`≥60 / ≥45`） | `S3` 12 次结算峰值（`≥55 / Max ≤50 ms`） | `S4` 54 卡弹窗切屏（`≥60 / ≥45`） | 连续 5 局 GC 内存变化（`≤32 MB`） |
| --- | --- | ---: | --- | --- | --- | --- | --- |
| **RX 9070 XT（旗舰）** | **`1920×1080`** | **`13.68 ms`** | `751.92 FPS` / 1% `431.74` | `749.65 FPS` / 1% `374.54`（Max `5.96 ms`） | `730.03 FPS` / Max `45.99 ms` | `741.73 FPS` / 1% `288.83` | `866.67 → 858.35 MB` (**`-8.32 MB`**) |
| **RX 9070 XT（旗舰）** | **`1280×720`** | **`12.26 ms`** | `791.99 FPS` / 1% `408.29` | `788.53 FPS` / 1% `347.26`（Max `6.92 ms`） | `717.79 FPS` / Max `44.03 ms` | `638.99 FPS` / 1% `210.00` | `832.23 → 825.16 MB` (**`-7.07 MB`**) |
| **2-CU 核显（极速）** | **`1280×720`** | **`26.67 ms`** | `114.60 FPS` / 1% `82.80` | `107.24 FPS` / 1% `79.29`（Max `19.10 ms`） | `111.11 FPS` / Max `49.13 ms` | `105.85 FPS` / 1% `80.63` | `1591.36 → 1585.86 MB` (**`-5.50 MB`**) |

> 注：该超入门级 `2-CU / 485 MB VRAM` 核显在 `1920×1080 + 极速核显` 下亦可稳定流畅运行于 `51.4–61.7 FPS`（`Max Hitch 44.27 ms`、内存 `-4.95 MB`），因未达 60 FPS 桌面级门禁，故对超低配核显机明确推荐 `1280×720 + 极速核显`。

#### 2. M5 三档合法视野 AI 蒙特卡洛压测（1,800 局 · `0` 非法行动 · `0` 守恒失败）

| 对阵组合（各 300 局固定种子） | 胜率表现 | 场均总分对比 |
| --- | --- | --- |
| `Standard` vs `Casual` | **`82.33%`** vs `17.67%` | `256.07` vs `208.01` |
| `Master` vs `Standard`（正/反换位） | **`61.67%`** / **`61.33%`** | `274.4` vs `257.7` |
| `Master` vs `Casual` | **`87.00%`** vs `13.00%` | `275.32` vs `207.65` |
| `Standard` vs `Standard`（对称基线） | `49.00%` vs `51.00%` | 零先后手偏置 |

#### 3. M1–M6 全阶段质量门禁闭环

| 门禁 | 覆盖范围 | 结论 |
| --- | --- | --- |
| **G0** | 15 项核心玩法、计分、大小王、8 场地效果与性能规格冻结 | **Passed (15/15)** |
| **G2** | 纯 C++20 规则核心（21/21 `/W4 /WX`）+ UE 自动化边界套件 | **Passed** |
| **G3** | 可玩垂直切片、55 卡面图鉴与双分辨率实机走查 | **Passed** |
| **G1 / G4** | Blender 5.3 网格（误差 `0.00 cm`）、86 份资产、动效、音频与 HDR | **Passed** |
| **G5** | 三档 AI、8 效果正常/边界/失败用例与 0 重复音频触发守卫 | **Passed** |
| **G6** | `1.0.0-rc1` Windows 独立打包、烟雾重启、双分辨率基准与 9/9 回归 | **Passed** |
| **v1.1** | `v1.1.0-rc1` 55 卡 3D 陈列室、生涯与复盘库、SDF 精修、双端 17 幕走查、11/11 回归与 Win64 Shipping 发布 | **Passed & Released** |
| **v1.2** | `v1.2.0-rc1` 拖拽出牌、右键放大镜、`FR-021` 增强键盘与手柄导航、离线每日挑战、战报导出、4 档筛选与弃牌条、3 主题（12/12 回归与双端 19 幕走查） | **Passed & Merged** |
| **v1.3** | `v1.3.0-rc1` 3 主题 UI+3D 全联动、星盘双环、透底空心光框、4 珠条与未知余量栏、最佳增量与拖拽弧线、胜负变光、SDF 定制控件、`M_ArenaPlate` 修复、双端 22 幕走查（4 项闭环）与 Win64 Shipping 发布 | **Passed & Released** |
| **v1.4** | `v1.4.0-rc1` 6 大命运试炼（0–18★）、4 步导览、手牌排序与成牌/王替身徽标、5×2 一屏图鉴、3 套键位与音效试听、10 项零 PSO 精修、XInput 力反馈/摇杆、3 档核显品质（实机 2-CU 720p `106–115 FPS`）与商业签名管线；14/14 回归、双端 25 幕（50 图）深度走查与 6 项闭环 | **Passed · Local Uncommitted** |

</details>

<p align="center"><img src="docs/assets/divider-fate-gold.svg" alt="" width="100%" /></p>

## 🏗️ 系统架构

采用 **权威纯 C++20 规则核心与表现层严格解耦** 架构：UI、3D 牌桌与音频系统**零规则复制**，全部通过 `UFoolCardsMatchSubsystem` 读取只读视图并提交合法动作。

```mermaid
flowchart LR
    subgraph Core["纯 C++20 权威规则核心（零 UE 依赖 · 可独立编译测试）"]
        Engine["FMatchEngine\n54张守恒 / 4回合状态机 / 8效果"]
        Eval["FHandEvaluator\n10牌型 / 大小王无重复通配"]
        AI["FFoolCardsAI\n休闲 / 标准 / 专家 · 合法视野"]
        Engine --> Eval
        Engine -. "FAIObservationView\n(隐藏底牌与牌库序)" .-> AI
    end

    Sub["UFoolCardsMatchSubsystem\n权威桥接 · 只读落点预演 · 60s计时"]

    subgraph Present["表现、持久化与交互层（严格零规则计算）"]
        UI["UFoolCardsRootWidget\nSlate/UMG · 3主题SDF · 导览/排序/手柄/陈列室"]
        Stage["AFoolCardsTabletopStage\nBlender 3D牌桌 · 3套灯光 · 核显减负 · 1-DC星尘"]
        Audio["UFoolCardsAudioSubsystem\nBGM/12 SFX · 试听 · G5零重复触发守卫"]
        Settings["UFoolCardsSettingsSubsystem\n1000nit HDR · 3主题 · 3键位 · 3档核显 · 震动"]
        Career["UFoolCardsCareerSubsystem\n只读生涯 · 6大命运试炼(18★) · 每日挑战 · 20局复盘"]
    end

    Core <--> Sub
    Sub --> UI
    Sub --> Stage
    Sub --> Audio
    Sub -. "终局只读观察" .-> Career
    Career --> UI
    Settings --> UI
    Settings --> Stage
    Settings --> Audio
```

<details>
<summary><strong>🗂️ 展开查看：完整仓库目录结构与核心模块说明</strong></summary>

```text
FoolCards-n/
├── FoolCardsN.uproject                 # Unreal Engine 5.9 C++ 工程入口
├── LICENSE                             # MIT License 开源协议
├── Source/FoolCardsN/
│   ├── Public|Private/Rules/           # 纯 C++20 规则核心、牌型评估器、三档合法视野 AI、MatchSubsystem
│   ├── Public|Private/Scene/           # AFoolCardsTabletopStage（2.5D 牌桌、3D 卡池、1-DC 星尘与星屑爆发）
│   ├── Public|Private/UI/              # UFoolCardsRootWidget（纯 Slate/UMG 全流程、3 主题联动、拖拽/放大镜/SDF 定制控件）
│   ├── Public|Private/Audio/           # UFoolCardsAudioSubsystem（BGM/SFX 与 G5 防重复触发）
│   ├── Public|Private/Data/            # 55 张卡牌 DataAsset 与 Cooked 纹理加载服务
│   ├── Public|Private/Settings/        # 本地设置（HDR / 3 主题 / 3 键位 / 3 档核显 / 震动）与 v1.1–v1.4 生涯/命运试炼/每日挑战/20 局复盘子系统
│   ├── Public|Private/Framework/       # GameMode、PlayerController 与 M6 独立包独显/核显性能基准器
│   └── Private/Tests/                  # G2 / M3 / M4 / M5 / v1.1 / v1.2 / v1.4 自动化回归与 25 幕真机走查（共 14+1 套）
├── Packaging/                          # Sign-ReleaseArtifacts.ps1（商业 Authenticode SHA-256 + RFC 3161 签名与验签管线）
├── Content/                            # Cooked / Editor 实盘资产（Meshes / Materials / Cards / UI / Audio / Maps / Splash）
├── Config/                             # DefaultEngine.ini / DefaultGame.ini（含 DX12 SM6、HDR 与 Cook 清单）
├── Build/Windows/Application.ico       # 16–256px 7 档多分辨率 Windows PE 内嵌应用图标
├── Art/
│   ├── Blender/                        # Blender 5.3 .blend 源工程（含牌桌/卡牌/应用图标 3D 模型）与脚本
│   ├── Audio/                          # 48 kHz 音频合成脚本、WAV 导出与清单
│   └── UI/                             # 1024px 图标母版、512px 徽章、多尺寸走查表与 .ico/Splash 打包脚本
├── ui/prototype/                       # 历史视觉原型走查稿（v0.3–v0.7，与规则代码隔离）
└── docs/                               # 完整设计、需求、门禁、平衡压测、发布说明及 README 视觉资产
```

> 注：构建与缓存产物目录（`Binaries/`、`Intermediate/`、`DerivedDataCache/`、`Saved/`、`Packaged/`）已通过 `.gitignore` 排除。

</details>

<p align="center"><img src="docs/assets/divider-fate-gold.svg" alt="" width="100%" /></p>

## 🎨 品牌视觉与桌面图标

由 Blender 5.3.1 Cycles 精雕渲染的 **3D 金属珐琅命运罗盘徽章**（18K 香槟金倒角方圆外框 + 绯红/深靛双牌剪影 + 八芒金星 + 8 切面碧蓝棱晶），原生打包为 7 档无损 RGBA `Application.ico` 嵌入 Windows 可执行文件与启动画面：

<table>
  <tr>
    <td width="56%" align="center">
      <img src="Art/UI/app_icon_contact_sheet.png" alt="FoolCards-n 多尺寸应用图标深浅主题走查表" width="100%" /><br/>
      <sub><strong><code>Build/Windows/Application.ico</code> 多尺寸走查</strong>（<code>256px → 16px</code> 深/浅色桌面任务栏清晰可读）</sub>
    </td>
    <td width="44%" align="center">
      <img src="docs/assets/screenshots/showcase_splash.jpg" alt="FoolCards-n Windows 启动画面 Splash.bmp" width="100%" /><br/>
      <sub><strong><code>Content/Splash/Splash.bmp</code> 启动画面</strong>（<code>720×380</code> 命运剧场深海渐变与烫金双框）</sub>
    </td>
  </tr>
</table>

<p align="center"><img src="docs/assets/divider-fate-gold.svg" alt="" width="100%" /></p>

## 🚀 快速构建与运行

### 环境依赖
- **Unreal Engine**: `5.9.x` · **编译器**: Visual Studio 2022/2026（MSVC C++20）& Windows 10/11 SDK
- **Blender**（仅修改 3D 模型或重渲图标时需要）: `5.3.x`

<details open>
<summary><strong>🛠️ Windows PowerShell 编译、14 套件自动化回归、独立打包与商业签名审计命令</strong></summary>

```powershell
# 1. 编译编辑器与游戏模块
& "<UE_5.9_ROOT>\Engine\Build\BatchFiles\Build.bat" FoolCardsNEditor Win64 Development `
  -Project="$PWD\FoolCardsN.uproject" -WaitMutex -FromMsBuild

# 2. 运行全部 14 套 UE 5.9 自动化回归测试（规则边界 + 垂直切片 + 资产/音效去重 + 三档 AI & 8 效果 + v1.1/v1.2/v1.4 试炼/导览/键位/手柄/核显）
& "<UE_5.9_ROOT>\Engine\Binaries\Win64\UnrealEditor-Cmd.exe" "$PWD\FoolCardsN.uproject" `
  -NullRHI -NoSound -Unattended -NoSplash `
  -ExecCmds="Automation RunTests FoolCardsN.Rules.G2.FullBoundarySuite+FoolCardsN.VerticalSlice.M3+FoolCardsN.M4+FoolCardsN.M5+FoolCardsN.V11+FoolCardsN.V12+FoolCardsN.V14; Quit"

# 3. 打包 Windows 独立可执行版本（Cook + IoStore Pak + Archive 至 Packaged/Windows/）
& "<UE_5.9_ROOT>\Engine\Build\BatchFiles\RunUAT.bat" BuildCookRun `
  -project="$PWD\FoolCardsN.uproject" -noP4 -platform=Win64 -clientconfig=Development `
  -cook -allmaps -build -stage -pak -archive -archivedirectory="$PWD\Packaged" -utf8output

# 4. 只读核验商业 Authenticode 签名环境与产物状态（正式签名传入商业 CA 证书 -CertThumbprint 或 -PfxPath）
.\Packaging\Sign-ReleaseArtifacts.ps1 -CheckOnly -Targets "Packaged\Windows\FoolCardsN\Binaries\Win64\FoolCardsN.exe"
```

</details>

<p align="center"><img src="docs/assets/divider-fate-gold.svg" alt="" width="100%" /></p>

## 📚 文档中心

| 文档 | 内容说明 |
| --- | --- |
| [docs/00-规则决议记录.md](docs/00-规则决议记录.md) | G0 规则冻结决议表（15/15）及 `G0–G6`、`v1.1–v1.4` 全阶段实机门禁证据台账 |
| [docs/01-游戏设计文档.md](docs/01-游戏设计文档.md) | 核心玩法、牌型计分、8 条场地效果、合法视野 AI 与技术边界 |
| [docs/02-产品需求文档.md](docs/02-产品需求文档.md) | 功能需求（FR）、非功能指标（NFR）与验收场景（AT-01–AT-19） |
| [docs/03-开发里程碑.md](docs/03-开发里程碑.md) | M0–M6 及 `v1.1–v1.4` 阶段拆解、交付物清单与发布状态 |
| [docs/04-开发门禁手册.md](docs/04-开发门禁手册.md) | G0–G6 准入/准出条件、证据格式与回退策略 |
| [docs/05-AI开发执行门禁.md](docs/05-AI开发执行门禁.md) | 面向多模型协作的验证纪律、真实性约束，以及模型供应商风险锐评与 Anthropic（「A÷」）工程警示红线（§13） |
| [docs/06-UI走查说明.md](docs/06-UI走查说明.md) | 视觉规范、配色 Token、版本记录与静态占位隔离说明 |
| [docs/07-M5内容与平衡压测报告.md](docs/07-M5内容与平衡压测报告.md) | 三档 AI 与 8 条场地效果 1,800 局蒙特卡洛压测分析报告 |
| [docs/08-M6候选版本发布说明.md](docs/08-M6候选版本发布说明.md) | `1.0.0-rc1` 构建清单、SHA-256、双分辨率帧率与 5 局内存实测 |
| [docs/09-v1.1收藏与生涯迭代说明.md](docs/09-v1.1收藏与生涯迭代说明.md) | `v1.1.0-rc1` 55 卡 3D 陈列室、生涯与复盘库、17 幕走查闭环与 Win64 Shipping GitHub Release 清单 |
| [docs/10-v1.2操控增强与每日挑战迭代说明.md](docs/10-v1.2操控增强与每日挑战迭代说明.md) | `v1.2.0-rc1` 拖拽出牌、右键详览、手柄导航、离线每日挑战、战报导出与 3 套主题（已随 `406ba8c` 合并发布于 `v1.3.0-rc1`） |
| [docs/11-v1.3视觉光影与交互精修说明.md](docs/11-v1.3视觉光影与交互精修说明.md) | `v1.3.0-rc1` 3 主题全联动、星盘双环、SDF 定制开关/滑块、拖拽弧线、胜负变光、22 幕走查、`623–694 FPS` 终版验收与 Win64 Shipping GitHub Release 清单 |
| [docs/12-v1.4命运试炼与操控深度迭代说明.md](docs/12-v1.4命运试炼与操控深度迭代说明.md) | `v1.4.0-rc1`（本地已验收）6 大命运试炼（0–18★）、4 步导览、排序与成牌/王替身徽标、10 项零 PSO 精修、XInput 力反馈、实机 2-CU 核显 720p `106–115 FPS`、独显 `730–752 FPS` 与商业签名管线 |
| [AGENTS.md](AGENTS.md) | 工程协作入口、技术约束、验证规范与模型供应商红线指引 |

---

## 📄 开源协议

本项目基于 **[MIT License](LICENSE)** 开源发布。你可以自由使用、复制、修改、合并、发布与分发本项目代码与资源，只需在副本中保留原始版权声明与许可声明即可。

<br/>

<div align="center">
  <img src="docs/assets/readme-footer.svg" alt="FoolCards-n · Fate Theater Footer" width="100%" />
</div>
