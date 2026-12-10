#pragma once

#include "driver/gpio.h"

constexpr gpio_num_t PIR_PIN = GPIO_NUM_27;

void motionTask(void *);
