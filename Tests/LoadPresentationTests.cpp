#include "../Source/DashboardComponent.h"
#include "../Source/ComputerToleranceComponent.h"
#include "../Source/LoadColours.h"
#include <iostream>
#include <set>

int main (int argc, char** argv)
{
    juce::ScopedJuceInitialiser_GUI gui;
    if (argc != 2) return 2;
    const juce::File output (juce::String::fromUTF8 (argv[1]));
    if (output.createDirectory().failed()) return 3;
    const std::array<double, 5> costs { 0.5, 2.0, 5.0, 10.0, 20.0 };
    const std::array<const char*, 3> modes { "Bright", "Dark", "Gold" };
    const std::array<PoiseTheme::Mode, 3> themeModes { PoiseTheme::Mode::bright, PoiseTheme::Mode::dark, PoiseTheme::Mode::gold };
    int failures = 0;
    for (std::size_t theme = 0; theme < themeModes.size(); ++theme)
    {
        PoiseTheme::setMode (themeModes[theme]);
        std::set<juce::uint32> colours;
        for (std::size_t index = 0; index < costs.size(); ++index)
        {
            const auto ink = LoadColours::cpuText (costs[index]);
            colours.insert (ink.getARGB());
            if (LoadColours::contrast (ink, PoiseTheme::panel()) < 4.5) ++failures;
            DashboardComponent dashboard;
            dashboard.setSize (960, 760);
            HostEngine::Snapshot reading;
            reading.loaded = reading.measuring = true;
            reading.logicalCores = 8; reading.memoryDeltaMb = 120.0;
            reading.pluginName = "SIMULATED LOAD / VISUAL TEST";
            for (const auto cost : costs)
            {
                reading.currentCpu = cost;
                dashboard.updateSnapshot (reading);
                juce::Thread::sleep (105);
            }
            reading.currentCpu = reading.averageCpu = costs[index];
            reading.peakCpu = costs[index] * 1.2; reading.minimumCpu = costs[index] * 0.8;
            dashboard.updateSnapshot (reading);
            const auto save = [&output] (juce::Component& component, const juce::String& name)
            {
                auto stream = output.getChildFile (name).createOutputStream();
                return stream != nullptr && juce::PNGImageFormat().writeImageToStream (
                    component.createComponentSnapshot (component.getLocalBounds()), *stream);
            };
            const auto filename = juce::String (modes[theme]) + "-" + juce::String (static_cast<int> (index)) + ".png";
            if (! save (dashboard, filename)) ++failures;
            if (index == 2)
            {
                ComputerToleranceComponent tolerance;
                tolerance.setSize (960, 760); tolerance.updateSnapshot (reading);
                if (! save (tolerance, juce::String (modes[theme]) + "-Computer.png")) ++failures;
            }
        }
        if (colours.size() != 5) ++failures;
    }
    std::cout << "Load presentation failures: " << failures << '\n';
    return failures == 0 ? 0 : 1;
}
