#include "sensors.h"
#include "rtos_objects.h"
#include "dht22.h"

void sensorTask(void *)
{
    waitForStartup();
    TickType_t lastWake = xTaskGetTickCount();
    SensorData data{};
    for (;;) {
        esp_err_t dht = dht22_read(DHT_PIN, &data.temperature, &data.humidity);
        data.dhtValid = dht == ESP_OK;
#ifdef LAB_FAULT_DHT_INVALID
        data.dhtValid = false;
        dht = ESP_ERR_INVALID_RESPONSE;
#endif
        int raw = 0;
        const esp_err_t adc = adc_oneshot_read(monitor.adc, LIGHT_CHANNEL, &raw);
        data.lightValid = adc == ESP_OK;
        if (data.lightValid) {
            data.light = raw * 100 / 4095;
        }
        const TemperatureSample sample{data.temperature, data.dhtValid};
        xQueueOverwrite(monitor.displaySamples, &data);
        xQueueOverwrite(monitor.alarmSamples, &sample);
        xTaskNotifyGive(monitor.display);

        if (data.dhtValid && data.lightValid) {
            logMessage("Temperature: %.2f C | Humidity: %.2f %% | Light: %d%%\n",
                       data.temperature, data.humidity, data.light);
        } else {
            logMessage("Sensor status: DHT22=%s ADC=%s\n",
                       esp_err_to_name(dht), esp_err_to_name(adc));
        }
        vTaskDelayUntil(&lastWake, pdMS_TO_TICKS(2000));
    }
}
