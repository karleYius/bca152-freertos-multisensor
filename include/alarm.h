#pragma once

enum class AlarmState
{
    NORMAL,
    LOW_TEMPERATURE,
    HIGH_TEMPERATURE
};

AlarmState evaluateTemperature(float temperature);

AlarmState evaluateMeasurement(bool valid, float temperature);

#ifdef ESP_PLATFORM
#include "esp_err.h"
#include "driver/gpio.h"

constexpr gpio_num_t BUZZER_PIN = GPIO_NUM_25;

esp_err_t initBuzzer();
void alarmTask(void *);
#endif
