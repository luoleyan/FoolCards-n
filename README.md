<p align="center">
  <img src="Art/UI/app_icon_emblem.png" alt="FoolCards-n Emblem" width="140" />
</p>

<h1 align="center">FoolCards-n（愚者牌 · N Edition）</h1>

<p align="center">
  <strong>命运剧场 · 2.5D 实景牌桌单人策略卡牌游戏（Unreal Engine 5.9 · C++20 · Blender 5.3）</strong><br/>
  当前版本：<code>1.0.0-rc1</code> · 规则基线：<code>G0 v1.0 冻结基线</code> · 开源协议：<a href="LICENSE"><code>MIT License</code></a> · 全阶段门禁 <code>G0–G6</code> 已闭环
</p>

---

## 项目概览

**FoolCards-n** 是一款基于 **Unreal Engine 5.9（纯 C++20 权威规则核心 + Slate/UMG + 2.5D 实景 3D 牌桌）** 与 **Blender 5.3** 资产管线打造的离线单人策略卡牌游戏：

- **单一共享 54 张原创塔罗牌库**：4 花色（宝剑 Swords / 奖杯 Cups / 权杖 Wands / 星星 Stars）× 13 点 + 大小王（无放回严格守恒）。
- **4 回合三场地多数胜制**：左/中/右三路同时博弈，每场地各 2 张公共牌 + 每方最多投入 4 张；支持提交前自由撤回与有限次换牌。
- **10 种冻结牌型 + 8 条场地效果**：纯 C++20 确定性牌型评估器（支持大小王无重复通配与全维度字典序确定性裁决），8 条场地效果逐回合揭晓并覆盖正常/边界/失败行为。
- **三档合法视野离线 AI**：休闲 / 标准 / 专家三档 AI 严格仅读取 `FAIObservationView`（零读取玩家底牌与未知牌库顺序），通过 AT-12 隐藏信息不可区分性验证与 1,800 局蒙特卡洛平衡压测。
- **2.5D 命运剧场实景与高帧率体验**：
  - 5 套 Blender 5.3 原创静态网格 + 55 张原创塔罗卡面贴图 + 13 条 48 kHz 音频（BGM 循环 + 12 语义 SFX 及 G5 零重复触发守卫）；
  - 原生 1000 nit HDR 显示输出支持、`UInstancedStaticMeshComponent` 单 Draw Call 命运星尘与星屑爆发特效、平滑 2.5D 光标视差与全站零重建 UI 微动效；
  - 完整无障碍支持（减少动效模式、花色双提示、可选 60 秒挑战计时、完整 P1 键盘主流程）。

---

## 里程碑与验证状态（`1.0.0-rc1`）

| 阶段 / 门禁 | 核心内容 | 验证状态 |
| --- | --- | --- |
| **G0** | 15 项核心玩法、计分、大小王、8 场地效果与性能规格冻结 | **通过（15/15）** |
| **M1 / M2 · G2** | 纯 C++20 权威规则核心 + 合法视野 AI + AT-01–AT-15 边界套件 | **通过（21/21 纯 C++ + UE 自动化）** |
| **M3 · G3** | 可玩垂直切片、55 卡面图鉴、隐私安全牌组追踪器、双分辨率实机验收 | **通过（1080p & 720p 0 错误 0 警告）** |
| **M4 · G1 / G4** | Blender 5.3 3D 牌桌/卡牌管线、86 份实盘资产、动效、音频与 HDR | **通过（5 网格误差 0.00 cm + 0 重复音效）** |
| **M5 · G5** | 三档 AI 难度分层与 1,800 局蒙特卡洛 8 效果平衡压测 | **通过（0 非法行动 · 梯队区分 61%–87%）** |
| **M6 · G6** | Windows 独立打包、应用图标/启动屏、60 FPS 四场景与 5 局 GC 内存基准 | **通过（1080p/720p `~600+ FPS` · 内存 `-5.35 / -6.11 MB`）** |

> 详细实测数据与硬件环境见 [docs/08-M6候选版本发布说明.md](docs/08-M6候选版本发布说明.md) 与 [docs/00-规则决议记录.md](docs/00-规则决议记录.md)。

---

## 仓库目录结构

