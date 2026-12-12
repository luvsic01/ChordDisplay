#include "PluginEditor.h"

namespace
{
    // ── 配色（浅色，与 Python 版一致）──
    const juce::Colour kBg        { 0xfffbfbfd };
    const juce::Colour kPanel     { 0xffffffff };
    const juce::Colour kText      { 0xff1d1d1f };
    const juce::Colour kDim       { 0xff6e6e73 };
    const juce::Colour kFaint     { 0xffaeaeb2 };
    const juce::Colour kAccent    { 0xff0071e3 };
    const juce::Colour kStaff     { 0xff1d1d1f };
    const juce::Colour kWhiteKey  { 0xffffffff };
    const juce::Colour kKeyEdge   { 0xffc7c7cc };
    const juce::Colour kBlackKey  { 0xff1d1d1f };
    const juce::Colour kActiveW   { 0xff0071e3 };
    const juce::Colour kActiveB   { 0xff0058b0 };
    const juce::Colour kSustainW  { 0xffff9500 };
    const juce::Colour kSustainB  { 0xffc76b00 };
    const juce::Colour kPedalOn   { 0xff34c759 };
    const juce::Colour kPedalOff  { 0xffd1d1d6 };

    constexpr float kLineGap = 11.0f;
    constexpr float kStep    = kLineGap * 0.5f;
    constexpr float kNoteW   = 13.0f;
    constexpr float kNoteH   = 9.0f;
    constexpr float kStemLen = 30.0f;

    juce::String cnText (const char* utf8)
    {
        return juce::String::fromUTF8 (utf8);
    }
}

// ─────────────────────────────────────────────────────────────

ChordDisplayEditor::ChordDisplayEditor (ChordDisplayProcessor& p)
    : AudioProcessorEditor (&p), proc (p)
{
    setSize (1180, 700);
    setResizable (true, true);
    setResizeLimits (900, 560, 2400, 1400);
    startTimerHz (25);
}

void ChordDisplayEditor::timerCallback()
{
    snap = proc.getSnapshot();
    repaint();
}

void ChordDisplayEditor::resized()
{
    auto r = getLocalBounds();

    // 顶部 44 / 底部 sustain 34 / 键盘 170
    auto header  = r.removeFromTop (44);
    auto piano   = r.removeFromBottom (170);
    auto sustain = r.removeFromBottom (34);

    juce::ignoreUnused (header, sustain);

    // 左侧五线谱区域
    auto body = r;
    auto staffArea = body.removeFromLeft (juce::jmin (520, body.getWidth() / 2));

    staffLeft  = staffArea.getX() + 24;
    staffRight = staffArea.getRight() - 24;

    const float h = (float) staffArea.getHeight();
    staffTop    = (float) staffArea.getY() + h * 0.34f;   // 高音谱表最下线
    staffBottom = staffTop + 7.0f * kLineGap;              // 低音谱表最下线

    juce::ignoreUnused (piano, sustain);
}

// ─────────────────────────────────────────────────────────────
//  paint
// ─────────────────────────────────────────────────────────────

void ChordDisplayEditor::paint (juce::Graphics& g)
{
    auto full = getLocalBounds();

    g.setColour (kBg);
    g.fillRect (full);

    auto header  = full.removeFromTop (44);
    auto piano   = full.removeFromBottom (170);
    auto sustain = full.removeFromBottom (34);

    drawHeader (g, header);
    drawStaff  (g, full);
    drawNotes  (g, full);
    drawPiano  (g, piano);

    // 右侧和弦区（五线谱占用左侧，剩余部分给和弦信息）
    auto sidebar = full.withTrimmedLeft (juce::jmin (520, full.getWidth() / 2) + 14);
    drawSidebar (g, sidebar);

    // ── Sustain 条 ──
    g.setColour (kPanel);
    g.fillRect (sustain);
    g.setColour (snap.pedalDown ? kPedalOn : kPedalOff);
    g.drawEllipse ((float) sustain.getX() + 22.0f,
                   (float) sustain.getCentreY() - 7.0f, 14.0f, 14.0f, 2.0f);
    g.setColour (kDim);
    g.setFont (juce::Font (13.0f));
    juce::String sustainLabel = "Sustain";
    if (snap.pedalDown)
        sustainLabel << "  (" << (int) snap.sustained.size() << " 音保持)";
    g.drawText (sustainLabel,
                sustain.withTrimmedLeft (44),
                juce::Justification::centredLeft, false);

    // 右侧端口/插件标识
    g.setColour (kFaint);
    g.setFont (juce::Font (11.0f));
    g.drawText ("VST3 · MIDI Effect",
                sustain.withTrimmedRight (16),
                juce::Justification::centredRight, false);
}

