#pragma once

#include <JuceHeader.h>
#include <set>
#include <array>
#include <vector>
#include <string>
#include <atomic>

// ─────────────────────────────────────────────────────────────
//  音名与和弦模板
// ─────────────────────────────────────────────────────────────
namespace ChordTheory
{
    inline const char* sharpNames[12] = { "C","C#","D","D#","E","F","F#","G","G#","A","A#","B" };
    inline const char* flatNames[12]  = { "C","Db","D","Eb","E","F","Gb","G","Ab","A","Bb","B" };

    // 降号优先的音级（R&B / 流行常用）
    inline bool preferFlat (int pc)
    {
        return pc == 1 || pc == 3 || pc == 6 || pc == 8 || pc == 10;
    }

    inline juce::String noteName (int pc, bool useFlat = true)
    {
        pc = ((pc % 12) + 12) % 12;
        return (useFlat && preferFlat (pc)) ? flatNames[pc] : sharpNames[pc];
    }

    inline juce::String midiName (int note)
    {
        return noteName (note % 12) + juce::String (note / 12 - 1);
    }

    // 字母名 -> 白键序号
    inline int letterIndex (char c)
    {
        switch (c)
        {
            case 'C': return 0;
            case 'D': return 1;
            case 'E': return 2;
            case 'F': return 3;
            case 'G': return 4;
            case 'A': return 5;
            case 'B': return 6;
            default:  return 0;
        }
    }

    // 音级 -> 本位字母
    inline char baseLetter (int pc)
    {
        static const char t[12] = { 'C','C','D','D','E','F','F','G','G','A','A','B' };
        return t[((pc % 12) + 12) % 12];
    }

    inline bool isBlackKey (int pc)
    {
        pc = ((pc % 12) + 12) % 12;
        return pc == 1 || pc == 3 || pc == 6 || pc == 8 || pc == 10;
    }

    // 全音阶序号（C4 = 28），用于五线谱定位
    inline int diatonicIndex (int note)
    {
        const int octave = note / 12 - 1;
        return octave * 7 + letterIndex (baseLetter (note % 12));
    }

    struct ChordTemplate
    {
        const char* suffix;
        std::vector<int> intervals;
        int priority;
    };

    // 模板按优先级从高到低排列
    inline const std::vector<ChordTemplate>& templates()
    {
        static const std::vector<ChordTemplate> t = {
            { "",       {0,4,7},          100 },
            { "m",      {0,3,7},           99 },
            { "7",      {0,4,7,10},        98 },
            { "maj7",   {0,4,7,11},        97 },
            { "m7",     {0,3,7,10},        96 },
            { "sus4",   {0,5,7},           90 },
            { "sus2",   {0,2,7},           89 },
            { "dim",    {0,3,6},           85 },
            { "aug",    {0,4,8},           84 },
            { "6",      {0,4,7,9},         80 },
            { "m6",     {0,3,7,9},         79 },
            { "m7b5",   {0,3,6,10},        78 },
            { "dim7",   {0,3,6,9},         77 },
            { "mMaj7",  {0,3,7,11},        76 },
            { "5",      {0,7},             70 },
            { "add9",   {0,4,7,14},        65 },
            { "madd9",  {0,3,7,14},        64 },
            { "9",      {0,4,7,10,14},     60 },
            { "m9",     {0,3,7,10,14},     59 },
            { "maj9",   {0,4,7,11,14},     58 },
            { "69",     {0,4,7,9,14},      57 },
            { "11",     {0,4,7,10,14,17},  50 },
            { "13",     {0,4,7,10,14,17,21}, 45 },
            { "7sus4",  {0,5,7,10},        44 },
            { "maj7#5", {0,4,8,11},        43 },
            // ── 爵士变化属和弦（alt）与扩展 ──
            { "7alt",   {0,4,10,1,3,6,8},  42 },
            { "7b9#9",  {0,4,10,1,3},      41 },
            { "7#9",    {0,4,10,3},        40 },
            { "7b9",    {0,4,10,1},        39 },
            { "7#11",   {0,4,10,6},        38 },
            { "7b13",   {0,4,10,8},        37 },
            { "m11",    {0,3,10,2,5},      36 },
            { "maj7#11",{0,4,11,6},        35 },
            { "m13",    {0,3,10,2,5,9},    34 },
            { "13b9",   {0,4,10,1,9,2},    33 },
            { "13#11",  {0,4,10,9,2,6},    32 },
        };
        return t;
    }

