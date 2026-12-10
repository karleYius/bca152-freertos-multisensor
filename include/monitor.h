#pragma once

#include "driver/gpio.h"
#include "esp_adc/adc_oneshot.h"
#include "freertos/FreeRTOS.h"
#include "freertos/event_groups.h"
#include "freertos/queue.h"
#include "freertos/semphr.h"
#include "freertos/task.h"
#include "monitor_logic.h"

constexpr gpio_num_t DHT_PIN = GPIO_NUM_4;
constexpr gpio_num_t OLED_SDA = GPIO_NUM_21;
constexpr gpio_num_t OLED_SCL = GPIO_NUM_22;
constexpr gpio_num_t ENCODER_CLK = GPIO_NUM_18;
constexpr gpio_num_t ENCODER_DT = GPIO_NUM_19;
constexpr gpio_num_t ENCODER_SW = GPIO_NUM_23;
constexpr gpio_num_t PIR_PIN = GPIO_NUM_27;
constexpr gpio_num_t BUZZER_PIN = GPIO_NUM_25;
constexpr adc_channel_t LIGHT_CHANNEL = ADC_CHANNEL_6;
constexpr EventBits_t EVENT_ACTIVE = BIT0;
constexpr EventBits_t EVENT_MOTION = BIT1;
constexpr EventBits_t EVENT_ALARM = BIT2;
constexpr EventBits_t EVENT_STARTED = BIT3;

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

struct Monitor {
    adc_oneshot_unit_handle_t adc;
    QueueHandle_t displaySamples;
    QueueHandle_t alarmSamples;
    EventGroupHandle_t events;
    SemaphoreHandle_t stateMutex;
    SemaphoreHandle_t serialMutex;
    TaskHandle_t display;
    DisplayMode mode;
};

extern Monitor monitor;

void waitForStartup();
void logMessage(const char *format, ...) __attribute__((format(printf, 1, 2)));
void sensorTask(void *);
void displayTask(void *);
void inputTask(void *);
void motionTask(void *);
void alarmTask(void *);
esp_err_t initBuzzer();