void ChordDisplayEditor::drawHeader (juce::Graphics& g, juce::Rectangle<int> area)
{
    g.setColour (kPanel);
    g.fillRect (area);

    g.setColour (kDim);
    g.setFont (juce::Font (14.0f));

    juce::String keyText = "Key: ";
    keyText << (snap.keyName.isEmpty() ? juce::String ("No Key") : snap.keyName);
    g.drawText (keyText, area.withTrimmedLeft (18),
                juce::Justification::centredLeft, false);

    // 右上角：当前音符数
    g.setColour (kFaint);
    g.setFont (juce::Font (12.0f));
    juce::String info;
    info << (int) snap.sounding.size() << " 音";
    g.drawText (info, area.withTrimmedRight (16),
                juce::Justification::centredRight, false);
}

void ChordDisplayEditor::drawStaff (juce::Graphics& g, juce::Rectangle<int> area)
{
    if (staffTop <= 0.0f)
        return;

    // 谱表面板底色
    g.setColour (kPanel);
    g.fillRect (juce::Rectangle<int> (staffLeft - 24, area.getY(),
                                      staffRight - staffLeft + 48,
                                      area.getHeight()));

    g.setColour (kStaff);

    // 高音谱表 5 条线
    for (int i = 0; i < 5; ++i)
    {
        const float y = staffTop - i * kLineGap;
        g.fillRect ((float) staffLeft, y, (float) (staffRight - staffLeft), 1.2f);
    }

    // 低音谱表 5 条线
    for (int i = 0; i < 5; ++i)
    {
        const float y = staffBottom - i * kLineGap;
        g.fillRect ((float) staffLeft, y, (float) (staffRight - staffLeft), 1.2f);
    }

    // 谱号：用几何近似（避免依赖音乐字体）
    // 高音谱号：一个 G 形卷曲 —— 用椭圆 + 竖线近似
    {
        const float cx = (float) staffLeft + 18.0f;
        const float cy = staffTop - 2.0f * kLineGap;
        g.drawEllipse (cx - 9.0f, cy - 16.0f, 18.0f, 22.0f, 1.6f);
        g.drawLine (cx - 2.0f, cy - 24.0f, cx + 4.0f, cy + 14.0f, 1.6f);
        g.drawEllipse (cx - 5.0f, cy + 8.0f, 10.0f, 8.0f, 1.4f);
    }

    // 低音谱号：一个逗号形 —— 用弧线 + 圆点近似
    {
        const float cx = (float) staffLeft + 18.0f;
        const float cy = staffBottom - 2.0f * kLineGap;
        juce::Path p;
        p.startNewSubPath (cx - 3.0f, cy - 14.0f);
        p.cubicTo (cx + 12.0f, cy - 8.0f, cx + 10.0f, cy + 8.0f, cx - 4.0f, cy + 10.0f);
        g.strokePath (p, juce::PathStrokeType (1.6f));
        g.fillEllipse (cx + 4.0f, cy - 4.0f, 4.0f, 4.0f);
        g.fillEllipse (cx + 4.0f, cy + 6.0f, 4.0f, 4.0f);
    }
}

