#include "ComputerToleranceComponent.h"
#include "PoiseTheme.h"
#include "ReferenceModel.h"
#include "LoadColours.h"

#include <algorithm>
#include <array>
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

juce::String countText (int value, bool unlimited)
{
    return unlimited || value == std::numeric_limits<int>::max() ? "No fixed limit" : juce::String (value);
}
}

ComputerToleranceComponent::ComputerToleranceComponent()
{
    setOpaque (true);
}

void ComputerToleranceComponent::updateSnapshot (const HostEngine::Snapshot& newSnapshot)
{
    snapshot = newSnapshot;
    repaint();
}

void ComputerToleranceComponent::paint (juce::Graphics& g)
{
    g.fillAll (PoiseTheme::background());
    auto area = getLocalBounds().toFloat().reduced (4.0f);
    g.setColour (PoiseTheme::panel());
    g.fillRoundedRectangle (area, 6.0f);
    g.setColour (PoiseTheme::border());
    g.drawRoundedRectangle (area, 6.0f, 1.0f);
    area.reduce (18.0f, 14.0f);

    drawText (g, "COMPUTER TOLERANCE / COMBINED CPU + RAM LIMITS", area.removeFromTop (24.0f), 12.0f, PoiseTheme::secondary(), true);
    drawText (g,
              snapshot.loaded ? snapshot.pluginName.toUpperCase() : "NO PLUGIN LOADED",
              area.removeFromTop (32.0f), 22.0f, snapshot.measuring ? PoiseTheme::accent() : PoiseTheme::secondary(), true);

    auto summary = area.removeFromTop (72.0f);
    g.setColour (PoiseTheme::surface());
    g.fillRoundedRectangle (summary, 5.0f);
    const auto entry = ReferenceModel::assessComputer (snapshot.currentCpu, snapshot.memoryDeltaMb, 16, 4);
    const auto mainstream = ReferenceModel::assessComputer (snapshot.currentCpu, snapshot.memoryDeltaMb, 16, 8);
    auto left = summary.reduced (14.0f, 8.0f).withWidth (summary.getWidth() * 0.48f);
    auto right = summary.reduced (14.0f, 8.0f).withTrimmedLeft (summary.getWidth() * 0.50f);
    if (snapshot.measuring)
    {
        drawText (g, "16 GB / 4-CORE ENTRY LAPTOP", left.removeFromTop (20.0f), 9.0f, PoiseTheme::secondary(), true);
        drawText (g, countText (entry.comfortableInstances, entry.unlimited) + " comfortable  /  risk from "
                     + countText (entry.stutterRiskFrom, entry.unlimited), left, 14.0f,
                     LoadColours::pressureText (entry.mix32MachineCpuPercent), true);
        drawText (g, "16 GB / 8-CORE MAINSTREAM LAPTOP", right.removeFromTop (20.0f), 9.0f, PoiseTheme::secondary(), true);
        drawText (g, countText (mainstream.comfortableInstances, mainstream.unlimited) + " comfortable  /  risk from "
                     + countText (mainstream.stutterRiskFrom, mainstream.unlimited), right, 14.0f,
                     LoadColours::pressureText (mainstream.mix32MachineCpuPercent), true);
    }
    else
    {
        drawText (g, "START MEASUREMENT TO CALCULATE COMPUTER LIMITS", summary, 13.0f, PoiseTheme::secondary(), true, juce::Justification::centred);
    }
    area.removeFromTop (12.0f);

    struct Profile
    {
        juce::String name;
        int ram;
        int cores;
        bool currentComputer;
    };
    const auto thisComputerRam = std::max (1, (juce::SystemStats::getMemorySizeInMegabytes() + 512) / 1024);
    const std::array<Profile, 8> profiles {
        Profile { "THIS COMPUTER", thisComputerRam, snapshot.logicalCores, true },
        Profile { "Older laptop", 8, 2, false },
        Profile { "Entry laptop", 16, 4, false },
        Profile { "Mainstream laptop", 16, 8, false },
        Profile { "Performance laptop", 24, 12, false },
        Profile { "Project studio", 32, 16, false },
        Profile { "Production workstation", 64, 24, false },
        Profile { "High-end workstation", 128, 32, false }
    };

    const auto width = area.getWidth();
    const std::array<float, 8> columns { 0.0f, 0.21f, 0.28f, 0.35f, 0.47f, 0.59f, 0.72f, 0.86f };
    auto header = area.removeFromTop (30.0f);
    const std::array<const char*, 8> headings {
        "COMPUTER", "RAM", "CORES", "1 INSTANCE CPU", "32-TRACK CPU", "COMFORTABLE", "RISK FROM", "LIMIT"
    };
    for (std::size_t index = 0; index < headings.size(); ++index)
    {
        const auto rightEdge = index + 1 < columns.size() ? columns[index + 1] : 1.0f;
        auto cell = header.withX (header.getX() + width * columns[index])
                          .withWidth (width * (rightEdge - columns[index]));
        drawText (g, headings[index], cell, 8.0f, PoiseTheme::secondary(), true,
                  index >= 3 && index <= 6 ? juce::Justification::centredRight : juce::Justification::centredLeft);
    }
    g.setColour (PoiseTheme::border());
    g.drawHorizontalLine (static_cast<int> (header.getBottom()), header.getX(), header.getRight());

    const auto rowHeight = 38.0f;
    for (const auto& profile : profiles)
    {
        auto row = area.removeFromTop (rowHeight);
        const auto assessment = ReferenceModel::assessComputer (snapshot.currentCpu,
                                                                snapshot.memoryDeltaMb,
                                                                profile.ram,
                                                                profile.cores);
        const std::array<juce::String, 8> values {
            profile.name,
            juce::String (profile.ram) + " GB",
            juce::String (profile.cores),
            snapshot.measuring ? juce::String (assessment.oneInstanceMachineCpuPercent, 2) + "%" : "-",
            snapshot.measuring ? juce::String (assessment.mix32MachineCpuPercent, 1) + "%" : "-",
            snapshot.measuring ? countText (assessment.comfortableInstances, assessment.unlimited) : "-",
            snapshot.measuring ? countText (assessment.stutterRiskFrom, assessment.unlimited) : "-",
            snapshot.measuring ? juce::String (assessment.riskLimitingResource) : "-"
        };
        for (std::size_t index = 0; index < values.size(); ++index)
        {
            const auto rightEdge = index + 1 < columns.size() ? columns[index + 1] : 1.0f;
            auto cell = row.withX (row.getX() + width * columns[index])
                           .withWidth (width * (rightEdge - columns[index]));
            auto colour = PoiseTheme::text();
            if (snapshot.measuring && (index == 3 || index == 4))
                colour = LoadColours::pressureText (index == 3 ? assessment.oneInstanceMachineCpuPercent
                                                              : assessment.mix32MachineCpuPercent);
            if (snapshot.measuring && index == 5) colour = LoadColours::text (ReferenceModel::LoadBand::featherweight);
            if (snapshot.measuring && index == 6) colour = LoadColours::ink (PoiseTheme::orange());
            if (index == 7) colour = PoiseTheme::secondary();
            drawText (g, values[index], cell, index == 0 ? 10.0f : 11.0f, colour,
                      profile.currentComputer || index == 5 || index == 6,
                      index >= 3 && index <= 6 ? juce::Justification::centredRight : juce::Justification::centredLeft);
        }
        g.setColour (PoiseTheme::border());
        g.drawHorizontalLine (static_cast<int> (row.getBottom()), row.getX(), row.getRight());
    }

    area.removeFromTop (12.0f);
    drawText (g, "COMFORTABLE = 55% WHOLE-MACHINE AUDIO CPU BUDGET + SAFE RAM HEADROOM",
              area.removeFromTop (20.0f), 9.0f, PoiseTheme::secondary(), true);
    drawText (g, "RISK FROM = FIRST INSTANCE ABOVE 85% CPU BUDGET OR THE SAFE RAM CEILING",
              area.removeFromTop (20.0f), 9.0f, LoadColours::ink (PoiseTheme::orange()), true);
    drawText (g, "Smaller buffers, serial plugin chains, background applications and DAW overhead reduce real capacity.",
              area.removeFromTop (22.0f), 10.0f, PoiseTheme::secondary());
    drawText (g, "Comparative engineering estimates, not guaranteed DAW session limits.",
              area.removeFromTop (22.0f), 10.0f, PoiseTheme::secondary());
}
