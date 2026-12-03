#include "DashboardComponent.h"
#include "PoiseTheme.h"
#include "LoadColours.h"

#include <algorithm>
#include <cmath>
#include <limits>

namespace
{

juce::Font mono (float height, bool = false)
{
    return juce::Font (juce::FontOptions (PoiseTheme::fontFamily(),
                                         height,
                                         juce::Font::plain));
}

void drawText (juce::Graphics& g,
               const juce::String& value,
               juce::Rectangle<float> area,
               float size,
               juce::Colour colour,
               bool bold = false,
               juce::Justification justification = juce::Justification::centredLeft)
{
    g.setFont (mono (size, bold));
    g.setColour (colour);
    g.drawText (value, area.toNearestInt(), justification, false);
}

void drawPanel (juce::Graphics& g, juce::Rectangle<float> area, const juce::String& title)
{
    g.setColour (PoiseTheme::panel());
    g.fillRoundedRectangle (area, 6.0f);
    g.setColour (PoiseTheme::border());
    g.drawRoundedRectangle (area, 6.0f, 1.0f);
    drawText (g, title, area.reduced (12.0f, 6.0f).withHeight (20.0f), 10.0f, PoiseTheme::secondary(), true);
    g.setColour (PoiseTheme::border());
    g.drawHorizontalLine (static_cast<int> (area.getY() + 32.0f), area.getX() + 12.0f, area.getRight() - 12.0f);
}

juce::Colour colourForLoad (double cpu)
{
    return LoadColours::cpuText (cpu);
}

juce::String instancesText (int value, bool unlimited)
{
    return unlimited || value == std::numeric_limits<int>::max() ? "Unbounded" : juce::String (value);
}
}

DashboardComponent::DashboardComponent()
{
    setOpaque (true);
}

void DashboardComponent::setNormalPluginBaseline (double cpuPercent) noexcept
{
    normalPluginBaseline = std::max (0.1, cpuPercent);
}

void DashboardComponent::clearHistory()
{
    history.clear();
    lastHistoryTime = 0;
    repaint();
}

void DashboardComponent::updateSnapshot (const HostEngine::Snapshot& newSnapshot)
{
    snapshot = newSnapshot;
    const auto now = juce::Time::currentTimeMillis();
    if (snapshot.measuring && now - lastHistoryTime >= 100)
    {
        history.push_back (snapshot.currentCpu);
        while (history.size() > 600)
            history.pop_front();
        lastHistoryTime = now;
    }
    repaint();
}

void DashboardComponent::paint (juce::Graphics& g)
{
    g.fillAll (PoiseTheme::background());
    const auto metrics = ReferenceModel::calculate (snapshot.currentCpu,
                                                    snapshot.memoryDeltaMb,
                                                    snapshot.logicalCores,
                                                    normalPluginBaseline,
                                                    snapshot.sampleRate,
                                                    snapshot.bufferSize);
    auto area = getLocalBounds().toFloat().reduced (4.0f);
    const auto top = area.removeFromTop (std::min (350.0f, area.getHeight() * 0.52f));
    area.removeFromTop (10.0f);
    const auto gaugeWidth = std::min (380.0f, top.getWidth() * 0.40f);
    auto gaugeArea = top.withWidth (gaugeWidth);
    auto summaryArea = top.withTrimmedLeft (gaugeWidth + 10.0f);
    drawGauge (g, gaugeArea, metrics);
    drawSummary (g, summaryArea, metrics);

    const auto leftWidth = area.getWidth() * 0.48f;
    auto ramArea = area.withWidth (leftWidth);
    auto referenceArea = area.withTrimmedLeft (leftWidth + 10.0f);
    drawRamMatrix (g, ramArea, metrics);
    drawReferenceComparison (g, referenceArea);
}

