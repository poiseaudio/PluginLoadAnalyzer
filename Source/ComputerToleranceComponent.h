#pragma once

#include <JuceHeader.h>
#include "HostEngine.h"

class ComputerToleranceComponent final : public juce::Component
{
public:
    ComputerToleranceComponent();
    void updateSnapshot (const HostEngine::Snapshot& snapshot);

private:
    void paint (juce::Graphics& g) override;
    HostEngine::Snapshot snapshot;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (ComputerToleranceComponent)
};
