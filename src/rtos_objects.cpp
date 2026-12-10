#include "rtos_objects.h"

#include <cstdarg>
#include <cstdio>

RtosObjects monitor{};

void initRtosObjects()
{
    monitor.displaySamples = xQueueCreate(1, sizeof(SensorData));
    monitor.alarmSamples = xQueueCreate(1, sizeof(TemperatureSample));
    monitor.events = xEventGroupCreate();
    monitor.stateMutex = xSemaphoreCreateMutex();
    monitor.serialMutex = xSemaphoreCreateMutex();
    ESP_ERROR_CHECK(monitor.displaySamples && monitor.alarmSamples && monitor.events &&
                    monitor.stateMutex && monitor.serialMutex ? ESP_OK : ESP_ERR_NO_MEM);
    monitor.mode = DisplayMode::TEMPERATURE;
}

void waitForStartup()
{
    xEventGroupWaitBits(monitor.events, EVENT_STARTED, pdFALSE, pdTRUE, portMAX_DELAY);
}

void logMessage(const char *format, ...)
{
#ifndef LAB_FAULT_NO_SERIAL_MUTEX
    xSemaphoreTake(monitor.serialMutex, portMAX_DELAY);
#endif
    va_list args;
    va_start(args, format);
    vprintf(format, args);
    va_end(args);
#ifndef LAB_FAULT_NO_SERIAL_MUTEX
    xSemaphoreGive(monitor.serialMutex);
#endif
}
