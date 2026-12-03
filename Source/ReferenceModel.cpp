#include "ReferenceModel.h"

#include <algorithm>
#include <cmath>
#include <limits>

namespace ReferenceModel
{
namespace
{
constexpr std::array<int, 7> ramSizes { 8, 16, 24, 32, 48, 64, 128 };
constexpr double hostAndOperatingSystemMb = 6144.0;
constexpr double usableRamFactor = 0.8;
constexpr double safeSingleCorePercent = 70.0;
constexpr double wholeMachineAudioBudgetPercent = 65.0;
constexpr double comfortableComputerAudioPercent = 55.0;
constexpr double stutterRiskAudioPercent = 85.0;

double finiteNonNegative (double value)
{
    return std::isfinite (value) ? std::max (0.0, value) : 0.0;
}

int instanceCount (double budget, double cost)
{
    if (cost <= 0.0)
        return std::numeric_limits<int>::max();
    return static_cast<int> (std::floor (budget / cost));
}
}

Metrics calculate (double cpuPercent,
                   double memoryMegabytes,
                   int logicalCores,
                   double normalPluginCpuPercent,
                   double sampleRate,
                   int bufferSize)
{
    Metrics result;
    const auto cpu = finiteNonNegative (cpuPercent);
    const auto memory = finiteNonNegative (memoryMegabytes);
    const auto cores = std::max (1, logicalCores);
    const auto baseline = std::max (0.1, finiteNonNegative (normalPluginCpuPercent));
    const auto rate = std::max (8000.0, finiteNonNegative (sampleRate));
    const auto buffer = std::max (16, bufferSize);

    result.equivalentNormalPlugins = cpu / baseline;
    result.bufferWindowMs = static_cast<double> (buffer) / rate * 1000.0;
    result.pluginBufferTimeMs = result.bufferWindowMs * cpu / 100.0;
    result.safeInstancesPerCore = instanceCount (safeSingleCorePercent, cpu);
    result.wholeMachineInstances = instanceCount (static_cast<double> (cores) * wholeMachineAudioBudgetPercent, cpu);
    result.unlimitedInstances = cpu <= 0.0;
    result.mix32CpuPercent = cpu * 32.0;
    result.mix32CoreEquivalents = result.mix32CpuPercent / 100.0;

    for (std::size_t index = 0; index < ramSizes.size(); ++index)
    {
        const auto gigabytes = ramSizes[index];
        const auto totalMb = static_cast<double> (gigabytes) * 1024.0;
        const auto usableMb = std::max (0.0, totalMb - hostAndOperatingSystemMb) * usableRamFactor;
        auto& footprint = result.ram[index];
        footprint.gigabytes = gigabytes;
        footprint.totalSharePercent = memory / totalMb * 100.0;
        footprint.maximumInstances = instanceCount (usableMb, memory);
        footprint.unlimited = memory <= 0.0;
    }
    return result;
}

ComputerAssessment assessComputer (double cpuPercent,
                                   double memoryMegabytes,
                                   int ramGigabytes,
                                   int logicalCores)
{
    ComputerAssessment result;
    const auto cpu = finiteNonNegative (cpuPercent);
    const auto memory = finiteNonNegative (memoryMegabytes);
    const auto cores = std::max (1, logicalCores);
    const auto totalRamMb = static_cast<double> (std::max (1, ramGigabytes)) * 1024.0;
    const auto usableRamMb = std::max (0.0, totalRamMb - hostAndOperatingSystemMb) * usableRamFactor;
    const auto cpuComfortable = instanceCount (static_cast<double> (cores) * comfortableComputerAudioPercent, cpu);
    const auto cpuRisk = instanceCount (static_cast<double> (cores) * stutterRiskAudioPercent, cpu);
    const auto ramCapacity = instanceCount (usableRamMb, memory);
    const auto comfortable = std::min (cpuComfortable, ramCapacity);
    const auto riskCapacity = std::min (cpuRisk, ramCapacity);
    const auto unlimitedValue = std::numeric_limits<int>::max();

    result.oneInstanceMachineCpuPercent = cpu / static_cast<double> (cores);
    result.mix32MachineCpuPercent = cpu * 32.0 / static_cast<double> (cores);
    result.comfortableInstances = comfortable;
    result.stutterRiskFrom = riskCapacity == unlimitedValue ? unlimitedValue : riskCapacity + 1;
    result.unlimited = comfortable == unlimitedValue && riskCapacity == unlimitedValue;
    result.comfortableLimitingResource = cpuComfortable <= ramCapacity ? "CPU" : "RAM";
    result.riskLimitingResource = cpuRisk <= ramCapacity ? "CPU" : "RAM";
    return result;
}

LoadBand loadBand (double cpuPercent) noexcept
{
    const auto cpu = finiteNonNegative (cpuPercent);
    if (cpu < 1.0) return LoadBand::featherweight;
    if (cpu < 3.0) return LoadBand::light;
    if (cpu < 7.0) return LoadBand::moderate;
    if (cpu < 15.0) return LoadBand::heavy;
    return LoadBand::extreme;
}

LoadBand pressureBand (double percent) noexcept
{
    const auto value = finiteNonNegative (percent);
    if (value < 20.0) return LoadBand::featherweight;
    if (value < 40.0) return LoadBand::light;
    if (value < 60.0) return LoadBand::moderate;
    if (value < 80.0) return LoadBand::heavy;
    return LoadBand::extreme;
}

const char* loadClass (double cpuPercent) noexcept
{
    switch (loadBand (cpuPercent))
    {
        case LoadBand::featherweight: return "FEATHERWEIGHT";
        case LoadBand::light: return "LIGHT";
        case LoadBand::moderate: return "MODERATE";
        case LoadBand::heavy: return "HEAVY";
        case LoadBand::extreme: return "EXTREME";
    }
    return "EXTREME";
}
}
