#pragma once

#include <stdint.h>
#include "alarm_logic.h"

enum class DisplayMode { TEMPERATURE, HUMIDITY, LIGHT, MOTION };
enum class SystemState { ACTIVE, INACTIVE };

DisplayMode nextDisplayMode(DisplayMode mode);
DisplayMode previousDisplayMode(DisplayMode mode);
SystemState nextSystemState(SystemState current, bool motion,
                            uint32_t elapsed, uint32_t timeout);
AlarmState evaluateMeasurement(bool valid, float temperature);
