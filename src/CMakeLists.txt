idf_component_register(
    SRCS main.cpp rtos_objects.cpp system_state.cpp sensors.cpp display.cpp
         input.cpp motion.cpp alarm.cpp dht22.c ssd1306.c
    INCLUDE_DIRS ../include
    REQUIRES esp_adc esp_driver_gpio esp_driver_i2c freertos
    PRIV_REQUIRES esp_driver_ledc esp_rom esp_timer
)
