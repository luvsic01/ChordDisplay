# ChordDisplay

A VST3 plugin for **Cubase / Nuendo** that shows the current chord, staff notation and a live 88-key keyboard while you play.

为 Cubase / Nuendo 设计的 VST3 插件：弹奏时实时显示和弦名、五线谱和 88 键键盘。

---

## Features / 功能

- **Live chord recognition** — 36 chord types including jazz extensions (7alt, 7b9#9, 13b9, m11, m13, maj7#11 …)
  **实时和弦识别** — 36 种和弦类型，含爵士扩展（alt、9/11/13、变化音）
- **Grand staff notation** — treble + bass clef, notes placed by pitch, ledger lines drawn automatically
  **双谱表记谱** — 高低音谱号，音符按音高落位，超出谱表自动画加线
- **88-key keyboard** — C1–C8 labelled, pressed keys sink down, chord root outlined in blue
  **88 键键盘** — C1–C8 标注，按下的键有按压效果，和弦根音蓝色描边
- **Sustain pedal aware** — CC64 handled correctly; notes held by the pedal stay highlighted in orange
  **踏板支持** — 正确处理 CC64，踏板保持的音以橙色保留
- **Key detection** — Krumhansl-Schmuckler key profile, shown as `Key: F Major`
  **调性检测** — Krumhansl-Schmuckler 音阶轮廓
- **Slash chords** — `F7/Eb` when the bass is not the root
  **转位写法** — 低音不是根音时显示为 `F7/Eb`

## Why an instrument and not a MIDI effect

`IS_SYNTH TRUE` / `IS_MIDI_EFFECT FALSE`.

On Windows, a VST3 registered as a *MIDI effect* is placed in Cubase's **audio effect inserts**, where MIDI data never reaches `processBlock`. Registering as an *instrument* puts it in the **instrument slot**, which is the only place guaranteed to receive live MIDI input.

在 Windows 上，注册成 MIDI 效果器的 VST3 会被放进 Cubase 的音频效果器槽，`processBlock` 收不到 MIDI。注册成乐器才能进入乐器槽，保证收到输入。

The plugin produces **silent stereo output** — it is a display tool, not a sound generator.

插件输出静音立体声——它只负责显示，不发声。

## Requirements

- Windows 10 / 11 x64
- Cubase 10 or newer (tested on Cubase 15 Pro)
- [JUCE 8](https://github.com/juce-framework/JUCE) — AGPLv3 branch
- Visual Studio 2022 Build Tools (MSVC v143 + Windows SDK)
- CMake 3.22+

## Build

```bash
# 1. Get JUCE (AGPLv3)
git clone --depth 1 --branch 8.0.4 https://github.com/juce-framework/JUCE.git ../JUCE

# 2. Configure
cmake -S . -B build -G "Visual Studio 17 2022" -A x64

# 3. Build
cmake --build build --config Release
```

The `.vst3` is copied to `C:\Program Files\Common Files\VST3\` automatically (`COPY_PLUGIN_AFTER_BUILD`).

若 JUCE 不在 `../JUCE`，设置环境变量 `JUCE_DIR` 指向 JUCE 源码根目录。

## Usage / 使用

1. In Cubase: **Project → Add Track → Instrument**, pick `ChordDisplay`
   （工程 → 添加轨道 → 乐器，选择 ChordDisplay）
2. Set the track's MIDI input to your keyboard
   （把轨道输入设成你的 MIDI 键盘）
3. Play — the display updates live
   （弹奏即可）

> **Note**: the plugin must be on an **instrument track**. Inserting it into an audio FX slot will not receive MIDI.

## Supported chords / 支持的和弦

```
Triads        maj  min  dim  aug  sus2  sus4
Sixths        6  m6  69
Sevenths      maj7  m7  7  m7b5  dim7  mMaj7  maj7#5
Ninths        9  m9  maj9  add9  madd9
Extended      11  m11  13  m13
Alterations   7b9  7#9  7b9#9  7#11  7b13  13b9  13#11  7alt
Power         5
Suspended     7sus4
```

Omitted tones are shown as `(no3)`; the fifth is freely omitted in dominant chords and never marked.
省略三音标 `(no3)`；属和弦的五音可随意省略，不标注。

## Known limitations / 已知限制

- **Chromatic clusters** (e.g. Eb–E–Gb–G) have no standard name and fall back to listing pitch classes in parentheses
  （半音簇没有标准名称，退回为括号内列出音级）
- **First 6 notes needed for key detection** — before that it shows `Key: No Key`
  （至少弹 6 个音后才判断调性）
- **No MIDI output** — the plugin does not modify or generate MIDI
  （不改写、不生成 MIDI）
- **Windows only** — only tested on Windows
  （仅在 Windows 上验证过）

## Standalone version (Python)

A separate desktop app that does the same job without needing a DAW. Useful when you just want to see chords while practising, outside Cubase.

独立的桌面程序版，不依赖 Cubase，练习时直接打开就能看和弦。

```
standalone/
  chord_display.py      主程序
```

**Requires** 依赖：

```bash
pip install mido python-rtmidi
```

**Run** 运行：

```bash
python standalone/chord_display.py          # 弹出窗口，选 MIDI 设备
python standalone/chord_display.py --list   # 列出可用端口
python standalone/chord_display.py --port WORLDE
```

**Build a single exe** 打包成 exe：

```bash
pyinstaller --onefile --windowed --name MIDIChordDisplay ^
  --hidden-import=rtmidi --hidden-import=mido.backends.rtmidi ^
  standalone/chord_display.py
```

### Difference from the VST3 version

| | VST3 | Standalone |
|---|---|---|
| 和弦识别 | 同一套算法 | 同一套算法 |
| 五线谱 / 键盘 | ✓ | ✓ |
| 运行环境 | Cubase 乐器轨 | 独立窗口 |
| MIDI 端口 | Cubase 内部路由 | 直接读系统端口 |
| 与 Cubase 同时用 | ✓ 天然支持 | 受 Windows MIDI 独占限制 |

> **Note**: on Windows the MIDI input port is usually *not* multi-client. Running both at once against the same hardware port may fail — use the VST3 version inside Cubase, or add a virtual MIDI port in between.

> 在 Windows 上 MIDI 输入端口通常不是多客户端共享的。若同时运行两个程序抢同一硬件端口可能失败——在 Cubase 里用 VST3 版，或中间加一个虚拟 MIDI 端口。


## License

**AGPLv3** — see [LICENSE](LICENSE).

This project links against the JUCE Framework, which is dual-licensed under AGPLv3 and a commercial licence. Redistributing binaries built against the AGPLv3 branch requires releasing the source under AGPLv3.

本项目基于 JUCE 8（AGPLv3 / 商业双许可）构建。按 AGPLv3 分发二进制时必须同时提供源码。
