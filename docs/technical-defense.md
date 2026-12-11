# Individual technical checkoff

1. **Why SensorTask?** It owns DHT22 and ADC acquisition and sends periodic samples to independent consumers. OLED and buzzer operations do not affect the acquisition code path.
2. **Why these priorities?** Motion and input are at 3 to respond to brief external changes. Sensor and alarm are at 2 to acquire and evaluate promptly. Display is at 1 because it can render after the higher-priority work blocks.
3. **What does `vTaskDelayUntil` do?** It advances a fixed wake reference by 200 ticks. Ordinary relative delay would add execution time to each 2 s period.
4. **What happens during a delay?** The task becomes Blocked until its wake tick. Other Ready tasks can run.
5. **What crosses the queues?** A display snapshot contains temperature, humidity, light and validity flags. A separate alarm mailbox contains temperature and validity.
6. **Why queues?** FreeRTOS atomically copies each sample. Overwriting length-one queues prevents backlog, and one consumer cannot remove the other consumer's data.
7. **What do the mutexes protect?** The state mutex protects the shared mode written by InputTask and read by DisplayTask. The serial mutex protects a whole application output call against competing application tasks.
8. **Where could a race occur?** An unsynchronized mode read could overlap a concurrent encoder write on the other core. DisplayTask snapshots mode under the mutex and performs I²C after release.
9. **What are the signals?** Startup releases all tasks, ACTIVE represents occupancy, MOTION represents current PIR level, and ALARM represents the buzzer command. Notifications prompt DisplayTask to check snapshots after sampling, navigation or a motion/state change.
10. **Who owns the OLED?** DisplayTask owns it after initialization. The cursor, framebuffer and I²C operations stay under one owner.
11. **What if a high-priority task never blocks?** It may keep a core busy and delay lower-priority work sharing it. The other core can mitigate some effects. The controlled experiment still requires observation.
12. **Ready versus Blocked?** Ready means eligible for CPU time. Blocked means waiting for an event or a deadline and ineligible until that condition changes.
13. **What do tests exercise?** Strict temperature boundaries, invalid-measurement inhibition, both directions and wraparound, state transitions, exact inactivity boundary and motion precedence.
14. **What did Cppcheck show?** Review the command-specific results and interpretations in [static analysis](static-analysis.md). Explain the difference between analyzer limitations and a verified defect in project code.
15. **What changes physically?** Verify pinout and flash size, proper pull-ups, sensor voltage and timing, ADC calibration, and piezo drive limits. Wokwi does not establish physical signal integrity or interrupt latency.

At 100 Hz a tick is 10 ms. The earlier 5 ms conversion truncated to zero. The 10 ms delay is preserved in both occupancy states. The encoder samples CLK during inactivity and suppresses the first active-edge interpretation.

AlarmTask independently reacts to each available valid temperature and controls LEDC. Invalid data produces an unavailable display indication and inhibits the audible alarm. On PIR high, MotionTask refreshes the inactivity timer, sets ACTIVE and notifies the display so it can render its retained mailbox.

`main.cpp` initializes hardware and starts tasks. `rtos_objects.cpp` initializes IPC and provides synchronized logging. The native tests link the same decision functions in `input.cpp`, `alarm.cpp` and `system_state.cpp` used by the ESP32.

**Why FreeRTOS?** Sensor, input, display, motion and alarm work have different triggers and latency needs. Tasks can wait independently while the scheduler runs work that is ready.

**What changes without the serial mutex?** Tasks can reach the logging call concurrently. The C library may still serialize complete calls, so interleaved text is a possible observation and remains to be tested.
