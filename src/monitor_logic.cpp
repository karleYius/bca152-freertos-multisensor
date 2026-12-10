#include "monitor_logic.h"

DisplayMode nextDisplayMode(DisplayMode mode)
{
    switch (mode) {
        case DisplayMode::TEMPERATURE: return DisplayMode::HUMIDITY;
        case DisplayMode::HUMIDITY: return DisplayMode::LIGHT;
        case DisplayMode::LIGHT: return DisplayMode::MOTION;
        case DisplayMode::MOTION: return DisplayMode::TEMPERATURE;
    }
    return DisplayMode::TEMPERATURE;
}

DisplayMode previousDisplayMode(DisplayMode mode)
{
    switch (mode) {
        case DisplayMode::TEMPERATURE: return DisplayMode::MOTION;
        case DisplayMode::MOTION: return DisplayMode::LIGHT;
        case DisplayMode::LIGHT: return DisplayMode::HUMIDITY;
        case DisplayMode::HUMIDITY: return DisplayMode::TEMPERATURE;
    }
    return DisplayMode::TEMPERATURE;
}

SystemState nextSystemState(SystemState current, bool motion,
                            uint32_t elapsed, uint32_t timeout)
{
    if (motion) {
        return SystemState::ACTIVE;
    }
    if (current == SystemState::ACTIVE && elapsed >= timeout) {
        return SystemState::INACTIVE;
    }
    return current;
}

AlarmState evaluateMeasurement(bool valid, float temperature)
{
    return valid ? evaluateTemperature(temperature) : AlarmState::NORMAL;
}
