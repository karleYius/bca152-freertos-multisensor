idf_component_register(
    SRCS main.cpp rtos_objects.cpp system_state.cpp sensors.cpp display.cpp
         input.cpp motion.cpp alarm.cpp
         "../drivers/dht22/dht22.c" "../drivers/ssd1306/ssd1306.c"
    INCLUDE_DIRS ../include
    PRIV_INCLUDE_DIRS "../drivers/dht22" "../drivers/ssd1306"
    REQUIRES esp_adc esp_driver_gpio esp_driver_i2c freertos
    PRIV_REQUIRES esp_driver_ledc esp_rom esp_timer
)