void DashboardComponent::drawGauge (juce::Graphics& g,
                                    juce::Rectangle<float> area,
                                    const ReferenceModel::Metrics&)
{
    drawPanel (g, area, "LIVE CPU / ONE CORE");
    auto content = area.reduced (16.0f, 12.0f).withTrimmedTop (28.0f);
    const auto radius = std::min (content.getWidth() * 0.40f, 116.0f);
    const juce::Point<float> centre (content.getCentreX(), content.getY() + radius + 12.0f);
    const auto hasReading = snapshot.loaded && snapshot.measuring;
    const auto loadColour = hasReading ? colourForLoad (snapshot.currentCpu) : PoiseTheme::secondary();

    juce::Path track;
    for (int index = 0; index <= 80; ++index)
    {
        const auto angle = juce::MathConstants<float>::pi
                           + juce::MathConstants<float>::pi * static_cast<float> (index) / 80.0f;
        const juce::Point<float> point (centre.x + std::cos (angle) * radius,
                                        centre.y + std::sin (angle) * radius);
        if (index == 0) track.startNewSubPath (point);
        else track.lineTo (point);
    }
    g.setColour (hasReading ? LoadColours::cpu (snapshot.currentCpu) : PoiseTheme::border());
    g.strokePath (track, juce::PathStrokeType (9.0f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));

    for (int value = 0; value <= 100; value += 10)
    {
        const auto angle = juce::MathConstants<float>::pi
                           + juce::MathConstants<float>::pi * static_cast<float> (value) / 100.0f;
        const auto cosine = std::cos (angle);
        const auto sine = std::sin (angle);
        g.setColour (PoiseTheme::secondary());
        g.drawLine (centre.x + cosine * (radius - 12.0f), centre.y + sine * (radius - 12.0f),
                    centre.x + cosine * (radius - 20.0f), centre.y + sine * (radius - 20.0f), 1.0f);
        const juce::Rectangle<float> labelArea (centre.x + cosine * (radius - 35.0f) - 14.0f,
                                                centre.y + sine * (radius - 35.0f) - 7.0f, 28.0f, 14.0f);
        drawText (g, juce::String (value), labelArea, 9.0f, PoiseTheme::secondary(), false, juce::Justification::centred);
    }

    const auto needleAngle = juce::MathConstants<float>::pi
                             + juce::MathConstants<float>::pi * static_cast<float> (std::clamp (snapshot.currentCpu, 0.0, 100.0)) / 100.0f;
    g.setColour (loadColour);
    g.drawLine (centre.x, centre.y,
                centre.x + std::cos (needleAngle) * (radius - 25.0f),
                centre.y + std::sin (needleAngle) * (radius - 25.0f), 2.5f);
    g.setColour (hasReading ? LoadColours::cpu (snapshot.currentCpu) : PoiseTheme::border());
    g.fillEllipse (centre.x - 5.0f, centre.y - 5.0f, 10.0f, 10.0f);

    drawText (g, juce::String (snapshot.currentCpu, 1) + "%",
              juce::Rectangle<float> (centre.x - 90.0f, centre.y + 12.0f, 180.0f, 40.0f),
              30.0f, loadColour, true, juce::Justification::centred);
    drawText (g, snapshot.measuring ? "MEASURING" : "MEASURE TO BEGIN",
              juce::Rectangle<float> (centre.x - 100.0f, centre.y + 58.0f, 200.0f, 18.0f),
              9.0f, PoiseTheme::secondary(), true, juce::Justification::centred);

    auto chartArea = content.withTrimmedTop (radius + 102.0f);
    if (chartArea.getHeight() > 60.0f)
        drawHistory (g, chartArea);
}

