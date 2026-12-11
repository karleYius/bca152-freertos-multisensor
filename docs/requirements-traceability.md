# Requirements traceability

Firmware references identify the implemented behavior. Unit evidence covers the pure decision logic. Every Wokwi test is pending against the final firmware. See [unit tests](unit-testing.md) and [simulator evidence matrix](functional-verification.md).

Runtime observations on EX-02 and EX-03 support sensor updates, rotary navigation, OLED presentation, inactivity and PIR wake on those variants. EX-03 additionally supports alarm operation. The reported observations do not establish a separate temperature, humidity or light stimulus, both encoder directions, exact timeout timing, or threshold-boundary and invalid-reading tests on the default image. Default test rows remain pending until that evidence is recorded.

| ID | Requirement | Module and function | Unit or source evidence | Functional evidence | Status |
|---|---|---|---|---|---|
| FR-01 | Measure temperature | `src/sensors.cpp` SensorTask, `drivers/dht22/dht22.c` `dht22_read` | Validity tests | FT-01, RG-05 | Implemented, runtime pending |
| FR-02 | Measure humidity | `src/sensors.cpp` SensorTask, `drivers/dht22/dht22.c` `dht22_read` | Sample assignment and checksum | FT-02, RG-05 | Implemented, runtime pending |
| FR-03 | Measure ambient light | sensors.cpp `sensorTask` | ADC1 channel 6 and scaling | FT-03 | Implemented, runtime pending |
| FR-04 | Detect motion | motion.cpp `motionTask` | GPIO27 and motion bit | FT-08 | Implemented, runtime pending |
| FR-05 | Present readings on OLED | `src/display.cpp` DisplayTask, `drivers/ssd1306/ssd1306.c` `ssd1306_update` | Single owner and I²C page writes | FT-01–03, RG-06 | Implemented, runtime pending |
| FR-06 | Navigate with rotary encoder | `src/input.cpp` InputTask, `nextDisplayMode`, `previousDisplayMode` | forward, reverse, forwardWrap, reverseWrap | FT-04–05, RG-02–04 | Native logic passes, runtime pending |
| FR-07 | Sound temperature alarm | `src/alarm.cpp` AlarmTask, `evaluateTemperature`, `evaluateMeasurement` | Five boundary cases and three validity cases | FT-06–07, RG-01, RG-05, RG-07 | Native logic passes, runtime pending |
| FR-08 | Represent ACTIVE/INACTIVE | `src/motion.cpp` MotionTask, `src/system_state.cpp` `nextSystemState` | State suite, authoritative event bit | FT-08–10 | Native logic passes, runtime pending |
| FR-09 | Enter INACTIVE automatically | motion.cpp `motionTask` | activeBeforeTimeout, activeAtTimeout | FT-09 | Logic tested separately from hardware |
| FR-10 | Reactivate automatically | motion.cpp `motionTask` | inactiveWithoutMotion, inactiveWithMotion | FT-10, RG-03 | Logic tested separately from hardware |
| RT-01 | Five native tasks with explicit priorities | main.cpp `startTask` and `app_main` | Firmware build and task source | EX-01–02 | Implemented, runtime pending |
| RT-02 | Periodic acquisition and blocking | sensors.cpp `vTaskDelayUntil`, task waits | Scheduling review | EX-01–02 | Implemented, runtime pending |
| RT-03 | Queue communication | `rtos_objects.cpp` creates, `sensors.cpp` overwrites, DisplayTask peeks, AlarmTask receives | Two one-slot mailboxes and distinct consumers | FT-01, RG-03 | Implemented, runtime pending |
| RT-04 | Mutexes | `input.cpp`, `display.cpp`, `rtos_objects.cpp` | Mode snapshot and `logMessage` serialize access | FT-04–05, EX-03 | Implemented, runtime pending |
| RT-05 | Event groups | `rtos_objects.h`, startup and task modules | STARTED, ACTIVE, MOTION and ALARM bits | FT-08–10 | Implemented, runtime pending |
| RT-06 | Direct notifications | InputTask, MotionTask and SensorTask notify DisplayTask | `xTaskNotifyGive` and `ulTaskNotifyTake` | FT-04, FT-08–10 | Implemented, runtime pending |
| RT-07 | Operating state machine | `motionTask`, `nextSystemState`, ACTIVE bit | Native timeout, wake and precedence cases | FT-08–10 | Native logic passes, runtime pending |
| EX-01 | Demonstrate the effect of removing InputTask blocking | `src/input.cpp` `LAB_FAULT_INPUT_NO_BLOCK` | Fault ELF omits the periodic delay | [Student observations and watchdog excerpt](fault-experiments.md#ex-01-runtime-evidence) | FAULT SUCCESSFULLY DEMONSTRATED |
| EX-02 | Observe higher InputTask priority with blocking retained | `src/main.cpp` `LAB_FAULT_INPUT_HIGH_PRIORITY` | Fault ELF confirms priority 23 and 10 ms delay | [Student-confirmed recording review](fault-experiments.md#ex-02-runtime-evidence) | FUNCTIONAL CHECKS PASSED — NO WATCHDOG OBSERVED DURING RECORDED TEST |
| EX-03 | Observe serial output without the application serial mutex | `src/rtos_objects.cpp` `LAB_FAULT_NO_SERIAL_MUTEX` | Fault ELF omits the serial semaphore take and give | [Student observations](fault-experiments.md#ex-03-runtime-evidence) | NO VISIBLE SERIAL CORRUPTION UNDER TESTED CONDITIONS |
| Submission | Hackster.io publication | Waiver confirmed by the professor, as reported by the student | — | — | NOT REQUIRED — Waived by Professor |