    inline juce::String qualityCN (const juce::String& suffix)
    {
        if (suffix == "")       return juce::String::fromUTF8 (u8"大三和弦");
        if (suffix == "m")      return juce::String::fromUTF8 (u8"小三和弦");
        if (suffix == "dim")    return juce::String::fromUTF8 (u8"减三和弦");
        if (suffix == "aug")    return juce::String::fromUTF8 (u8"增三和弦");
        if (suffix == "sus2")   return juce::String::fromUTF8 (u8"挂二和弦");
        if (suffix == "sus4")   return juce::String::fromUTF8 (u8"挂四和弦");
        if (suffix == "5")      return juce::String::fromUTF8 (u8"强力和弦");
        if (suffix == "6")      return juce::String::fromUTF8 (u8"大六和弦");
        if (suffix == "m6")     return juce::String::fromUTF8 (u8"小六和弦");
        if (suffix == "maj7")   return juce::String::fromUTF8 (u8"大七和弦");
        if (suffix == "m7")     return juce::String::fromUTF8 (u8"小七和弦");
        if (suffix == "7")      return juce::String::fromUTF8 (u8"属七和弦");
        if (suffix == "m7b5")   return juce::String::fromUTF8 (u8"半减七和弦");
        if (suffix == "dim7")   return juce::String::fromUTF8 (u8"减七和弦");
        if (suffix == "mMaj7")  return juce::String::fromUTF8 (u8"小大七和弦");
        if (suffix == "maj7#5") return juce::String::fromUTF8 (u8"增七和弦");
        if (suffix == "7sus4")  return juce::String::fromUTF8 (u8"属七挂四");
        if (suffix == "add9")   return juce::String::fromUTF8 (u8"加九和弦");
        if (suffix == "madd9")  return juce::String::fromUTF8 (u8"小加九和弦");
        if (suffix == "9")      return juce::String::fromUTF8 (u8"属九和弦");
        if (suffix == "m9")     return juce::String::fromUTF8 (u8"小九和弦");
        if (suffix == "maj9")   return juce::String::fromUTF8 (u8"大九和弦");
        if (suffix == "69")     return juce::String::fromUTF8 (u8"六九和弦");
        if (suffix == "11")     return juce::String::fromUTF8 (u8"十一和弦");
        if (suffix == "13")     return juce::String::fromUTF8 (u8"十三和弦");
        return {};
    }

    struct ChordInfo
    {
        juce::String name;
        juce::String suffix;
        juce::String cn;
        int root = -1;
        int bass = -1;
        std::vector<int> tones;
        bool exact = false;

        bool isNull() const { return name.isEmpty(); }
    };

    inline ChordInfo analyse (const std::set<int>& notes)
    {
        ChordInfo out;
        if (notes.empty())
            return out;

        std::array<bool, 12> pcSet {};
        for (int n : notes)
            pcSet[((n % 12) + 12) % 12] = true;

        const int bassPc = ((*notes.begin() % 12) + 12) % 12;

        int bestScore = -1000;
        int bestRoot = -1;
        const ChordTemplate* bestTpl = nullptr;
        bool bestExact = false;

        for (int root = 0; root < 12; ++root)
        {
            std::array<bool, 12> rel {};
            for (int pc = 0; pc < 12; ++pc)
                if (pcSet[pc])
                    rel[((pc - root) % 12 + 12) % 12] = true;

            for (const auto& tpl : templates())
            {
                std::array<bool, 12> tmpl {};
                for (int iv : tpl.intervals)
                    tmpl[iv % 12] = true;

                const juce::String sufName (tpl.suffix);

                // 属和弦类：五音可弹可不弹，不算多余音
                const bool isDominant = (sufName == "7" || sufName == "9" || sufName == "11"
                                      || sufName == "13" || sufName == "7b9" || sufName == "7#9"
                                      || sufName == "7b9#9" || sufName == "7#11" || sufName == "7b13"
                                      || sufName == "7alt" || sufName == "13b9" || sufName == "13#11"
                                      || sufName == "7sus4" || sufName == "69");

                int missing = 0, extra = 0;
                for (int pc = 0; pc < 12; ++pc)
                {
                    if (tmpl[pc] && ! rel[pc]) ++missing;
                    if (! tmpl[pc] && rel[pc])
                    {
                        if (isDominant && pc == 7) continue;   // 五音豁免
                        ++extra;
                    }
                }

                // 统计命中的模板音数
                int hit = 0;
                for (int pc = 0; pc < 12; ++pc)
                    if (tmpl[pc] && rel[pc]) ++hit;

                const bool exact = (missing == 0 && extra == 0);

                // 爵士扩展和弦（alt / 9 / 11 / 13 系）允许省略更多音——
                // 实际的钢琴 voicing 通常只弹根-3-7 或 根-3-b9-#9，
                // 变化五音、九音、十一音都经常不弹
                int maxMiss = 2;
                if (sufName == "7alt" || sufName == "13b9" || sufName == "13#11"
                    || sufName == "11" || sufName == "m11" || sufName == "m13"
                    || sufName == "13" || sufName == "9" || sufName == "m9"
                    || sufName == "maj9" || sufName == "69")
                    maxMiss = 4;

                if (! exact)
                {
                    if (missing > maxMiss || extra > 0)
                        continue;
                    if (hit < 2)
                        continue;
                }

                // ── 评分 ──
                // 命中音数主导；缺音扣分要重，否则低音加成会把错根音顶上去
                int score = hit * 40;
                score += tpl.priority / 4;
                if (exact) score += 150;
                if (root == bassPc) score += 18;    // 低音加成从 30 降到 18
                score -= missing * 25;              // 缺音扣分从 15 提到 25
                if (sufName == "7alt") score += 8;  // alt 指纹优先

                if (score > bestScore)
                {
                    bestScore = score;
                    bestRoot = root;
                    bestTpl = &tpl;
                    bestExact = exact;
                }
            }
        }

        if (bestRoot < 0 || bestTpl == nullptr)
        {
            // 无法识别，列音级
            juce::StringArray arr;
            for (int pc = 0; pc < 12; ++pc)
                if (pcSet[pc])
                    arr.add (noteName (pc));
            out.name = "(" + arr.joinIntoString (" ") + ")";
            out.bass = bassPc;
            for (int pc = 0; pc < 12; ++pc)
                if (pcSet[pc]) out.tones.push_back (pc);
            return out;
        }

        out.root   = bestRoot;
        out.bass   = bassPc;
        out.suffix = bestTpl->suffix;
        out.cn     = qualityCN (out.suffix);
        out.exact  = bestExact;
        // 只有缺失「决定和弦性质」的音（三音/五音）才标问号；
        // 缺九音、十一音这类扩展音属于正常省略，不标问号
        // 缺失音用 no3 / no5 标注
        juce::String missTag;
        if (! bestExact)
        {
            std::array<bool, 12> rel2 {};
            for (int pc = 0; pc < 12; ++pc)
                if (pcSet[pc])
                    rel2[((pc - bestRoot) % 12 + 12) % 12] = true;
            const bool hasThird = rel2[3] || rel2[4];
            // 五音省略是和声惯例，不标注；只有三音缺失才需要在名字里体现
            if (! hasThird) missTag << "(no3)";
        }
        // 转位用斜杠低音写法：F7/Eb 比 "F7 · 转位" 更明确
        juce::String slash;
        if (bassPc != bestRoot)
            slash << "/" << noteName (bassPc);
        out.name   = noteName (bestRoot) + out.suffix + missTag + slash;

        for (int iv : bestTpl->intervals)
            out.tones.push_back (((bestRoot + iv) % 12 + 12) % 12);

        return out;
    }
}