void DashboardComponent::drawSummary (juce::Graphics& g,
                                      juce::Rectangle<float> area,
                                      const ReferenceModel::Metrics& metrics)
{
    drawPanel (g, area, snapshot.loaded ? snapshot.pluginName.toUpperCase() : "NO PLUGIN LOADED");
    auto content = area.reduced (18.0f, 12.0f).withTrimmedTop (34.0f);
    const auto hasReading = snapshot.loaded && snapshot.measuring;
    const auto loadInk = hasReading ? colourForLoad (snapshot.currentCpu) : PoiseTheme::secondary();
    const auto hero = content.removeFromTop (112.0f);
    drawText (g, juce::String (metrics.equivalentNormalPlugins, 1) + " x",
              hero.withHeight (48.0f), 34.0f, loadInk, true);
    drawText (g, "EQUIVALENT NORMAL PLUGIN INSTANCES",
              hero.withY (hero.getY() + 48.0f).withHeight (18.0f), 10.0f, PoiseTheme::secondary(), true);
    drawText (g, hasReading ? ReferenceModel::loadClass (snapshot.currentCpu) : "NOT MEASURING",
              hero.withY (hero.getY() + 67.0f).withHeight (18.0f), 10.0f,
              loadInk, true);
    const std::array<const char*, 5> bands { "<1%", "1-3%", "3-7%", "7-15%", "15%+" };
    const auto legendWidth = hero.getWidth() / 5.0f;
    for (int index = 0; index < 5; ++index)
    {
        const auto tint = LoadColours::band (static_cast<ReferenceModel::LoadBand> (index));
        const auto chip = juce::Rectangle<float> (hero.getX() + legendWidth * static_cast<float> (index),
                                                 hero.getY() + 91.0f, legendWidth - 5.0f, 5.0f);
        g.setColour (tint);
        g.fillRoundedRectangle (chip, 2.0f);
        drawText (g, bands[static_cast<std::size_t> (index)], chip.withY (chip.getY() + 6.0f).withHeight (12.0f),
                  8.0f, PoiseTheme::secondary());
    }

    const std::array<std::pair<juce::String, juce::String>, 6> rows {
        std::pair { "DSP TIME / BUFFER", juce::String (metrics.pluginBufferTimeMs, 3) + " ms / " + juce::String (metrics.bufferWindowMs, 2) + " ms" },
        std::pair { "SAFE INSTANCES / CORE", instancesText (metrics.safeInstancesPerCore, metrics.unlimitedInstances) },
        std::pair { "WHOLE-MACHINE CAPACITY", instancesText (metrics.wholeMachineInstances, metrics.unlimitedInstances) },
        std::pair { "32-TRACK MIX", juce::String (metrics.mix32CpuPercent, 0) + "% / " + juce::String (metrics.mix32CoreEquivalents, 1) + " cores" },
        std::pair { "PLUGIN MEMORY DELTA", juce::String (snapshot.memoryDeltaMb, 1) + " MB" },
        std::pair { "PEAK / AVERAGE / MIN", juce::String (snapshot.peakCpu, 1) + "% / " + juce::String (snapshot.averageCpu, 1) + "% / " + juce::String (snapshot.minimumCpu, 1) + "%" }
    };
    const auto rowHeight = std::min (32.0f, content.getHeight() / static_cast<float> (rows.size()));
    int rowIndex = 0;
    const auto ramShare = snapshot.memoryDeltaMb / static_cast<double> (std::max (1, juce::SystemStats::getMemorySizeInMegabytes())) * 100.0;
    for (const auto& row : rows)
    {
        auto rowArea = content.removeFromTop (rowHeight);
        drawText (g, row.first, rowArea.withWidth (rowArea.getWidth() * 0.48f), 9.0f, PoiseTheme::secondary(), true);
        const auto valueColour = ! hasReading ? PoiseTheme::text()
            : rowIndex == 4 ? LoadColours::cpuText (ramShare)
                            : loadInk;
        drawText (g, row.second, rowArea.withTrimmedLeft (rowArea.getWidth() * 0.48f), 12.0f, valueColour, true,
                  juce::Justification::centredRight);
        g.setColour (PoiseTheme::border());
        g.drawLine (rowArea.getX(), rowArea.getBottom() - 1.0f, rowArea.getRight(), rowArea.getBottom() - 1.0f, 0.5f);
        ++rowIndex;
    }
}

void DashboardComponent::drawHistory (juce::Graphics& g, juce::Rectangle<float> area)
{
    auto graph = area.reduced (4.0f, 2.0f);
    g.setColour (PoiseTheme::surface());
    g.fillRoundedRectangle (graph, 4.0f);
    g.setColour (PoiseTheme::border());
    g.drawRoundedRectangle (graph, 4.0f, 1.0f);
    graph.reduce (8.0f, 8.0f);
    const auto maximum = history.empty() ? 10.0
                                         : std::max (10.0, *std::max_element (history.begin(), history.end()));
    const auto yMaximum = std::ceil (maximum * 1.2 / 5.0) * 5.0;
    for (int line = 0; line <= 2; ++line)
    {
        const auto y = graph.getY() + graph.getHeight() * static_cast<float> (line) / 2.0f;
        g.setColour (PoiseTheme::border());
        g.drawHorizontalLine (static_cast<int> (y), graph.getX(), graph.getRight());
    }
    if (history.empty())
    {
        drawText (g, "60 SECOND LIVE HISTORY", graph, 9.0f, PoiseTheme::secondary(), false, juce::Justification::centred);
        return;
    }
    const auto count = static_cast<int> (history.size());
    juce::Point<float> previous;
    for (int index = 0; index < count; ++index)
    {
        const auto x = graph.getX() + graph.getWidth() * static_cast<float> (index) / 599.0f;
        const auto y = graph.getBottom() - graph.getHeight()
                       * static_cast<float> (std::clamp (history[static_cast<std::size_t> (index)] / yMaximum, 0.0, 1.0));
        if (index > 0)
        {
            g.setColour (LoadColours::cpuText (history[static_cast<std::size_t> (index)]));
            g.drawLine (previous.x, previous.y, x, y, 1.5f);
        }
        previous = { x, y };
    }
    drawText (g, "0-" + juce::String (yMaximum, 0) + "%  /  60 s", graph.withHeight (14.0f), 8.0f, PoiseTheme::secondary());
}

