# Static analysis

Cppcheck 2.11 came from PlatformIO package `tool-cppcheck@1.21100.230717`.

- `pio check -e esp32dev` exited 1 in this session. A prior verbose run located the parser failure in Xtensa GCC 14.2.0 `bits/c++config.h:547`.
- `pio check -e esp32dev --skip-packages` exited 0 with 14 low-severity `unusedFunction` findings and zero medium or high. Both relocated drivers were included.

| Reported definitions | Application evidence |
|---|---|
| `dht22_read`, drivers/dht22/dht22.c:25 | SensorTask calls it in src/sensors.cpp. |
| `ssd1306_init`, `ssd1306_set_cursor`, `ssd1306_write_text`, drivers/ssd1306/ssd1306.c:169,234,254 | Hardware setup calls init. DisplayTask rendering calls cursor and text functions. |
| `initBuzzer`, src/alarm.cpp:35 | Hardware setup calls it from src/main.cpp. |
| `alarmTask` src/alarm.cpp:55, `displayTask` src/display.cpp:46, `inputTask` src/input.cpp:34, `motionTask` src/motion.cpp:5, `sensorTask` src/sensors.cpp:5 | app_main registers each through startTask and xTaskCreate. |
| `initRtosObjects`, `waitForStartup`, `logMessage`, src/rtos_objects.cpp:8,20,25 | app_main initializes IPC. Tasks call the startup gate and logger. |
| `nextSystemState`, src/system_state.cpp:3 | MotionTask calls it with sampled PIR and elapsed ticks. |

All 14 findings have an application call site or task registration. No firmware fixes or suppressions were needed. Excluding packages limits header coverage. Runtime scheduling and peripheral behavior require simulator or hardware evidence.
