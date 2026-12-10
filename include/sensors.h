#pragma once

#include "driver/gpio.h"
#include "esp_adc/adc_oneshot.h"

constexpr gpio_num_t DHT_PIN = GPIO_NUM_4;
constexpr adc_channel_t LIGHT_CHANNEL = ADC_CHANNEL_6;

struct SensorData {
    float temperature;
    float humidity;
    int light;
    bool dhtValid;
    bool lightValid;
};

struct TemperatureSample {
    float temperature;
    bool valid;
};

void sensorTask(void *);
