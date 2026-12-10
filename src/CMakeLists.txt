idf_component_register(
    SRCS main.cpp monitor.cpp monitor_logic.cpp sensors.cpp display.cpp input.cpp
         motion.cpp alarm.cpp alarmlogic.cpp dht22.c ssd1306.c
    INCLUDE_DIRS ../include
)
