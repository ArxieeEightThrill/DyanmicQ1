#pragma once
#include <JuceHeader.h>
#include "PluginProcessor.h"

class DynamicQ1Editor : public juce::AudioProcessorEditor
{
public:
    explicit DynamicQ1Editor (DynamicQ1Processor&);
    ~DynamicQ1Editor() override;
    void paint (juce::Graphics&) override;
    void resized() override;

private:
    std::unique_ptr<juce::Component> view;
    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (DynamicQ1Editor)
};
