# Real-Time Multisensor Room Monitoring System

**Laboratory Activity No. 1 · BCA152 Microcontrollers**

Mindanao State University – Iligan Institute of Technology

**Submission copy. Student identification and original captures are pending.**

Student details and section to be completed before submission.

## 1. Problem and Requirements

The room monitor measures temperature, humidity and relative ambient light, senses occupancy through the PIR module, and presents readings on a four-page OLED. It enters INACTIVE after 15 seconds without PIR high and wakes automatically on motion. While inactive, the display sleeps and the acquisition and alarm tasks continue. The piezo activates for valid temperatures strictly below 18 °C or above 30 °C. The Wokwi adaptation combines ESP32-DevKitC V4, DHT22, LDR, encoder, PIR, OLED and piezo in an interactive simulated circuit.

## 2. System Architecture and Design

The DHT22 on GPIO 4 provides digital humidity and temperature. The LDR module's analog output reaches GPIO 34 (ADC1 channel 6). The SSD1306 uses I²C GPIO 21/22 at 0x3C. The KY-040 uses 18, 19 and 23; SW is reserved. PIR uses GPIO 27. GPIO 25 generates a 2 kHz LEDC waveform for the piezo. The ESP32 board and SDK are configured for 4 MB flash, consistent with the Wokwi ESP32 app-image configuration. Partition layout was retained.

Startup in `src/main.cpp` initializes hardware and starts the tasks. `src/rtos_objects.cpp` creates the shared RTOS objects. Separate tasks own sensor acquisition, OLED rendering, encoder input, motion and alarm. `src/input.cpp`, `src/alarm.cpp` and `src/system_state.cpp` supply hardware-independent decisions. The DHT22 and SSD1306 C drivers live under `drivers/`. MotionTask updates the ACTIVE bit using the PIR level and elapsed ticks. The system and state diagrams are in `docs/images/`.

| Device signal | ESP32 connection |
|---|---|
| DHT22 data | GPIO 4 |
| LDR analog output | GPIO 34, ADC1 channel 6 |
| SSD1306 SDA and SCL | GPIO 21 and GPIO 22, I²C address 0x3C |
| Encoder CLK, DT and SW | GPIO 18, GPIO 19 and GPIO 23 |
| PIR output | GPIO 27 |
| Piezo positive | GPIO 25, negative terminal to ground |

The supplied rubric and requirements matrix define coverage. The original laboratory instruction document was unavailable.

## 3. FreeRTOS Architecture

| Task | Responsibility | Priority | Stack | Period or trigger | IPC and blocking |
|---|---|---:|---:|---|---|
| InputTask | Process encoder | 3 | 4096 B | 10 ms poll, 50 ms debounce | Tick delay, mode mutex, display notify |
| MotionTask | Evaluate PIR/occupancy | 3 | 4096 B | 100 ms poll | Tick delay, event bits, display notify |
| SensorTask | DHT22 and ADC | 2 | 4096 B | Fixed 2 s cadence | Absolute delay, two overwrite queues, display notify |
| AlarmTask | Evaluate and sound piezo | 2 | 4096 B | Temperature sample | Indefinite queue receive, alarm bit |
| DisplayTask | Draw OLED pages | 1 | 4096 B | Notification | Indefinite notification wait, mode mutex, latest-value peek |

Tasks are unpinned. Priority 3 gives input and occupancy handling prompt access to CPU time. Priority 2 serves sensing and alarm evaluation. Display work can wait through higher-priority activity. A startup gate ensures no task accesses a display handle before all resources are available. Creation failures stop startup through ESP-IDF's checked error path.

Running means executing on a core. Ready means eligible to run. Blocked means waiting for a deadline or an RTOS resource. Suspended means explicitly made ineligible until resumed. Deleted means the task has been removed. These are conceptual scheduler states. No simulator task-state trace was captured for this report. SensorTask uses `vTaskDelayUntil` because advancing an absolute wake reference avoids accumulating ordinary processing time as periodic drift.

SensorTask copies samples into two one-slot queues using overwrite. DisplayTask peeks a complete sample and AlarmTask receives from its own queue. The state mutex protects the display mode against concurrent encoder writes. The serial mutex protects application log calls from simultaneous use by sensor, input, motion, alarm and display tasks. Log calls can still wait for UART output and unrelated SDK logging follows its own path.

| Bit | Producer | Condition and consumer |
|---|---|---|
| STARTED/BIT3 | app_main | Once after initialization, all five tasks wait on it |
| ACTIVE/BIT0 | app_main and MotionTask | Set on startup and motion, cleared at inactivity; InputTask and DisplayTask gate their work, MotionTask reads current state |
| MOTION/BIT1 | MotionTask | Set while PIR high and cleared on low; DisplayTask renders it |
| ALARM/BIT2 | AlarmTask | Set while buzzer commanded on, cleared on normal or invalid; diagnostic state |

SensorTask, InputTask and MotionTask directly notify DisplayTask. Notifications can coalesce because the display renders current state instead of replaying every event.

## 4. Implementation

The DHT22 driver polls timed transitions, validates a checksum and decodes signed temperature. The sensor task flags driver failures, logs errors and provides unavailable values to the OLED. It also marks failed ADC conversions unavailable. The LDR percent scales the 12-bit raw ADC range. A bad sample inhibits the buzzer to avoid false activation. This policy can temporarily silence an existing alarm during a sensor failure, which is acceptable for this lab demonstration and is reported in diagnostics.

