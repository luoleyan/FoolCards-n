"""
FoolCards-n M4 Procedural Audio Synthesizer (48 kHz 16-bit PCM WAV)
=================================================================
Generates 13 cohesive Fate Theater audio assets (1 seamless BGM loop + 12 gameplay/UI SFX)
using pure Python standard library (zero external dependencies) with deterministic PRNG seed.

Outputs: Art/Audio/Exports/*.wav + Art/Audio/AUDIO_MANIFEST.md
"""

import os
import math
import wave
import struct
import random

SAMPLE_RATE = 48000
SCRIPT_DIR = os.path.dirname(os.path.abspath(__file__))
EXPORT_DIR = os.path.join(SCRIPT_DIR, "Exports")
os.makedirs(EXPORT_DIR, exist_ok=True)


def write_wav_mono(filepath, samples):
    with wave.open(filepath, "wb") as wf:
        wf.setnchannels(1)
        wf.setsampwidth(2)
        wf.setframerate(SAMPLE_RATE)
        buf = bytearray()
        for s in samples:
            clamped = max(-1.0, min(1.0, s))
            buf += struct.pack("<h", int(clamped * 32767.0))
        wf.writeframes(buf)


def write_wav_stereo(filepath, left, right):
    with wave.open(filepath, "wb") as wf:
        wf.setnchannels(2)
        wf.setsampwidth(2)
        wf.setframerate(SAMPLE_RATE)
        buf = bytearray()
        for l, r in zip(left, right):
            cl = max(-1.0, min(1.0, l))
            cr = max(-1.0, min(1.0, r))
            buf += struct.pack("<hh", int(cl * 32767.0), int(cr * 32767.0))
        wf.writeframes(buf)


def env_ad(t, attack, decay):
    if t < 0.0:
        return 0.0
    if t < attack:
        return t / max(attack, 1e-6)
    return math.exp(-(t - attack) / max(decay, 1e-6))


