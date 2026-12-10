#include "display.h"
#include "rtos_objects.h"
#include "ssd1306.h"

#include <cstdio>

namespace {
esp_err_t render(DisplayMode mode, const SensorData &data, EventBits_t bits)
{
    const char *label = "";
    char value[24] = "UNAVAILABLE";
    switch (mode) {
        case DisplayMode::TEMPERATURE:
            label = "TEMPERATURE";
            if (data.dhtValid) {
                snprintf(value, sizeof(value), "%.1f C", data.temperature);
            }
            break;
        case DisplayMode::HUMIDITY:
            label = "HUMIDITY";
            if (data.dhtValid) {
                snprintf(value, sizeof(value), "%.1f %%", data.humidity);
            }
            break;
        case DisplayMode::LIGHT:
            label = "LIGHT";
            if (data.lightValid) {
                snprintf(value, sizeof(value), "%d%%", data.light);
            }
            break;
        case DisplayMode::MOTION:
            label = "MOTION";
            snprintf(value, sizeof(value), "%s", bits & EVENT_MOTION ? "DETECTED" : "NO MOTION");
            break;
    }
    ssd1306_clear();
    ssd1306_write_text("ROOM MONITOR");
    ssd1306_set_cursor(0, 2);
    ssd1306_write_text(label);
    ssd1306_set_cursor(0, 4);
    ssd1306_write_text(value);
    return ssd1306_update();
}
}

void displayTask(void *)
{
    waitForStartup();
    bool powered = true;
    for (;;) {
        ulTaskNotifyTake(pdTRUE, portMAX_DELAY);
        const EventBits_t bits = xEventGroupGetBits(monitor.events);
        if (!(bits & EVENT_ACTIVE)) {
            if (powered) {
                const esp_err_t result = ssd1306_set_power(false);
                powered = result != ESP_OK;
                if (powered) {
                    logMessage("OLED sleep failed: %s\n", esp_err_to_name(result));
                }
            }
            continue;
        }

        SensorData data{};
        xQueuePeek(monitor.displaySamples, &data, 0);
        xSemaphoreTake(monitor.stateMutex, portMAX_DELAY);
        const DisplayMode mode = monitor.mode;
        xSemaphoreGive(monitor.stateMutex);
        esp_err_t result = render(mode, data, bits);
        if (result == ESP_OK && !powered) {
            result = ssd1306_set_power(true);
            powered = result == ESP_OK;
        }
        if (result != ESP_OK) {
            logMessage("OLED refresh failed: %s\n", esp_err_to_name(result));
        }
    }
}
