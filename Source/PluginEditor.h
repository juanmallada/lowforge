#pragma once
#include <JuceHeader.h>
#include "PluginProcessor.h"

class LowForgeEditor : public juce::AudioProcessorEditor,
                       private juce::Timer
{
public:
    explicit LowForgeEditor (LowForgeProcessor& p);
    ~LowForgeEditor() override;
    void paint (juce::Graphics& g) override;
    void resized() override;

private:
    LowForgeProcessor& proc;
    struct Impl;
    std::unique_ptr<Impl> impl;
    void timerCallback() override;
    void mouseDown (const juce::MouseEvent& e) override;
    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (LowForgeEditor)
};
