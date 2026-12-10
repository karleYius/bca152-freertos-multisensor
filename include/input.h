#pragma once

#include "display.h"

DisplayMode nextDisplayMode(DisplayMode mode);
DisplayMode previousDisplayMode(DisplayMode mode);

#ifdef ESP_PLATFORM
#include "driver/gpio.h"

constexpr gpio_num_t ENCODER_CLK = GPIO_NUM_18;
constexpr gpio_num_t ENCODER_DT = GPIO_NUM_19;
constexpr gpio_num_t ENCODER_SW = GPIO_NUM_23;

void inputTask(void *);
#endif