void ChordDisplayEditor::drawNotes (juce::Graphics& g, juce::Rectangle<int> area)
{
    juce::ignoreUnused (area);

    if (staffTop <= 0.0f || snap.sounding.empty())
        return;

    std::vector<int> notes (snap.sounding.begin(), snap.sounding.end());
    std::sort (notes.begin(), notes.end());

    const float baseX = (float) staffLeft + 120.0f;
    const float span  = juce::jmax (40.0f,
                                    (float) (staffRight - staffLeft - 130)
                                      / juce::jmax (1, (int) notes.size()));

    for (size_t i = 0; i < notes.size(); ++i)
    {
        const int   note  = notes[i];
        const int   d     = ChordTheory::diatonicIndex (note);
        const bool  treble = (d >= 28);
        const float bottom = treble ? staffTop : staffBottom;
        const int   ref    = treble ? 30 : 18;

        const float y = bottom - (float) (d - ref) * kStep;
        const float x = baseX + (float) i * span;

        const bool isHeld = snap.held.count (note) > 0;
        const juce::Colour col = isHeld ? kActiveW : kSustainW;

        // 加线
        juce::Colour lineCol = kStaff;
        if (d < ref)
        {
            for (int lv = ref - 2; lv >= d; lv -= 2)
            {
                const float ly = bottom - (float) (lv - ref) * kStep;
                g.setColour (lineCol);
                g.fillRect (x - kNoteW, ly - 0.5f, kNoteW * 2.0f, 1.0f);
            }
        }
        else if (d > ref + 8)
        {
            for (int lv = ref + 10; lv <= d; lv += 2)
            {
                const float ly = bottom - (float) (lv - ref) * kStep;
                g.setColour (lineCol);
                g.fillRect (x - kNoteW, ly - 0.5f, kNoteW * 2.0f, 1.0f);
            }
        }

        // 升号
        if (ChordTheory::isBlackKey (note % 12))
        {
            g.setColour (kStaff);
            g.setFont (juce::Font (13.0f));
            g.drawText ("#", (int) (x - kNoteW - 14.0f), (int) (y - 8.0f),
                        12, 16, juce::Justification::centred, false);
        }

        // 音符头
        g.setColour (col);
        g.fillEllipse (x - kNoteW * 0.5f, y - kNoteH * 0.5f, kNoteW, kNoteH);

        // 符干
        const float stemX = (d < ref + 4) ? (x + kNoteW * 0.5f - 1.2f)
                                          : (x - kNoteW * 0.5f + 1.2f);
        const float stemY0 = (d < ref + 4) ? y : y;
        const float stemY1 = (d < ref + 4) ? (y - kStemLen) : (y + kStemLen);
        g.drawLine (stemX, stemY0, stemX, stemY1, 1.6f);
    }
}

