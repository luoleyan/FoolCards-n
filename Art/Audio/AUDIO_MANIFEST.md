# FoolCards-n 音频资产清单（M4 / M5）

- **合成脚本**：[generate_foolcards_audio.py](generate_foolcards_audio.py)（纯 Python 标准库确定性合成，48 kHz 16-bit PCM WAV）
- **导入目标**：`/Game/Audio/*.uasset`（`USoundWave`）
- **门禁约束（G5）**：音频仅绑定语义事件跃迁，严禁因比分重算或 UI 刷新重复触发；音量受 `Master × Music / SFX` 实时控制。

| 音频名 | 格式 | 时长 | UE 目标路径 | 用途 |
| --- | --- | ---: | --- | --- |
| `BGM_FateTheater_Loop` | Stereo 48kHz 16-bit | 16.00s | `/Game/Audio/BGM_FateTheater_Loop` | 主菜单与对局常驻命运剧场氛围循环音乐 |
| `SFX_CardSelect` | Mono 48kHz 16-bit | 0.14s | `/Game/Audio/SFX_CardSelect` | 选中手牌清脆纸声与微铃 |
| `SFX_CardPlace` | Mono 48kHz 16-bit | 0.20s | `/Game/Audio/SFX_CardPlace` | 投牌落桌绒布轻响 |
| `SFX_CardUndo` | Mono 48kHz 16-bit | 0.22s | `/Game/Audio/SFX_CardUndo` | 撤回待提交手牌反向滑音 |
| `SFX_CardSwap` | Mono 48kHz 16-bit | 0.34s | `/Game/Audio/SFX_CardSwap` | 不可撤回换牌双段洗牌与微光 |
| `SFX_CardRevealFlip` | Mono 48kHz 16-bit | 0.30s | `/Game/Audio/SFX_CardRevealFlip` | 卡牌翻转摊牌音效 |
| `SFX_EffectReveal` | Mono 48kHz 16-bit | 0.65s | `/Game/Audio/SFX_EffectReveal` | 场地效果揭晓星轮钟琴 |
| `SFX_TurnResolve` | Mono 48kHz 16-bit | 0.55s | `/Game/Audio/SFX_TurnResolve` | 回合同步结算剧场双钟 |
| `SFX_TimerWarning` | Mono 48kHz 16-bit | 0.16s | `/Game/Audio/SFX_TimerWarning` | 60 秒计时最后 10 秒单秒心跳警报（防重入去重） |
| `SFX_MatchVictory` | Mono 48kHz 16-bit | 1.35s | `/Game/Audio/SFX_MatchVictory` | 对局胜利 D 大调竖琴礼赞 |
| `SFX_MatchDefeat` | Mono 48kHz 16-bit | 1.25s | `/Game/Audio/SFX_MatchDefeat` | 对局惜败 D 小调收束 |
| `SFX_MatchDraw` | Mono 48kHz 16-bit | 0.95s | `/Game/Audio/SFX_MatchDraw` | 对局平局中性五度钟声 |
| `SFX_UIButtonClick` | Mono 48kHz 16-bit | 0.07s | `/Game/Audio/SFX_UIButtonClick` | UI 按钮与弹窗轻触音 |
