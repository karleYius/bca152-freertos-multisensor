#pragma once

enum class DisplayMode { TEMPERATURE, HUMIDITY, LIGHT, MOTION };

#ifdef ESP_PLATFORM
#include "driver/gpio.h"

constexpr gpio_num_t OLED_SDA = GPIO_NUM_21;
constexpr gpio_num_t OLED_SCL = GPIO_NUM_22;

void displayTask(void *);
#endif