void DashboardComponent::drawRamMatrix (juce::Graphics& g,
                                        juce::Rectangle<float> area,
                                        const ReferenceModel::Metrics& metrics)
{
    drawPanel (g, area, "RAM FOOTPRINT / TOTAL SHARE / MAX INSTANCES");
    auto content = area.reduced (14.0f, 10.0f).withTrimmedTop (34.0f);
    const auto rowHeight = std::min (34.0f, content.getHeight() / 7.0f);
    for (const auto& row : metrics.ram)
    {
        auto line = content.removeFromTop (rowHeight);
        drawText (g, juce::String (row.gigabytes) + " GB", line.withWidth (54.0f), 12.0f, PoiseTheme::text(), true);
        auto shareArea = line.withTrimmedLeft (58.0f).withWidth (72.0f);
        drawText (g, juce::String (row.totalSharePercent, row.totalSharePercent < 0.1 ? 3 : 2) + "%",
                  shareArea, 11.0f, snapshot.measuring ? LoadColours::cpuText (row.totalSharePercent) : PoiseTheme::secondary());
        auto bar = line.withTrimmedLeft (136.0f).withTrimmedRight (86.0f).reduced (0.0f, rowHeight * 0.34f);
        g.setColour (PoiseTheme::surface());
        g.fillRoundedRectangle (bar, 3.0f);
        auto fill = bar.withWidth (bar.getWidth() * static_cast<float> (std::clamp (row.totalSharePercent / 100.0, 0.0, 1.0)));
        if (row.totalSharePercent > 0.0)
            fill.setWidth (std::max (2.0f, fill.getWidth()));
        g.setColour (LoadColours::cpu (row.totalSharePercent));
        g.fillRoundedRectangle (fill, 3.0f);
        drawText (g, instancesText (row.maximumInstances, row.unlimited),
                  line.withTrimmedLeft (line.getWidth() - 82.0f), 11.0f, PoiseTheme::text(), true, juce::Justification::centredRight);
    }
    drawText (g, "6 GB HOST + OS BASELINE / 80% USABLE CEILING", content.withHeight (16.0f), 8.0f, PoiseTheme::secondary());
}

void DashboardComponent::drawReferenceComparison (juce::Graphics& g, juce::Rectangle<float> area)
{
    static const std::array<std::pair<const char*, double>, 10> references {
        std::pair { "Stock parametric EQ", 1.5 },
        std::pair { "Stock compressor", 2.0 },
        std::pair { "Multiband dynamics", 4.0 },
        std::pair { "Algorithmic reverb", 5.0 },
        std::pair { "Analog channel strip", 6.0 },
        std::pair { "Oversampled limiter", 7.0 },
        std::pair { "Linear-phase EQ", 8.0 },
        std::pair { "Pitch correction", 9.0 },
        std::pair { "Wavetable synth / 8 voices", 10.0 },
        std::pair { "Convolution reverb / long IR", 12.0 }
    };
    drawPanel (g, area, "CPU COMPARISON WITH TYPICAL PLUGIN CATEGORIES");
    auto content = area.reduced (14.0f, 10.0f).withTrimmedTop (34.0f);
    const auto rowHeight = std::min (28.0f, content.getHeight() / static_cast<float> (references.size()));
    for (const auto& reference : references)
    {
        auto line = content.removeFromTop (rowHeight);
        const auto ratio = snapshot.currentCpu / reference.second;
        g.setColour (LoadColours::cpu (reference.second));
        g.fillEllipse (line.getX(), line.getCentreY() - 3.0f, 6.0f, 6.0f);
        drawText (g, reference.first, line.withTrimmedLeft (12.0f).withTrimmedRight (120.0f), 10.0f, PoiseTheme::text());
        drawText (g, juce::String (reference.second, 1) + "%", line.withTrimmedLeft (line.getWidth() - 118.0f).withWidth (48.0f),
                  10.0f, colourForLoad (reference.second), false, juce::Justification::centredRight);
        drawText (g, juce::String (ratio, 2) + " x", line.withTrimmedLeft (line.getWidth() - 62.0f),
                  11.0f, snapshot.measuring ? colourForLoad (snapshot.currentCpu) : PoiseTheme::secondary(), true, juce::Justification::centredRight);
    }
}
