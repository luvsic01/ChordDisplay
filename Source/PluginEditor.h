#pragma once

#include <JuceHeader.h>
#include "PluginProcessor.h"

class ChordDisplayEditor : public juce::AudioProcessorEditor,
                           private juce::Timer
{
public:
    explicit ChordDisplayEditor (ChordDisplayProcessor&);
    ~ChordDisplayEditor() override = default;

    void paint (juce::Graphics&) override;
    void resized() override;

private:
    void timerCallback() override;

    void drawStaff   (juce::Graphics&, juce::Rectangle<int> area);
    void drawNotes   (juce::Graphics&, juce::Rectangle<int> area);
    void drawPiano   (juce::Graphics&, juce::Rectangle<int> area);
    void drawHeader  (juce::Graphics&, juce::Rectangle<int> area);
    void drawSidebar (juce::Graphics&, juce::Rectangle<int> area);

    ChordDisplayProcessor& proc;
    ChordDisplayProcessor::Snapshot snap;

    // 缓存的布局参数
    float staffTop    = 0.0f;   // 高音谱表最下线的 y
    float staffBottom = 0.0f;   // 低音谱表最下线的 y
    int   staffLeft   = 0;
    int   staffRight  = 0;

    static constexpr int lowNote  = 21;    // A0
    static constexpr int highNote = 108;   // C8

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (ChordDisplayEditor)
};
