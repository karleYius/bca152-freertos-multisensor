#pragma once

#include "freertos/FreeRTOS.h"
#include "freertos/event_groups.h"
#include "freertos/queue.h"
#include "freertos/semphr.h"
#include "freertos/task.h"
#include "sensors.h"
#include "display.h"

constexpr EventBits_t EVENT_ACTIVE = BIT0;
constexpr EventBits_t EVENT_MOTION = BIT1;
constexpr EventBits_t EVENT_ALARM = BIT2;
constexpr EventBits_t EVENT_STARTED = BIT3;

struct RtosObjects {
    adc_oneshot_unit_handle_t adc;
    QueueHandle_t displaySamples;
    QueueHandle_t alarmSamples;
    EventGroupHandle_t events;
    SemaphoreHandle_t stateMutex;
    SemaphoreHandle_t serialMutex;
    TaskHandle_t display;
    DisplayMode mode;
};

extern RtosObjects monitor;

void waitForStartup();
void logMessage(const char *format, ...) __attribute__((format(printf, 1, 2)));
void initRtosObjects();