def gen_bgm_fate_theater():
    """16-second seamless atmospheric baroque/celestial harp & warm pad loop in D minor."""
    duration = 16.0
    n = int(duration * SAMPLE_RATE)
    left = [0.0] * n
    right = [0.0] * n

    # 4 bars x 4 seconds: Dm9 -> Bbmaj7 -> Gm7 -> A7sus4
    chords = [
        [146.83, 220.00, 261.63, 329.63, 349.23],  # Dm9
        [116.54, 174.61, 220.00, 293.66, 349.23],  # Bbmaj7
        [98.00,  146.83, 196.00, 233.08, 293.66],  # Gm7
        [110.00, 164.81, 220.00, 277.18, 329.63],  # A7
    ]

    # Soft harmonic pad with smooth cross-bar fade & seamless loop boundaries
    for i in range(n):
        t = i / SAMPLE_RATE
        bar_f = t / 4.0
        bar_idx = int(bar_f) % 4
        local_t = t - bar_idx * 4.0
        # Smooth bar envelope that keeps continuous warmth
        bar_env = math.sin(math.pi * min(1.0, local_t / 4.0)) ** 0.55
        freqs = chords[bar_idx]
        pad_l = 0.0
        pad_r = 0.0
        for idx, f in enumerate(freqs):
            detune = 1.0 + (idx - 2) * 0.0008
            w1 = math.sin(2.0 * math.pi * f * t)
            w2 = 0.35 * math.sin(2.0 * math.pi * f * 2.0 * detune * t + idx * 0.7)
            pan = 0.35 + 0.30 * (idx / max(1, len(freqs) - 1))
            val = (w1 + w2) * 0.042 * bar_env
            pad_l += val * (1.0 - pan * 0.5)
            pad_r += val * (0.5 + pan * 0.5)
        left[i] += pad_l
        right[i] += pad_r

    # Gentle celestial harp arpeggio notes (aligned strictly to 0.5s beats so loop wraps seamlessly)
    for step in range(32):
        bar_idx = (step // 8) % 4
        note_in_bar = step % 8
        freqs = chords[bar_idx]
        note_order = [0, 1, 2, 4, 3, 2, 1, 4]
        f = freqs[note_order[note_in_bar]] * 2.0
        t0 = step * 0.5
        pan = 0.25 + 0.50 * ((step % 4) / 3.0)
        note_len = int(1.6 * SAMPLE_RATE)
        start_i = int(t0 * SAMPLE_RATE)
        for k in range(note_len):
            lt = k / SAMPLE_RATE
            e = env_ad(lt, 0.008, 0.42)
            tone = (
                math.sin(2.0 * math.pi * f * lt)
                + 0.35 * math.sin(2.0 * math.pi * f * 2.0 * lt)
                + 0.12 * math.sin(2.0 * math.pi * f * 3.0 * lt)
            ) * 0.075 * e
            idx = (start_i + k) % n  # Wrap tail cleanly into loop start!
            left[idx] += tone * (1.0 - pan)
            right[idx] += tone * pan

    return left, right


def gen_card_select():
    """Crisp soft tarot paper flick + gentle bell harmonic (0.14s)."""
    rng = random.Random(101)
    n = int(0.14 * SAMPLE_RATE)
    out = []
    lp = 0.0
    for i in range(n):
        t = i / SAMPLE_RATE
        noise = rng.uniform(-1.0, 1.0)
        lp = lp * 0.72 + noise * 0.28
        paper = (noise - lp) * 0.22 * env_ad(t, 0.003, 0.022)
        chime = math.sin(2.0 * math.pi * 880.0 * t) * 0.16 * env_ad(t, 0.002, 0.045)
        out.append(paper + chime)
    return out


def gen_card_place():
    """Warm felt-table thud + crisp card snap (0.20s)."""
    rng = random.Random(102)
    n = int(0.20 * SAMPLE_RATE)
    out = []
    for i in range(n):
        t = i / SAMPLE_RATE
        f_thud = 145.0 * math.exp(-t * 18.0) + 55.0
        thud = math.sin(2.0 * math.pi * f_thud * t) * 0.48 * env_ad(t, 0.002, 0.048)
        snap = rng.uniform(-1.0, 1.0) * 0.18 * env_ad(t, 0.001, 0.014)
        wood = math.sin(2.0 * math.pi * 392.0 * t) * 0.14 * env_ad(t, 0.003, 0.055)
        out.append(thud + snap + wood)
    return out


def gen_card_undo():
    """Reverse soft slide swoosh + descending dual chime (0.22s)."""
    rng = random.Random(103)
    n = int(0.22 * SAMPLE_RATE)
    out = []
    for i in range(n):
        t = i / SAMPLE_RATE
        f = 540.0 - 200.0 * (t / 0.22)
        tone = math.sin(2.0 * math.pi * f * t) * 0.20 * env_ad(t, 0.015, 0.07)
        swish = rng.uniform(-1.0, 1.0) * 0.12 * env_ad(t, 0.03, 0.05)
        out.append(tone + swish)
    return out


def gen_card_swap():
    """Two-beat card shuffle rustle + crystalline draw shimmer (0.34s)."""
    rng = random.Random(104)
    n = int(0.34 * SAMPLE_RATE)
    out = []
    for i in range(n):
        t = i / SAMPLE_RATE
        s1 = rng.uniform(-1.0, 1.0) * 0.16 * env_ad(t, 0.004, 0.032)
        s2 = rng.uniform(-1.0, 1.0) * 0.18 * env_ad(t - 0.11, 0.004, 0.035)
        shimmer = (
            math.sin(2.0 * math.pi * 659.25 * max(0.0, t - 0.12)) * 0.16
            + math.sin(2.0 * math.pi * 987.77 * max(0.0, t - 0.12)) * 0.12
        ) * env_ad(t - 0.12, 0.006, 0.10)
        out.append(s1 + s2 + shimmer)
    return out


def gen_card_reveal_flip():
    """Velvet card flip whoosh + bright tarot reveal resonance (0.30s)."""
    rng = random.Random(105)
    n = int(0.30 * SAMPLE_RATE)
    out = []
    for i in range(n):
        t = i / SAMPLE_RATE
        whoosh = rng.uniform(-1.0, 1.0) * 0.16 * env_ad(t, 0.02, 0.04)
        ping = (
            math.sin(2.0 * math.pi * 587.33 * max(0.0, t - 0.05)) * 0.22
            + math.sin(2.0 * math.pi * 1174.66 * max(0.0, t - 0.05)) * 0.12
        ) * env_ad(t - 0.05, 0.004, 0.11)
        out.append(whoosh + ping)
    return out


def gen_effect_reveal():
    """Mystical ascending 3-note tarot bell arpeggio (0.65s)."""
    n = int(0.65 * SAMPLE_RATE)
    notes = [(0.00, 587.33), (0.09, 739.99), (0.18, 880.00), (0.27, 1174.66)]
    out = [0.0] * n
    for t0, f in notes:
        start = int(t0 * SAMPLE_RATE)
        for i in range(start, n):
            lt = (i - start) / SAMPLE_RATE
            e = env_ad(lt, 0.005, 0.18)
            out[i] += (math.sin(2.0 * math.pi * f * lt) + 0.3 * math.sin(2.0 * math.pi * f * 2.0 * lt)) * 0.16 * e
    return out


def gen_turn_resolve():
    """Clean theatre double-chime + resonant low gong for simultaneous turn resolution (0.55s)."""
    n = int(0.55 * SAMPLE_RATE)
    out = []
    for i in range(n):
        t = i / SAMPLE_RATE
        gong = math.sin(2.0 * math.pi * 146.83 * t) * 0.26 * env_ad(t, 0.008, 0.24)
        bell1 = math.sin(2.0 * math.pi * 440.0 * t) * 0.18 * env_ad(t, 0.004, 0.14)
        bell2 = math.sin(2.0 * math.pi * 659.25 * max(0.0, t - 0.09)) * 0.20 * env_ad(t - 0.09, 0.004, 0.18)
        out.append(gong + bell1 + bell2)
    return out


def gen_timer_warning():
    """Crisp urgent clock tick-pulse for final 10s challenge timer warning (0.16s)."""
    n = int(0.16 * SAMPLE_RATE)
    out = []
    for i in range(n):
        t = i / SAMPLE_RATE
        p1 = math.sin(2.0 * math.pi * 920.0 * t) * 0.30 * env_ad(t, 0.002, 0.025)
        p2 = math.sin(2.0 * math.pi * 690.0 * max(0.0, t - 0.055)) * 0.24 * env_ad(t - 0.055, 0.002, 0.035)
        out.append(p1 + p2)
    return out


def gen_match_victory():
    """Triumphant warm D-major harp fanfare (1.35s)."""
    n = int(1.35 * SAMPLE_RATE)
    notes = [(0.00, 293.66), (0.10, 369.99), (0.20, 440.00), (0.30, 587.33), (0.42, 739.99), (0.54, 880.00)]
    out = [0.0] * n
    for t0, f in notes:
        start = int(t0 * SAMPLE_RATE)
        for i in range(start, n):
            lt = (i - start) / SAMPLE_RATE
            e = env_ad(lt, 0.008, 0.42)
            out[i] += (math.sin(2.0 * math.pi * f * lt) + 0.28 * math.sin(2.0 * math.pi * f * 2.0 * lt)) * 0.14 * e
    return out


def gen_match_defeat():
    """Poignant descending D-minor resolving cadence (1.25s)."""
    n = int(1.25 * SAMPLE_RATE)
    notes = [(0.00, 349.23), (0.22, 329.63), (0.44, 261.63), (0.66, 220.00)]
    out = [0.0] * n
    for t0, f in notes:
        start = int(t0 * SAMPLE_RATE)
        for i in range(start, n):
            lt = (i - start) / SAMPLE_RATE
            e = env_ad(lt, 0.015, 0.38)
            out[i] += (math.sin(2.0 * math.pi * f * lt) + 0.2 * math.sin(2.0 * math.pi * f * 0.5 * lt)) * 0.16 * e
    return out


def gen_match_draw():
    """Balanced neutral fifth bell cadence (0.95s)."""
    n = int(0.95 * SAMPLE_RATE)
    notes = [(0.00, 293.66), (0.18, 440.00), (0.36, 587.33)]
    out = [0.0] * n
    for t0, f in notes:
        start = int(t0 * SAMPLE_RATE)
        for i in range(start, n):
            lt = (i - start) / SAMPLE_RATE
            e = env_ad(lt, 0.008, 0.32)
            out[i] += math.sin(2.0 * math.pi * f * lt) * 0.18 * e
    return out


def gen_ui_button_click():
    """Subtle polished brass/wood UI click (0.07s)."""
    n = int(0.07 * SAMPLE_RATE)
    out = []
    for i in range(n):
        t = i / SAMPLE_RATE
        out.append(math.sin(2.0 * math.pi * 640.0 * t) * 0.22 * env_ad(t, 0.001, 0.016))
    return out


def main():
    manifest = []

    # 1. Stereo Looping BGM
    bgm_l, bgm_r = gen_bgm_fate_theater()
    bgm_path = os.path.join(EXPORT_DIR, "BGM_FateTheater_Loop.wav")
    write_wav_stereo(bgm_path, bgm_l, bgm_r)
    manifest.append(("BGM_FateTheater_Loop", "Stereo 48kHz 16-bit", "16.00s", "/Game/Audio/BGM_FateTheater_Loop", "主菜单与对局常驻命运剧场氛围循环音乐"))

    # 2. 12 Mono Gameplay/UI SFX
    sfx_specs = [
        ("SFX_CardSelect",      gen_card_select,      "选中手牌清脆纸声与微铃"),
        ("SFX_CardPlace",       gen_card_place,       "投牌落桌绒布轻响"),
        ("SFX_CardUndo",        gen_card_undo,        "撤回待提交手牌反向滑音"),
        ("SFX_CardSwap",        gen_card_swap,        "不可撤回换牌双段洗牌与微光"),
        ("SFX_CardRevealFlip",  gen_card_reveal_flip, "卡牌翻转摊牌音效"),
        ("SFX_EffectReveal",    gen_effect_reveal,    "场地效果揭晓星轮钟琴"),
        ("SFX_TurnResolve",     gen_turn_resolve,     "回合同步结算剧场双钟"),
        ("SFX_TimerWarning",    gen_timer_warning,    "60 秒计时最后 10 秒单秒心跳警报（防重入去重）"),
        ("SFX_MatchVictory",    gen_match_victory,    "对局胜利 D 大调竖琴礼赞"),
        ("SFX_MatchDefeat",     gen_match_defeat,     "对局惜败 D 小调收束"),
        ("SFX_MatchDraw",       gen_match_draw,       "对局平局中性五度钟声"),
        ("SFX_UIButtonClick",   gen_ui_button_click,  "UI 按钮与弹窗轻触音"),
    ]

    for name, fn, desc in sfx_specs:
        samples = fn()
        wav_path = os.path.join(EXPORT_DIR, f"{name}.wav")
        write_wav_mono(wav_path, samples)
        dur = f"{len(samples) / SAMPLE_RATE:.2f}s"
        manifest.append((name, "Mono 48kHz 16-bit", dur, f"/Game/Audio/{name}", desc))

    md_lines = [
        "# FoolCards-n 音频资产清单（M4 / M5）",
        "",
        "- **合成脚本**：[generate_foolcards_audio.py](generate_foolcards_audio.py)（纯 Python 标准库确定性合成，48 kHz 16-bit PCM WAV）",
        "- **导入目标**：`/Game/Audio/*.uasset`（`USoundWave`）",
        "- **门禁约束（G5）**：音频仅绑定语义事件跃迁，严禁因比分重算或 UI 刷新重复触发；音量受 `Master × Music / SFX` 实时控制。",
        "",
        "| 音频名 | 格式 | 时长 | UE 目标路径 | 用途 |",
        "| --- | --- | ---: | --- | --- |",
    ]
    for name, fmt, dur, ue_path, desc in manifest:
        md_lines.append(f"| `{name}` | {fmt} | {dur} | `{ue_path}` | {desc} |")

    with open(os.path.join(SCRIPT_DIR, "AUDIO_MANIFEST.md"), "w", encoding="utf-8") as f:
        f.write("\n".join(md_lines) + "\n")

    print(f"[FoolCards-M4] Synthesized {len(manifest)} WAV files into {EXPORT_DIR}")


if __name__ == "__main__":
    main()
