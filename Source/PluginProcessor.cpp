#include "PluginProcessor.h"
#include "PluginEditor.h"

// ─────────────────────────────────────────────────────────────
//  处理器实现
// ─────────────────────────────────────────────────────────────

namespace
{
    // Krumhansl-Schmuckler 调性轮廓
    const double majorProfile[12] = { 6.35, 2.23, 3.48, 2.33, 4.38, 4.09,
                                      2.52, 5.19, 2.39, 3.66, 2.29, 2.88 };
    const double minorProfile[12] = { 6.33, 2.68, 3.52, 5.38, 2.60, 3.53,
                                      2.54, 4.75, 3.98, 2.69, 3.34, 3.17 };
}

ChordDisplayProcessor::ChordDisplayProcessor()
    : AudioProcessor (BusesProperties()    // 乐器：无音频输入，有立体声输出（静音）
                        .withOutput ("Output", juce::AudioChannelSet::stereo(), true))
{
}

std::set<int> ChordDisplayProcessor::sounding() const
{
    std::set<int> s = held;
    s.insert (sustained.begin(), sustained.end());
    return s;
}

void ChordDisplayProcessor::handleMidi (const juce::MidiMessage& m)
{
    if (m.isNoteOn())
    {
        const int note = m.getNoteNumber();
        held.insert (note);
        sustained.erase (note);
        pcHist[((note % 12) + 12) % 12] += 1;
        dirty = true;
    }
    else if (m.isNoteOff())
    {
        const int note = m.getNoteNumber();
        held.erase (note);
        if (pedalDown)
            sustained.insert (note);
        else
            sustained.erase (note);
        dirty = true;
    }
    else if (m.isController())
    {
        const int cc  = m.getControllerNumber();
        const int val = m.getControllerValue();

        if (cc == 64)   // Sustain
        {
            const bool was = pedalDown;
            pedalDown = (val >= 64);
            if (was && ! pedalDown)
                sustained.clear();          // 松开踏板：所有延音音立即消失
            dirty = true;
        }
        else if (cc == 123)                 // All Notes Off
        {
            held.clear();
            sustained.clear();
            dirty = true;
        }
    }
}

void ChordDisplayProcessor::processBlock (juce::AudioBuffer<float>& buffer,
                                          juce::MidiBuffer& midiMessages)
{
    buffer.clear();

    {
        const juce::ScopedLock sl (lock);

        for (const auto meta : midiMessages)
            handleMidi (meta.getMessage());

        if (dirty)
        {
            recomputeKey();
            cachedChord = ChordTheory::analyse (sounding());
            const juce::String nm = cachedChord.name;
            if (cachedChord.exact && (cachedHistory.isEmpty() || cachedHistory[cachedHistory.size() - 1] != nm))
            {
                cachedHistory.add (nm);
                while (cachedHistory.size() > 8) cachedHistory.remove (0);
            }
            dirty = false;
        }
    }

    // MIDI 直通：不做任何修改，保持原样输出
}

void ChordDisplayProcessor::recomputeKey()
{
    int total = 0;
    for (int i = 0; i < 12; ++i) total += pcHist[i];

    if (total < 6)
    {
        cachedKey = "No Key";
        return;
    }

    double bestScore = -1e18;
    int bestRoot = 0;
    bool bestMajor = true;

    for (int root = 0; root < 12; ++root)
    {
        double sMaj = 0.0, sMin = 0.0;
        for (int i = 0; i < 12; ++i)
        {
            const double h = (double) pcHist[(root + i) % 12];
            sMaj += h * majorProfile[i];
            sMin += h * minorProfile[i];
        }

        if (sMaj > bestScore) { bestScore = sMaj; bestRoot = root; bestMajor = true; }
        if (sMin > bestScore) { bestScore = sMin; bestRoot = root; bestMajor = false; }
    }

    cachedKey = ChordTheory::noteName (bestRoot)
              + (bestMajor ? " Major" : " Minor");
}

ChordDisplayProcessor::Snapshot ChordDisplayProcessor::getSnapshot() const
{
    Snapshot s;

    {
        const juce::ScopedLock sl (lock);
        s.held      = held;
        s.sustained = sustained;
        s.pedalDown = pedalDown;

        for (int n : held)      s.sounding.insert (n);
        for (int n : sustained) s.sounding.insert (n);
    }

    // 分析放在锁外（纯计算，不碰状态）
    s.chord   = ChordTheory::analyse (s.sounding);
    s.keyName = cachedKey;
    s.history = cachedHistory;

    return s;
}

juce::AudioProcessorEditor* ChordDisplayProcessor::createEditor()
{
    return new ChordDisplayEditor (*this);
}

// ─────────────────────────────────────────────────────────────
//  工厂
// ─────────────────────────────────────────────────────────────

juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter()
{
    return new ChordDisplayProcessor();
}
