#include "../Source/ReferenceModel.h"

#include <cmath>
#include <cstdlib>
#include <iostream>
#include <limits>
#include <string>
#include <utility>

namespace
{
int failures = 0;

void expectNear (const std::string& name, double actual, double expected, double tolerance = 0.0001)
{
    if (std::abs (actual - expected) > tolerance)
    {
        std::cerr << "FAIL " << name << ": expected " << expected << ", got " << actual << '\n';
        ++failures;
    }
}

void expectEqual (const std::string& name, int actual, int expected)
{
    if (actual != expected)
    {
        std::cerr << "FAIL " << name << ": expected " << expected << ", got " << actual << '\n';
        ++failures;
    }
}
}

int main()
{
    const auto metrics = ReferenceModel::calculate (6.0, 120.0, 8, 2.0, 48000.0, 256);
    expectNear ("normal plugin equivalents", metrics.equivalentNormalPlugins, 3.0);
    expectNear ("buffer window", metrics.bufferWindowMs, 5.3333333333);
    expectNear ("plugin buffer time", metrics.pluginBufferTimeMs, 0.32);
    expectEqual ("safe instances per core", metrics.safeInstancesPerCore, 11);
    expectEqual ("whole machine instances", metrics.wholeMachineInstances, 86);
    expectNear ("32-track CPU", metrics.mix32CpuPercent, 192.0);
    expectNear ("32-track cores", metrics.mix32CoreEquivalents, 1.92);
    expectEqual ("RAM sizes", static_cast<int> (metrics.ram.size()), 7);
    expectEqual ("first RAM size", metrics.ram[0].gigabytes, 8);
    expectEqual ("last RAM size", metrics.ram[6].gigabytes, 128);
    expectNear ("8 GB share", metrics.ram[0].totalSharePercent, 1.46484375);
    expectEqual ("8 GB instances", metrics.ram[0].maximumInstances, 13);
    expectEqual ("128 GB instances", metrics.ram[6].maximumInstances, 832);

    const auto callbackOnly = ReferenceModel::calculate (10.0, 120.0, 8, 2.0, 48000.0, 256);
    expectNear ("ten percent callback conversion", callbackOnly.pluginBufferTimeMs, 0.5333333333);

    const auto zero = ReferenceModel::calculate (0.0, 0.0, 8, 2.0, 48000.0, 256);
    if (! zero.unlimitedInstances || zero.safeInstancesPerCore != std::numeric_limits<int>::max())
    {
        std::cerr << "FAIL zero-cost instance handling\n";
        ++failures;
    }
    for (const auto& row : zero.ram)
        if (! row.unlimited)
        {
            std::cerr << "FAIL zero-memory instance handling\n";
            ++failures;
            break;
        }

    const auto invalid = ReferenceModel::calculate (-5.0, -100.0, 0, 0.0, 0.0, 0);
    expectNear ("negative CPU clamp", invalid.mix32CpuPercent, 0.0);
    expectNear ("negative memory clamp", invalid.ram[0].totalSharePercent, 0.0);
    expectNear ("minimum buffer", invalid.bufferWindowMs, 2.0);

    const auto olderLaptop = ReferenceModel::assessComputer (6.0, 120.0, 8, 2);
    expectNear ("8 GB one-instance machine CPU", olderLaptop.oneInstanceMachineCpuPercent, 3.0);
    expectNear ("8 GB 32-track machine CPU", olderLaptop.mix32MachineCpuPercent, 96.0);
    expectEqual ("8 GB comfortable instances", olderLaptop.comfortableInstances, 13);
    expectEqual ("8 GB stutter risk threshold", olderLaptop.stutterRiskFrom, 14);

    const auto entry16 = ReferenceModel::assessComputer (6.0, 120.0, 16, 4);
    expectEqual ("16 GB four-core comfortable instances", entry16.comfortableInstances, 36);
    expectEqual ("16 GB four-core stutter risk threshold", entry16.stutterRiskFrom, 57);
    if (std::string (entry16.comfortableLimitingResource) != "CPU"
        || std::string (entry16.riskLimitingResource) != "CPU")
    {
        std::cerr << "FAIL 16 GB four-core CPU limiting resource\n";
        ++failures;
    }

    const auto mainstream16 = ReferenceModel::assessComputer (6.0, 120.0, 16, 8);
    expectEqual ("16 GB eight-core comfortable instances", mainstream16.comfortableInstances, 68);
    expectEqual ("16 GB eight-core stutter risk threshold", mainstream16.stutterRiskFrom, 69);
    if (std::string (mainstream16.riskLimitingResource) != "RAM")
    {
        std::cerr << "FAIL 16 GB eight-core RAM limiting resource\n";
        ++failures;
    }

    const auto unlimitedComputer = ReferenceModel::assessComputer (0.0, 0.0, 16, 8);
    if (! unlimitedComputer.unlimited
        || unlimitedComputer.comfortableInstances != std::numeric_limits<int>::max()
        || unlimitedComputer.stutterRiskFrom != std::numeric_limits<int>::max())
    {
        std::cerr << "FAIL unlimited computer assessment\n";
        ++failures;
    }

    if (std::string (ReferenceModel::loadClass (0.5)) != "FEATHERWEIGHT"
        || std::string (ReferenceModel::loadClass (2.0)) != "LIGHT"
        || std::string (ReferenceModel::loadClass (6.0)) != "MODERATE"
        || std::string (ReferenceModel::loadClass (10.0)) != "HEAVY"
        || std::string (ReferenceModel::loadClass (20.0)) != "EXTREME")
    {
        std::cerr << "FAIL load classes\n";
        ++failures;
    }

    if (failures == 0)
    {
        using Band = ReferenceModel::LoadBand;
        const std::array<std::pair<double, Band>, 10> boundaries {
            std::pair { 0.0, Band::featherweight }, { 0.999, Band::featherweight },
            { 1.0, Band::light }, { 2.999, Band::light }, { 3.0, Band::moderate },
            { 6.999, Band::moderate }, { 7.0, Band::heavy }, { 14.999, Band::heavy },
            { 15.0, Band::extreme }, { 150.0, Band::extreme }
        };
        for (const auto& [value, expected] : boundaries)
            expectEqual ("load band boundary", static_cast<int> (ReferenceModel::loadBand (value)), static_cast<int> (expected));
        expectEqual ("NaN load neutral", static_cast<int> (ReferenceModel::loadBand (std::nan (""))), 0);
        expectEqual ("machine headroom amber", static_cast<int> (ReferenceModel::pressureBand (60.0)), 3);
        expectEqual ("machine headroom red", static_cast<int> (ReferenceModel::pressureBand (80.0)), 4);
    }
    if (failures == 0)
        std::cout << "All reference model tests passed.\n";
    return failures == 0 ? EXIT_SUCCESS : EXIT_FAILURE;
}
