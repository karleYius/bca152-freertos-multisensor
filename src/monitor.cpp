#include "monitor.h"

#include <cstdarg>
#include <cstdio>

Monitor monitor{};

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
