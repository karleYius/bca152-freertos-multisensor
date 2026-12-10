#include "input.h"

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

#ifdef ESP_PLATFORM
#include "rtos_objects.h"

namespace {
constexpr TickType_t POLL = pdMS_TO_TICKS(10);
constexpr TickType_t DEBOUNCE = pdMS_TO_TICKS(50);
static_assert(POLL > 0, "Encoder requires a positive delay");
}

void inputTask(void *)
{
    waitForStartup();
    bool wasActive = false;
    int previousClk = 1;
    TickType_t lastRotation = xTaskGetTickCount() - DEBOUNCE;
    for (;;) {
        const bool active = (xEventGroupGetBits(monitor.events) & EVENT_ACTIVE) != 0;
        const int clk = gpio_get_level(ENCODER_CLK);
        const TickType_t now = xTaskGetTickCount();
        if (active && wasActive && previousClk == 1 && clk == 0 &&
            now - lastRotation >= DEBOUNCE) {
            const bool clockwise = gpio_get_level(ENCODER_DT) == 1;
            xSemaphoreTake(monitor.stateMutex, portMAX_DELAY);
            monitor.mode = clockwise ? nextDisplayMode(monitor.mode)
                                     : previousDisplayMode(monitor.mode);
            xSemaphoreGive(monitor.stateMutex);
            lastRotation = now;
            xTaskNotifyGive(monitor.display);
            logMessage("Encoder: %s\n", clockwise ? "CLOCKWISE" : "COUNTERCLOCKWISE");
        }
        previousClk = clk;
        wasActive = active;
#ifndef LAB_FAULT_INPUT_NO_BLOCK
        vTaskDelay(POLL);
#endif
    }
}
#endif
