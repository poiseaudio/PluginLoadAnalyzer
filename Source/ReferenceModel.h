#pragma once

#include <array>
#include <cstddef>

namespace ReferenceModel
{
enum class LoadBand { featherweight, light, moderate, heavy, extreme };
LoadBand loadBand (double cpuPercent) noexcept;
LoadBand pressureBand (double percent) noexcept;
struct RamFootprint
{
    int gigabytes = 0;
    double totalSharePercent = 0.0;
    int maximumInstances = 0;
    bool unlimited = false;
};

struct ComputerAssessment
{
    double oneInstanceMachineCpuPercent = 0.0;
    double mix32MachineCpuPercent = 0.0;
    int comfortableInstances = 0;
    int stutterRiskFrom = 0;
    bool unlimited = false;
    const char* comfortableLimitingResource = "CPU";
    const char* riskLimitingResource = "CPU";
};

struct Metrics
{
    double equivalentNormalPlugins = 0.0;
    double bufferWindowMs = 0.0;
    double pluginBufferTimeMs = 0.0;
    double wholeMachineCpuPercent = 0.0;
    int safeInstancesPerCore = 0;
    int wholeMachineInstances = 0;
    bool unlimitedInstances = false;
    double mix32CpuPercent = 0.0;
    double mix32CoreEquivalents = 0.0;
    std::array<RamFootprint, 7> ram {};
};

Metrics calculate (double cpuPercent,
                  double memoryMegabytes,
                  int logicalCores,
                  double normalPluginCpuPercent,
                  double sampleRate,
                  int bufferSize);

ComputerAssessment assessComputer (double cpuPercent,
                                   double memoryMegabytes,
                                   int ramGigabytes,
                                   int logicalCores);

const char* loadClass (double cpuPercent) noexcept;
}
