// The system's own word for how hot the machine is, for the performance panel
// (perf_stats.cpp).
//
// WHY. A hot Mac cools itself by slowing the processors, a MacBook Air most of all because it
// has no fan, and a frame time from a hot machine is not comparable with one from a cool one.
// Low Power Mode slows them too, and looks the same from inside the game.
#import <Foundation/Foundation.h>

#include "device_heat.h"

const char* DeviceHeat_Name()
{
    @autoreleasepool
    {
        switch (NSProcessInfo.processInfo.thermalState)
        {
            case NSProcessInfoThermalStateNominal: return "nominal";
            case NSProcessInfoThermalStateFair: return "fair";
            case NSProcessInfoThermalStateSerious: return "serious";
            case NSProcessInfoThermalStateCritical: return "critical";
        }
        return "unknown";
    }
}

bool DeviceHeat_LowPowerMode()
{
    @autoreleasepool
    {
        return NSProcessInfo.processInfo.lowPowerModeEnabled;
    }
}