```text
FoolCards-n/
├── FoolCardsN.uproject                 # Unreal Engine 5.9 C++ 工程入口
├── Source/FoolCardsN/
│   ├── Public|Private/Rules/           # 纯 C++20 规则核心、牌型评估器、三档合法视野 AI、MatchSubsystem
│   ├── Public|Private/Scene/           # AFoolCardsTabletopStage（2.5D 牌桌、3D 卡池、单 DC 星尘特效）
│   ├── Public|Private/UI/              # UFoolCardsRootWidget（纯 Slate/UMG 全流程与零重建微动效）
│   ├── Public|Private/Audio/           # UFoolCardsAudioSubsystem（BGM/SFX 与 G5 防重复触发）
│   ├── Public|Private/Data/            # 55 张卡牌 DataAsset 与 Cooked 纹理加载服务
│   ├── Public|Private/Settings/        # 本地持久化设置与原生 HDR 开关
│   ├── Public|Private/Framework/       # GameMode、PlayerController 与 M6 基准采集器
│   └── Private/Tests/                  # G2/M3/M4/M5 自动化测试与资产导入管线（共 9 套测试）
├── Content/                            # Cooked / Editor 实盘资产（Meshes / Materials / Cards / UI / Audio / Maps / Splash）
├── Config/                             # DefaultEngine.ini / DefaultGame.ini 引擎与打包配置
├── Build/Windows/Application.ico       # 16–256px 7 档多分辨率 Windows 应用图标
├── Art/
│   ├── Blender/                        # Blender 5.3 .blend 源工程、FBX 导出与生成脚本（含应用图标 3D 工程）
│   ├── Audio/                          # 48 kHz 音频合成脚本、WAV 导出与清单
│   └── UI/                             # 应用图标 1024px 母版、512px 徽章、多尺寸走查表与打包脚本
├── ui/prototype/                       # 历史视觉原型参考稿（v0.3–v0.7，与规则代码隔离）
└── docs/                               # 完整设计、需求、门禁、平衡压测与发布说明文档
```

> 注：构建产物与缓存目录（`Binaries/`、`Intermediate/`、`DerivedDataCache/`、`Saved/`、`Packaged/`）已通过 `.gitignore` 排除，不纳入 Git 版本库。

---

## 快速构建与运行

### 环境要求

- **Unreal Engine**: `5.9.x`
- **编译器**: Visual Studio 2022/2026（MSVC C++20）与 Windows 10/11 SDK
- **Blender**（仅修改 3D 模型或重渲图标时需要）: `5.3.x`

### 编译与独立打包（Windows PowerShell）

```powershell
# 1. 编译编辑器目标
& "<UE_5.9_ROOT>\Engine\Build\BatchFiles\Build.bat" FoolCardsNEditor Win64 Development -Project="$PWD\FoolCardsN.uproject" -WaitMutex -FromMsBuild

# 2. 运行全部 9 套 UE 自动化回归测试
& "<UE_5.9_ROOT>\Engine\Binaries\Win64\UnrealEditor-Cmd.exe" "$PWD\FoolCardsN.uproject" -NullRHI -NoSound -Unattended -NoSplash -ExecCmds="Automation RunTests FoolCardsN.Rules.G2.FullBoundarySuite+FoolCardsN.VerticalSlice.M3+FoolCardsN.M4+FoolCardsN.M5; Quit"

# 3. 打包 Windows 独立可执行包至 Packaged/Windows/
& "<UE_5.9_ROOT>\Engine\Build\BatchFiles\RunUAT.bat" BuildCookRun -project="$PWD\FoolCardsN.uproject" -noP4 -platform=Win64 -clientconfig=Development -cook -allmaps -build -stage -pak -archive -archivedirectory="$PWD\Packaged" -utf8output
```

### 快捷键速查（P1 键盘主流程）

- **主菜单**：`Enter` 开始单人对局 · `H` 牌型与规则图鉴 · `Esc` 系统设置
- **对局中**：`1–7` 选定手牌 · `Q / W / E` 投入左/中/右场 · `R` 换牌 · `Z` 撤回待提交 · `Space` 结束回合 · `D` 查看 54 卡牌组 · `H` 牌型图鉴 · `Esc` 暂停/设置
- **结算页**：`Enter` 再来一局 · `Esc` 返回主菜单

---

## 核心文档索引

| 文档 | 内容说明 |
| --- | --- |
| [docs/00-规则决议记录.md](docs/00-规则决议记录.md) | G0 规则冻结决议表及 G0–G6 全阶段实机门禁证据台账 |
| [docs/01-游戏设计文档.md](docs/01-游戏设计文档.md) | 核心玩法、牌型计分、8 场地效果、AI 合法视野与资产边界 |
| [docs/02-产品需求文档.md](docs/02-产品需求文档.md) | 功能需求（FR）、非功能指标（NFR）与验收场景（AT-01–AT-16） |
| [docs/03-开发里程碑.md](docs/03-开发里程碑.md) | M0–M6 阶段拆解与交付物清单 |
| [docs/04-开发门禁手册.md](docs/04-开发门禁手册.md) | G0–G6 准入/准出条件、证据格式与回退策略 |
| [docs/05-AI开发执行门禁.md](docs/05-AI开发执行门禁.md) | AI 协作边界、验证与真实性约束 |
| [docs/06-UI走查说明.md](docs/06-UI走查说明.md) | 视觉规范、配色 Token、版本记录与静态占位隔离说明 |
| [docs/07-M5内容与平衡压测报告.md](docs/07-M5内容与平衡压测报告.md) | 三档 AI 与 8 条场地效果 1,800 局蒙特卡洛压测分析 |
| [docs/08-M6候选版本发布说明.md](docs/08-M6候选版本发布说明.md) | `1.0.0-rc1` 构建清单、SHA-256、双分辨率帧率与 5 局内存实测 |
| [AGENTS.md](AGENTS.md) | 面向多模型协作的工程边界与验证入口 |

---

## 开源协议

本项目基于 [MIT License](LICENSE) 开源发布。你可以自由使用、复制、修改、合并、发布与分发本项目代码与资源，只需在副本中保留原始版权声明与许可声明即可。
