#pragma once

#include <JuceHeader.h>
#include "HostEngine.h"
#include "ReferenceModel.h"
#include <deque>

class DashboardComponent final : public juce::Component
{
public:
    DashboardComponent();

    void updateSnapshot (const HostEngine::Snapshot& snapshot);
    void setNormalPluginBaseline (double cpuPercent) noexcept;
    void clearHistory();

private:
    void paint (juce::Graphics& g) override;
    void drawGauge (juce::Graphics& g, juce::Rectangle<float> area, const ReferenceModel::Metrics& metrics);
    void drawSummary (juce::Graphics& g, juce::Rectangle<float> area, const ReferenceModel::Metrics& metrics);
    void drawHistory (juce::Graphics& g, juce::Rectangle<float> area);
    void drawRamMatrix (juce::Graphics& g, juce::Rectangle<float> area, const ReferenceModel::Metrics& metrics);
    void drawReferenceComparison (juce::Graphics& g, juce::Rectangle<float> area);

    HostEngine::Snapshot snapshot;
    std::deque<double> history;
    juce::int64 lastHistoryTime = 0;
    double normalPluginBaseline = 2.0;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (DashboardComponent)
};
