#include "monitor.h"
#include "ssd1306.h"
#include "driver/i2c_master.h"

namespace {
void initHardware()
{
    adc_oneshot_unit_init_cfg_t adc{};
    adc.unit_id = ADC_UNIT_1;
    ESP_ERROR_CHECK(adc_oneshot_new_unit(&adc, &monitor.adc));
    const adc_oneshot_chan_cfg_t light{ADC_ATTEN_DB_12, ADC_BITWIDTH_DEFAULT};
    ESP_ERROR_CHECK(adc_oneshot_config_channel(monitor.adc, LIGHT_CHANNEL, &light));

    i2c_master_bus_config_t i2c{};
    i2c.i2c_port = I2C_NUM_0;
    i2c.sda_io_num = OLED_SDA;
    i2c.scl_io_num = OLED_SCL;
    i2c.clk_source = I2C_CLK_SRC_DEFAULT;
    i2c.glitch_ignore_cnt = 7;
    i2c.flags.enable_internal_pullup = true;
    i2c_master_bus_handle_t bus{};
    ESP_ERROR_CHECK(i2c_new_master_bus(&i2c, &bus));
    ESP_ERROR_CHECK(ssd1306_init(bus, 0x3C));

    gpio_config_t encoder{};
    encoder.pin_bit_mask = (1ULL << ENCODER_CLK) | (1ULL << ENCODER_DT) |
                           (1ULL << ENCODER_SW);
    encoder.mode = GPIO_MODE_INPUT;
    encoder.pull_up_en = GPIO_PULLUP_ENABLE;
    ESP_ERROR_CHECK(gpio_config(&encoder));

    gpio_config_t pir{};
    pir.pin_bit_mask = 1ULL << PIR_PIN;
    pir.mode = GPIO_MODE_INPUT;
    ESP_ERROR_CHECK(gpio_config(&pir));
    ESP_ERROR_CHECK(initBuzzer());
}

void startTask(TaskFunction_t function, const char *name, UBaseType_t priority,
               TaskHandle_t *handle = nullptr)
{
    ESP_ERROR_CHECK(xTaskCreate(function, name, 4096, nullptr, priority, handle) == pdPASS
                        ? ESP_OK : ESP_ERR_NO_MEM);
}
}

extern "C" void app_main()
{
    initHardware();
    monitor.displaySamples = xQueueCreate(1, sizeof(SensorData));
    monitor.alarmSamples = xQueueCreate(1, sizeof(TemperatureSample));
    monitor.events = xEventGroupCreate();
    monitor.stateMutex = xSemaphoreCreateMutex();
    monitor.serialMutex = xSemaphoreCreateMutex();
    ESP_ERROR_CHECK(monitor.displaySamples && monitor.alarmSamples && monitor.events &&
                    monitor.stateMutex && monitor.serialMutex ? ESP_OK : ESP_ERR_NO_MEM);
    monitor.mode = DisplayMode::TEMPERATURE;

    startTask(displayTask, "DisplayTask", 1, &monitor.display);
    startTask(sensorTask, "SensorTask", 2);
    startTask(alarmTask, "AlarmTask", 2);
#ifdef LAB_FAULT_INPUT_HIGH_PRIORITY
    startTask(inputTask, "InputTask", configMAX_PRIORITIES - 2);
#else
    startTask(inputTask, "InputTask", 3);
#endif
    startTask(motionTask, "MotionTask", 3);
    logMessage("Room monitor started | State: ACTIVE\n");
    xEventGroupSetBits(monitor.events, EVENT_STARTED | EVENT_ACTIVE);
}