// ─────────────────────────────────────────────────────────────
//  处理器
// ─────────────────────────────────────────────────────────────
class ChordDisplayProcessor : public juce::AudioProcessor
{
public:
    ChordDisplayProcessor();
    ~ChordDisplayProcessor() override = default;

    // ── AudioProcessor 接口 ──
    void prepareToPlay (double sampleRate, int samplesPerBlock) override
    {
        juce::ignoreUnused (sampleRate, samplesPerBlock);
        // 采样率 / 缓冲区变化时清空状态，避免残留音符卡住
        const juce::ScopedLock sl (lock);
        held.clear();
        sustained.clear();
        pedalDown = false;
        cachedHistory.clear();
        dirty = true;
    }
    void releaseResources() override {}
    void processBlock (juce::AudioBuffer<float>&, juce::MidiBuffer&) override;

    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override { return true; }

    const juce::String getName() const override { return "Chord Display"; }
    bool acceptsMidi() const override { return true; }
    bool producesMidi() const override { return false; }
    bool isMidiEffect() const override { return false; }
    double getTailLengthSeconds() const override { return 0.0; }

    int getNumPrograms() override { return 1; }
    int getCurrentProgram() override { return 0; }
    void setCurrentProgram (int) override {}
    const juce::String getProgramName (int) override { return {}; }
    void changeProgramName (int, const juce::String&) override {}

    void getStateInformation (juce::MemoryBlock&) override {}
    void setStateInformation (const void*, int) override {}

    // ── 供编辑器读取的状态（加锁访问）──
    struct Snapshot
    {
        std::set<int> sounding;
        std::set<int> held;
        std::set<int> sustained;
        bool pedalDown = false;
        ChordTheory::ChordInfo chord;
        juce::StringArray history;
        juce::String keyName;
    };

    Snapshot getSnapshot() const;

private:
    void handleMidi (const juce::MidiMessage& m);
    std::set<int> sounding() const;
    void recomputeKey();

    mutable juce::CriticalSection lock;

    std::set<int> held, sustained;
    bool pedalDown = false;
    std::array<int, 12> pcHist {};

    // 缓存的分析结果
    ChordTheory::ChordInfo cachedChord;
    juce::StringArray cachedHistory;
    juce::String cachedKey { "No Key" };
    bool dirty = true;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (ChordDisplayProcessor)
};