void ChordDisplayEditor::drawPiano (juce::Graphics& g, juce::Rectangle<int> area)
{
    std::vector<int> whites;
    for (int n = lowNote; n <= highNote; ++n)
        if (! ChordTheory::isBlackKey (n % 12))
            whites.push_back (n);

    if (whites.empty())
        return;

    const float x0  = (float) area.getX() + 12.0f;
    const float w   = ((float) area.getWidth() - 24.0f) / (float) whites.size();
    const float top = (float) area.getY() + 4.0f;
    const float h   = (float) area.getHeight() - 10.0f;
    const float bh  = h * 0.62f;

    const int rootPc = snap.chord.root;

    // ── 白键 ──
    for (size_t i = 0; i < whites.size(); ++i)
    {
        const int   n      = whites[i];
        const float kx     = x0 + (float) i * w;
        const bool  held   = snap.held.count (n) > 0;
        const bool  sust   = snap.sustained.count (n) > 0;
        const bool  active = held || sust;
        const bool  isRoot = (rootPc >= 0) && (n % 12 == rootPc);

        const float press  = active ? 2.5f : 0.0f;
        juce::Colour fill  = active ? (held ? kActiveW : kSustainW) : kWhiteKey;
        juce::Colour edge  = active ? fill.darker (0.45f) : kKeyEdge;
        float edgeW        = active ? 2.2f : 1.0f;

        if (isRoot && ! active)
        {
            edge  = kAccent.darker (0.15f);
            edgeW = 2.0f;
        }
        else if (isRoot && active)
        {
            edgeW = 3.0f;
        }

        // 键身
        g.setColour (fill);
        g.fillRect (kx + 0.5f, top + press, w - 1.0f, h - press);

        // 顶部高光（未按下时才有立体感）
        if (! active)
        {
            g.setColour (juce::Colour (0x22ffffff));
            g.fillRect (kx + 1.0f, top + 1.0f, w - 2.0f, h * 0.10f);
            g.setColour (juce::Colour (0x14000000));
            g.fillRect (kx + 1.0f, top + h - 7.0f, w - 2.0f, 6.0f);
        }

        // 边框
        g.setColour (edge);
        g.drawRect (kx + 0.5f, top + press, w - 1.0f, h - press, edgeW);

        // 按下时的顶部亮条
        if (active)
        {
            g.setColour (juce::Colours::white.withAlpha (0.55f));
            g.fillRect (kx + 2.0f, top + press + 1.5f, w - 4.0f, 2.0f);
        }

        // C 音标注
        if (n % 12 == 0)
        {
            g.setColour (active ? juce::Colours::white : juce::Colour (0xff8e8e93));
            g.setFont (juce::Font (9.0f, juce::Font::bold));
            g.drawText ("C" + juce::String (n / 12 - 1),
                        (int) kx, (int) (top + h - 16.0f), (int) w, 13,
                        juce::Justification::centred, false);
        }
    }

    // ── 黑键 ──
    for (size_t i = 0; i < whites.size(); ++i)
    {
        const int n = whites[i] + 1;
        if (n > highNote || ! ChordTheory::isBlackKey (n % 12))
            continue;

        const float cx     = x0 + (float) (i + 1) * w;
        const float bw     = w * 0.60f;
        const float bx     = cx - bw * 0.5f;
        const bool  held   = snap.held.count (n) > 0;
        const bool  sust   = snap.sustained.count (n) > 0;
        const bool  active = held || sust;
        const bool  isRoot = (rootPc >= 0) && (n % 12 == rootPc);

        const float press = active ? 2.0f : 0.0f;
        juce::Colour fill = active ? (held ? kActiveB : kSustainB) : kBlackKey;
        juce::Colour edge = active ? juce::Colours::white.withAlpha (0.8f) : juce::Colour (0xff3a3a3c);
        float edgeW       = active ? 2.0f : 1.0f;

        if (isRoot)
        {
            edge  = active ? juce::Colours::white : kAccent;
            edgeW = 2.4f;
        }

        g.setColour (fill);
        g.fillRect (bx, top + press, bw, bh - press);

        // 顶部高光
        g.setColour (active ? juce::Colours::white.withAlpha (0.35f)
                            : juce::Colour (0xff4a4a4f));
        g.fillRect (bx + 1.5f, top + press + 1.5f, bw - 3.0f, bh * 0.16f);

        g.setColour (edge);
        g.drawRect (bx, top + press, bw, bh - press, edgeW);
    }

    // ── 八度分隔线（每个 C 左侧一条细线，帮助定位）──
    g.setColour (juce::Colour (0x33000000));
    for (size_t i = 0; i < whites.size(); ++i)
    {
        if (whites[i] % 12 == 0 && i > 0)
        {
            const float kx = x0 + (float) i * w;
            g.drawLine (kx, top, kx, top + h, 1.0f);
        }
    }
}
void ChordDisplayEditor::drawSidebar (juce::Graphics& g, juce::Rectangle<int> area)
{
    if (snap.chord.name.isEmpty())
    {
        g.setColour (kFaint);
        g.setFont (juce::Font (28.0f));
        g.drawText ("-", area, juce::Justification::centred, false);
        return;
    }

    auto r = area;

    // 和弦名（大字）
    g.setColour (kAccent);
    g.setFont (juce::Font (64.0f, juce::Font::bold));
    g.drawText (snap.chord.name, r.removeFromTop (86),
                juce::Justification::centred, false);

    // 中文类型
    if (snap.chord.cn.isNotEmpty())
    {
        g.setColour (kText);
        g.setFont (juce::Font (18.0f));
        g.drawText (snap.chord.cn, r.removeFromTop (30),
                    juce::Justification::centred, false);
    }

    r.removeFromTop (10);

    // 音级
    if (! snap.chord.tones.empty())
    {
        juce::StringArray arr;
        for (int pc : snap.chord.tones)
            arr.add (ChordTheory::noteName (pc));
        g.setColour (kDim);
        g.setFont (juce::Font (17.0f));
        g.drawText (arr.joinIntoString ("   "), r.removeFromTop (26),
                    juce::Justification::centred, false);
    }

    // 转位提示
    if (snap.chord.root >= 0 && snap.chord.bass != snap.chord.root)
    {
        g.setColour (kFaint);
        g.setFont (juce::Font (13.0f));
        g.drawText (juce::String::fromUTF8 (u8"· 转位"),
                    r.removeFromTop (22), juce::Justification::centred, false);
    }

    // 实际按下的音（带八度）
    r.removeFromTop (14);
    if (! snap.sounding.empty())
    {
        juce::StringArray arr;
        for (int n : snap.sounding)
            arr.add (ChordTheory::midiName (n));
        g.setColour (kFaint);
        g.setFont (juce::Font (13.0f));
        g.drawFittedText (arr.joinIntoString ("  "), r.removeFromTop (44),
                          juce::Justification::centred, 2);
    }
}