InputTask keeps the established 10 ms poll, accepts debounced CLK falling edges and uses DT to choose direction. It updates the mode under the state mutex and requests redraw. On wake it suppresses edge interpretation until it has an active baseline. DisplayTask takes a local mode copy and is the only runtime OLED owner. It selects SSD1306 page addressing consistently with its page writes, and renders minus and percent glyphs. Sleep and wake use display-off/on commands. The latest mailbox snapshot can be up to one sensor interval old under normal operation. Longer age is possible if acquisition or scheduling is delayed.

## 5. Verification and Testing

The submission ESP32 build passed with 12,748 bytes of RAM and 229,701 bytes of application flash. The Wokwi BIN embeds the matching ELF hash. The three fault images were built and checked separately from the default firmware.

PlatformIO Native with Unity passed 17 of 17 tests, with exit status 0. The tests link the same decision functions as the firmware. See [unit testing](unit-testing.md) for individual cases.

Student-observed runs on the isolated variants verified sensor updates, encoder navigation, and OLED sleep and PIR wake. EX-03 also verified temperature alarm operation. The [functional matrix](functional-verification.md) retains separate pending entries for default-image tests without individual evidence. Original captures and full serial logs were unavailable in the workspace. The EX-01 watchdog excerpt was preserved as text.

| Experiment | Observed outcome |
|---|---|
| EX-01, removed input blocking | Initial functional checks passed. The watchdog flagged IDLE1 while InputTask ran on CPU 1. The simulator later became unresponsive. |
| EX-02, priority 3 to 23 with 10 ms blocking | Functional checks and serial responsiveness were normal. The student corrected an earlier watchdog report after reviewing the recording. No watchdog or reset was observed. |
| EX-03, bypassed serial mutex | Functional checks, including the alarm, passed. Serial output stayed normal. No watchdog warning, reset, or difference from normal firmware was reported. |

## 6. Static Code Analysis

Cppcheck 2.11 passed with package headers excluded. It reported 14 low-severity unused-function findings, each contradicted by an application call site or task registration. Standard analysis fails on the Xtensa GCC header parser issue. Scope, commands and source evidence are in [static-analysis.md](static-analysis.md). Manual review covered ownership, mutex ordering, sample freshness, startup checks and blocking.

## 7. Engineering Discussion

The earlier 5 ms encoder setting yielded zero ticks at 100 Hz. The prior milestone corrected it to 10 ms. The former display path only drew after a queue receive, so navigation could wait for the next sample and prolonged inactivity left old samples queued. Notifications and overwrite mailboxes address both cases. A single mode mutex prevents a cross-core read/write race. An authoritative event group bit avoids a redundant state enum that could drift from the active bit. Two mailbox copies cost a small amount of memory and decouple consumers. Disabling the OLED controller reduces activity while the sensor and alarm paths remain available.

The EX-01 watchdog evidence is consistent with the continuously runnable InputTask starving IDLE1. EX-02 showed that a high-priority task that blocks can leave time for other tasks to execute. EX-03 showed no visible corruption under the tested workload. The library may serialize individual writes, while the application mutex provides explicit coordination among callers. These results contain no CPU utilization or latency measurements.

The DHT edge-capture wait is bounded but timing-sensitive. A physical deployment would verify pull-ups, ADC behavior, piezo current, waveform quality, response to missed samples and real scheduling. A production safety system would need a separate sensor-failure indicator and a defined fail-safe strategy.

## 8. Conclusion

The build and native unit suite verified the firmware and its decision logic. The fault runs showed the scheduling risk of a continuously runnable task and the importance of measuring synchronization effects under an actual workload. The remaining default-firmware evidence and original captures should be attached to the submission.

## Requirements traceability

| ID | Implementation | Verification |
|---|---|---|
| FR-01 | SensorTask, DHT22 | FT-01, RG-05 |
| FR-02 | SensorTask, DHT22 | FT-02, RG-05 |
| FR-03 | SensorTask, ADC1 | FT-03 |
| FR-04 | MotionTask, PIR | FT-08 |
| FR-05 | DisplayTask, SSD1306 | FT-01–03, RG-06 |
| FR-06 | InputTask, navigation logic | Four navigation cases, FT-04–05 |
| FR-07 | AlarmTask, alarm logic, LEDC | Eight alarm cases, FT-06–07, RG-01, RG-05, RG-07 |
| FR-08 | MotionTask, event group | State cases, FT-08–10 |
| FR-09 | MotionTask, tick deadline | activeBeforeTimeout, activeAtTimeout, FT-09 |
| FR-10 | MotionTask, PIR wake | inactiveWithMotion, FT-10, RG-03 |
| RT-01–07 | Startup, tasks, queues, mutexes, events, notifications and operating state | Build and source review, FT scenarios and EX-01–03 |

The expanded [traceability matrix](requirements-traceability.md) distinguishes the observed fault-image checks from pending default-image evidence.

## References and acknowledgments

- Espressif, ESP-IDF Programming Guide 5.5, https://docs.espressif.com/projects/esp-idf/en/v5.5/esp32/
- FreeRTOS documentation, https://www.freertos.org/Documentation
- Wokwi, Simulating PlatformIO Projects, https://docs.wokwi.com/vscode/platformio
- Wokwi, buzzer reference, https://docs.wokwi.com/parts/wokwi-buzzer
- Solomon Systech, SSD1306 controller datasheet. Prepared for the BCA152 laboratory at MSU-IIT.
