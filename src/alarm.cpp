#include "alarm.h"

static constexpr float LOW_TEMPERATURE_LIMIT = 18.0f;
static constexpr float HIGH_TEMPERATURE_LIMIT = 30.0f;

AlarmState evaluateTemperature(float temperature)
{
    if (temperature < LOW_TEMPERATURE_LIMIT)
    {
        return AlarmState::LOW_TEMPERATURE;
    }

    if (temperature > HIGH_TEMPERATURE_LIMIT)
    {
        return AlarmState::HIGH_TEMPERATURE;
    }

    return AlarmState::NORMAL;
}

AlarmState evaluateMeasurement(bool valid, float temperature)
{
    return valid ? evaluateTemperature(temperature) : AlarmState::NORMAL;
}

#ifdef ESP_PLATFORM
#include "rtos_objects.h"
#include "driver/ledc.h"

namespace {
constexpr ledc_mode_t MODE = LEDC_LOW_SPEED_MODE;
constexpr ledc_channel_t CHANNEL = LEDC_CHANNEL_0;
}

esp_err_t initBuzzer()
{
    ledc_timer_config_t timer{};
    timer.speed_mode = MODE;
    timer.duty_resolution = LEDC_TIMER_8_BIT;
    timer.timer_num = LEDC_TIMER_0;
    timer.freq_hz = 2000;
    timer.clk_cfg = LEDC_AUTO_CLK;
    const esp_err_t result = ledc_timer_config(&timer);
    if (result != ESP_OK) {
        return result;
    }
    ledc_channel_config_t channel{};
    channel.gpio_num = BUZZER_PIN;
    channel.speed_mode = MODE;
    channel.channel = CHANNEL;
    channel.timer_sel = LEDC_TIMER_0;
    return ledc_channel_config(&channel);
}

void alarmTask(void *)
{
    waitForStartup();
    AlarmState prior = AlarmState::NORMAL;
    bool priorValid = false;
    for (;;) {
        TemperatureSample sample{};
        if (xQueueReceive(monitor.alarmSamples, &sample, portMAX_DELAY) != pdPASS) {
            continue;
        }
        const AlarmState state = evaluateMeasurement(sample.valid, sample.temperature);
        if (state != prior) {
            const bool sounding = state != AlarmState::NORMAL;
            ESP_ERROR_CHECK(ledc_set_duty(MODE, CHANNEL, sounding ? 128 : 0));
            ESP_ERROR_CHECK(ledc_update_duty(MODE, CHANNEL));
            if (sounding) {
                xEventGroupSetBits(monitor.events, EVENT_ALARM);
            } else {
                xEventGroupClearBits(monitor.events, EVENT_ALARM);
            }
        }
        if (state != prior || sample.valid != priorValid) {
            const char *label = "UNAVAILABLE";
            if (sample.valid) {
                label = state == AlarmState::LOW_TEMPERATURE ? "LOW TEMPERATURE" :
                        state == AlarmState::HIGH_TEMPERATURE ? "HIGH TEMPERATURE" :
                        "NORMAL";
            }
            logMessage("Alarm: %s\n", label);
        }
        prior = state;
        priorValid = sample.valid;
    }
}
#endif
