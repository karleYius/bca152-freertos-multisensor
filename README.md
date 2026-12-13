# Real-Time Multisensor Room Monitoring System

The ESP32 monitor samples room conditions, displays readings on an OLED, and sounds a piezo alarm when a valid temperature falls outside the normal range. Built for BCA152 Microcontrollers Laboratory Activity No. 1 at Mindanao State University – Iligan Institute of Technology, it uses ESP-IDF and native FreeRTOS, builds with PlatformIO, and runs in Wokwi. [Laboratory report](docs/laboratory-report.pdf)

## Project Overview

Room conditions can change while nobody is looking at the display. This project keeps sampling temperature, relative humidity, and ambient light while the OLED sleeps, and it can sound a temperature alarm during that time. When the PIR sensor detects motion, the OLED wakes so the user can browse the readings with the rotary encoder.

The ESP32 provides the ADC for the light sensor, I²C for the OLED, and PWM for the piezo buzzer. FreeRTOS lets sensing, display, input, motion, and alarm tasks wait independently for their next sample or event. For example, a page change can request a redraw between sensor samples. Wokwi lets students exercise the same firmware with simulated sensor and encoder inputs before wiring a physical circuit.

## Features

- **Temperature and humidity.** A DHT22 supplies temperature and relative humidity readings every two seconds.
- **Ambient light.** The ESP32 ADC reads the photoresistor output and scales it to a relative percentage of the ADC range.
- **PIR motion detection.** The monitor shows whether the PIR sensor currently detects motion.
- **Rotary encoder navigation.** Turn the encoder in either direction to cycle through the four pages, with wraparound at both ends.
- **SSD1306 OLED.** The I²C display presents Temperature, Humidity, Light, and Motion pages. A page change can trigger a redraw using the latest available readings.
- **Temperature alarm.** A piezo buzzer sounds at 2 kHz when a valid reading is below 18 °C or above 30 °C. Both endpoints are within the normal range, and invalid readings suppress the alarm.
- **Inactivity and wake.** After 15 seconds without PIR activity, the OLED turns off and navigation pauses. Motion wakes the display. Sampling and alarm evaluation continue while it sleeps.
- **FreeRTOS multitasking.** Five tasks handle sensing, input, motion, display, and alarms. Two queues carry current samples, mutexes protect the shared display mode and application logs, event bits track system state, and task notifications request display updates.

## Learning Objectives

- Set up and build an ESP32 firmware project with PlatformIO and ESP-IDF, then run it with the simulated circuit in Wokwi.
- Read temperature, humidity, light, and motion sensors, handle rotary encoder input, and control an OLED and buzzer.
- Organize firmware into modules and keep hardware-independent decisions separate from hardware drivers so they can be tested on a computer.
- Create and manage FreeRTOS tasks, explain how priority and blocking affect scheduling, and sample sensors at regular intervals with `vTaskDelayUntil()`.
- Pass sensor readings and alarm updates between tasks through queues, and use mutexes to protect shared state and serial output.
- Use event groups to track system conditions and task notifications to wake the display task when an update is needed.
- Implement an `ACTIVE`/`INACTIVE` state machine that enters inactivity after a timeout and returns to active mode on PIR motion.
- Write and run automated Unity unit tests with PlatformIO and review static analysis findings from Cppcheck.
- Use Git commits to track meaningful development milestones.

## System Architecture

```mermaid
flowchart LR
    subgraph Inputs["Input hardware"]
        DHT["DHT22 temperature and humidity"]
        LDR["LDR light sensor"]
        PIR["PIR motion sensor"]
        Encoder["Rotary encoder"]
    end

    subgraph ESP32["ESP32 microcontroller (ESP-IDF and FreeRTOS)"]
        Sensor["SensorTask"]
        Motion["MotionTask"]
        Input["InputTask"]
        State["System state: ACTIVE and MOTION event bits"]
        Page["Selected page (mutex protected)"]
        DisplayQueue["Display sample queue"]
        AlarmQueue["Temperature sample queue"]
        Display["DisplayTask"]
        Alarm["AlarmTask"]

        Sensor --> DisplayQueue --> Display
        Sensor --> AlarmQueue --> Alarm
        Motion --> State --> Display
        State -->|ACTIVE gates navigation| Input
        Input --> Page --> Display
    end

    subgraph Outputs["Output hardware"]
        OLED["SSD1306 OLED"]
        Buzzer["Piezo buzzer"]
    end

    DHT --> Sensor
    LDR --> Sensor
    PIR --> Motion
    Encoder --> Input
    Display -->|I2C| OLED
    Alarm -->|PWM| Buzzer
```

*System architecture. The OLED shows the selected page when the system is active. Sensor, encoder, and motion updates request a redraw through task notifications. The alarm checks temperature samples from its own queue.* [Hardware overview diagram](docs/images/system.mmd)

**Hardware layer**

The DHT22 driver decodes timed pulses on a single GPIO data line to obtain temperature and humidity. The ESP32's ADC reads the LDR module's analog output as a relative light level. The PIR reports motion through a digital GPIO input, and the firmware reads the rotary encoder's CLK and DT signals to determine which way it turned. The ESP32 sends commands and display data to the SSD1306 over I²C and drives the piezo buzzer with a PWM signal.

**Firmware layer**

| Module | Responsibility |
|---|---|
| `main.cpp` | Configures the hardware, initializes the FreeRTOS objects, creates the five tasks, and signals that startup is complete. |
| `sensors.cpp` | Reads the DHT22 and LDR, checks whether each reading succeeded, and publishes the latest sample. |
| `display.cpp` | Renders the selected page through the SSD1306 driver and turns the OLED on or off as the system changes state. |
| `input.cpp` | Polls and debounces the encoder, determines rotation direction, and changes the selected page while the system is active. |
| `motion.cpp` | Polls the PIR, tracks the time since motion, and applies the state transition decision. |
| `alarm.cpp` | Checks temperature validity and thresholds and controls the buzzer. |
| `system_state.cpp` | Decides the next `ACTIVE` or `INACTIVE` state from the current state, motion, and elapsed time. |
| `rtos_objects.cpp` | Creates the queues, mutexes, and event group, and provides helpers for startup and application logging. |

**FreeRTOS layer**

`SensorTask` samples the DHT22 and LDR every two seconds. It puts the latest readings in one queue for `DisplayTask` and sends temperature and its validity flag through a separate queue to `AlarmTask`, which waits for a sample before deciding whether the buzzer should sound.

`InputTask` updates the page selection under a mutex. `MotionTask` updates the motion and active flags in the event group, making the system inactive after 15 seconds without motion and reactivating it when the PIR detects motion. Both tasks can notify `DisplayTask`, as can `SensorTask`. On notification, `DisplayTask` reads the current state and either turns off the OLED or renders the selected page using the latest available data. Sampling and alarm checks continue during inactivity.

Separate modules give hardware access and decision rules clear places to change. The native tests can exercise page navigation, alarm thresholds, and state transitions without peripherals. Separate tasks let the display respond to input or motion between sensor samples, while the display and alarm tasks can block until work arrives.

## FreeRTOS Architecture

The ESP32 firmware uses native FreeRTOS through ESP-IDF. `SensorTask`, `DisplayTask`, `InputTask`, `MotionTask`, and `AlarmTask` have independent work and waiting periods. A single sequential loop would have to manage all five schedules explicitly. With FreeRTOS, the encoder and PIR can be checked while sensing waits for its next sample, and the display and alarm can respond as updates arrive.

A **Running** task is executing on a CPU core. A **Ready** task can execute when the scheduler selects it. A **Blocked** task is waiting for a delay to expire or for an event such as a queue message or notification.

Priority determines which eligible ready task gets CPU time first. Delays and incoming work determine how often a task becomes ready. For example, `InputTask` and `MotionTask` share priority 3 but poll at different rates. A high-priority task that stays ready can keep lower-priority work off a core. The polling delays and event-driven waits in the normal firmware give lower-priority tasks and the idle tasks opportunities to run.

Calling `vTaskDelay()` blocks the current task for a number of ticks counted from the call. `InputTask` and `MotionTask` use it between polls, so the time spent checking each input adds to the interval between checks. `SensorTask` uses `vTaskDelayUntil()` to schedule each two-second wake time from the previous scheduled wake time. This keeps ordinary variations in sample-processing time from accumulating as drift. When the delay expires, the task becomes ready and runs when the scheduler can dispatch it.

Tasks also block when work is unavailable. At startup all five wait for the startup event bit. After startup, `AlarmTask` waits on an empty temperature queue, and `DisplayTask` waits for a notification when there are no pending updates. These waits give other tasks CPU time that continuous polling would use. Mutexes protect the selected page and application logs, and event bits track operating conditions.

The [task communication diagram](#task-notifications) shows how the tasks exchange samples and coordinate updates.

## Hardware / Simulated Components

The room monitor runs as a seven-component Wokwi simulation. Simulated readings, signal timing, and device behavior can differ from those of a physical circuit. [Wokwi circuit definition](diagram.json)

| Component | Purpose | How it is used |
|---|---|---|
| ESP32 DevKitC V4 | Main microcontroller | Runs ESP-IDF and FreeRTOS, reads the sensors and encoder, and drives both outputs. |
| DHT22 | Temperature and relative humidity | Supplies both readings over one timed digital data line. |
| Photoresistor (LDR) module | Ambient light | Sends an analog level that the firmware reports as a percentage of the ADC range. |
| PIR motion sensor | Motion detection | Reports motion for the Motion page and the display sleep and wake logic. |
| KY-040 rotary encoder | Page navigation | Turning the knob moves forward or backward through the four OLED pages. |
| SSD1306 OLED | Visual output | Shows the selected reading or motion status and turns off during inactivity. |
| Piezo buzzer | Audible temperature alarm | Sounds when a valid temperature falls outside the normal range. |

<img width="1262" height="1030" alt="Screenshot 2026-12-13 133751" src="https://github.com/user-attachments/assets/d332f3e2-7837-4e9f-bad3-64895e06f2ff" />
The capture should show the ESP32, all six peripherals, and their connections.

## Pin Configuration

| Component | Signal | ESP32 GPIO | Purpose |
|---|---|---:|---|
| DHT22 | Data | 4 | Sends the start pulse and reads the timed digital response on the same line. |
| Photoresistor (LDR) | AO | 34 | Reads the analog level through ADC1 channel 6. |
| PIR motion sensor | OUT | 27 | Reads a digital high when motion is detected. |
| KY-040 rotary encoder | CLK | 18 | Detects falling edges on this digital input. |
| KY-040 rotary encoder | DT | 19 | Reads this digital input at a CLK falling edge to determine direction. |
| KY-040 rotary encoder | SW | 23 | Wired and configured as a pull-up input. The firmware leaves the button unused. |
| SSD1306 OLED | SDA | 21 | Carries I²C data. |
| SSD1306 OLED | SCL | 22 | Carries the I²C clock. |
| Piezo buzzer | PWM | 25 | Drives the buzzer with a 2 kHz digital PWM signal. The other terminal connects to ground. |

The SSD1306 uses I²C address `0x3C`.

## Task Design

| Task | Responsibility | Priority | Trigger / period | Blocking behavior |
|---|---|---:|---|---|
| `SensorTask` | Reads the DHT22 and LDR and publishes measurements with validity flags. | 2 | Every 2 s | Uses `vTaskDelayUntil()` to maintain the DHT22 sampling cadence. |
| `DisplayTask` | Renders the selected OLED page and handles display sleep and wake. | 1 | Notification after a sensor sample, page change, or motion or activity change | Waits on `ulTaskNotifyTake()`. Its lower priority lets input and sampling take precedence when they are ready. |
| `InputTask` | Polls and debounces the encoder and changes pages while the system is active. | 3 | Polls with a 10 ms delay between checks | Calls `vTaskDelay()` between polls so encoder checks stay frequent and other tasks have CPU time. |
| `MotionTask` | Polls the PIR and updates motion status and the inactivity state. | 3 | Polls with a 100 ms delay between checks | Calls `vTaskDelay()` between polls, checking for wake-up and timeout without polling continuously. |
| `AlarmTask` | Evaluates each received temperature sample and updates the buzzer. | 2 | Temperature sample available | Waits on `xQueueReceive()` so it can run when a sample is published. |

The table describes the normal firmware. All five tasks are unpinned and have 4096-byte stacks. Each waits for the startup event before beginning its work.

At priority 3, encoder polling can catch short transitions and PIR polling can respond promptly to motion. `SensorTask` and `AlarmTask` use priority 2 because sensing follows a two-second cadence and alarm evaluation only has work when a sample arrives. `DisplayTask` uses priority 1 because an OLED redraw can tolerate a short delay while input, sampling, and alarm evaluation run.

Giving the display and alarm their own tasks lets the encoder request a redraw between samples and lets temperature checks continue while the OLED sleeps. The sensor task can keep its sampling schedule without handling page navigation or writing to the OLED.

## Inter-Task Communication

### Queue Communication

`initRtosObjects()` creates both queues before task startup. Each holds one message. `SensorTask` publishes to both with `xQueueOverwrite()`, which copies the new message into the queue without waiting for space and replaces any unread message.

| Queue | Message | Producer | Consumer and purpose | Read behavior |
|---|---|---|---|---|
| `monitor.displaySamples` | `SensorData` contains temperature, humidity, light percentage, and the `dhtValid` and `lightValid` flags. | `SensorTask` | `DisplayTask` reads the latest measurements for the selected OLED page. | After a notification, the active display calls `xQueuePeek(..., 0)`. It reads without blocking or removing the message, so a page change can reuse the same sample. |
| `monitor.alarmSamples` | `TemperatureSample` contains temperature and a validity flag. | `SensorTask` | `AlarmTask` evaluates the temperature and controls the buzzer. | `xQueueReceive(..., portMAX_DELAY)` waits when the queue is empty and removes the message when received. |

The queues give each consumer a consistent copy of its message without reading variables that the sensor task may be updating. Separate queues let the alarm consume temperature independently of OLED redraws. Each consumer gets the latest available sample, and older samples can be replaced when a consumer falls behind.

### Mutex Protection

The normal firmware creates two FreeRTOS mutexes. For both, `xSemaphoreTake(..., portMAX_DELAY)` waits if another task owns the mutex, and `xSemaphoreGive()` releases it. A task that is waiting for ownership leaves CPU time available for other work.

- **`monitor.stateMutex`** protects the selected page in `monitor.mode`. `InputTask` holds it while reading and changing the page, and `DisplayTask` holds it while copying the page. This prevents an unsynchronized read while the encoder updates the selection. The display releases the mutex before rendering over I²C, so encoder navigation does not have to wait for the OLED transfer to finish.
- **`monitor.serialMutex`** serializes calls to `logMessage()` from all five tasks and the startup code. The helper holds the mutex across `vprintf()` so one application log call can finish before another starts. This avoids overlapping writes through the helper. EX-03 bypassed this mutex and showed no visible corruption in the recorded run.

### Event Groups

`initRtosObjects()` creates one event group, `monitor.events`. Its bits represent current conditions that multiple tasks can check independently.

| Bit | Meaning | Set and clear behavior | Readers or waiters |
|---|---|---|---|
| `EVENT_STARTED` | Hardware and task setup is complete. | `app_main()` sets it after creating all five tasks. It stays set. | All five tasks wait for it via `waitForStartup()`, which leaves the bit set. |
| `EVENT_ACTIVE` | Navigation and OLED display are enabled. | `app_main()` sets the initial state. `MotionTask` sets it on detected motion and clears it when the inactivity timeout is reached. | `MotionTask` reads the current state for transition decisions. `InputTask` checks it before accepting turns, and `DisplayTask` checks it to decide whether to render or turn off the OLED. |
| `EVENT_MOTION` | The latest PIR check detected motion. | `MotionTask` sets it when the PIR is high and clears it when the PIR returns low. | `MotionTask` checks the previous level to detect changes. `DisplayTask` uses it on the Motion page. |
| `EVENT_ALARM` | The buzzer has been commanded to sound. | `AlarmTask` sets it when the buzzer starts and clears it when the buzzer stops. | The current firmware has no reader or waiter for this bit. |

### Task Notifications

`SensorTask` calls `xTaskNotifyGive()` after publishing a sample. `InputTask` calls it after changing pages, and `MotionTask` calls it when the sampled PIR level or activity state changes. All three notify `DisplayTask`, which waits in `ulTaskNotifyTake(pdTRUE, portMAX_DELAY)`. Pending notifications can be handled together in one display update.

Event bits hold conditions, and a notification tells the display to check for work. The measurement values themselves travel through queues. This lets a page change or motion event update the OLED between sensor samples.

```mermaid
flowchart LR
    S["SensorTask"] -->|overwrite| DQ["displaySamples queue"]
    DQ -->|peek| D["DisplayTask"]
    S -->|overwrite| AQ["alarmSamples queue"]
    AQ -->|receive| A["AlarmTask"]

    I["InputTask"] -.->|write selected page| SM["stateMutex"]
    SM -.->|protects page read| D
    M["MotionTask"] -.->|set or clear ACTIVE and MOTION| E["events group"]
    A -.->|set or clear ALARM| E
    E -.->|read ACTIVE and MOTION| D
    E -.->|read ACTIVE| I
    E -.->|read current state and PIR status| M

    S -.->|notify after sample| D
    I -.->|notify after page change| D
    M -.->|notify after motion or state change| D

    S & I & M & D & A -.-> L["serialMutex in logMessage"]
```

*FreeRTOS task communication. Solid arrows show sample transfer through queues. Dotted arrows show protected access, event-bit operations, and display notifications. All five tasks also wait for the STARTED bit before entering their main loops.*

## State Machine

```mermaid
stateDiagram-v2
    [*] --> ACTIVE: Startup
    ACTIVE --> INACTIVE: PIR low and at least 15 s since the last high reading or startup
    INACTIVE --> ACTIVE: PIR detects motion
```

*Activity state machine. The PIR controls when the OLED and page navigation are available. Sensor sampling and alarm evaluation continue in both states.*

The system starts in **ACTIVE** when `app_main()` releases the five tasks. In this state, `DisplayTask` renders the selected OLED page when notified, and `InputTask` accepts encoder turns for navigation. In **INACTIVE**, `DisplayTask` turns off the OLED and `InputTask` stops applying encoder turns to the page selection. The ESP32 continues running its tasks, including sensor sampling and alarm evaluation.

`MotionTask` starts its inactivity timer when it is released at startup. On each PIR poll, a high reading updates the last-motion tick. While the PIR stays low, the task measures elapsed time from that tick, or from startup if there has been no motion. The next poll that finds the PIR low and at least 15 seconds elapsed changes ACTIVE to INACTIVE. A high reading while INACTIVE returns the system to ACTIVE. Encoder turns do not reset the timer.

`MotionTask` applies the decision from `nextSystemState()` by updating the event group and notifying `DisplayTask`. On reactivation, the display refreshes the selected page from the latest available data before turning the OLED back on. [State diagram source](docs/images/state-machine.mmd)

## Repository Structure

```text
bca152-freertos-multisensor/
├── CMakeLists.txt
├── platformio.ini
├── diagram.json
├── wokwi.toml
├── README.md
├── include/
│   ├── alarm.h            
│   ├── display.h          
│   ├── input.h            
│   ├── motion.h           
│   ├── rtos_objects.h    
│   ├── sensors.h          
│   └── system_state.h    
├── src/
│   ├── CMakeLists.txt
│   ├── main.cpp
│   ├── sensors.cpp
│   ├── display.cpp
│   ├── input.cpp
│   ├── motion.cpp
│   ├── alarm.cpp
│   ├── system_state.cpp
│   └── rtos_objects.cpp
├── drivers/
│   ├── dht22/
│   └── ssd1306/
├── test/test_monitor/
│   └── test_main.cpp
├── tools/
│   └── Prepare-WokwiFault.ps1
└── docs/
    └── images/
```

`src/` holds startup, peripheral tasks, and application decisions. `rtos_objects.cpp` defines the shared FreeRTOS objects. The application interfaces live in `include/`, and the DHT22 and SSD1306 C drivers live in `drivers/`. Native tests in `test/test_monitor/` exercise the production decision functions. `docs/` holds verification records, diagram sources, and the laboratory report. The root `diagram.json` defines the Wokwi circuit, and `wokwi.toml` points to the firmware.

## Getting Started

Install Git and Visual Studio Code. Install the **PlatformIO IDE** extension in VS Code and add the **Wokwi Simulator** extension for the simulation. To run native tests, also install a host C/C++ toolchain with `gcc` and `g++` available on your PATH.

Clone the repository and open the project folder in VS Code.

```sh
git clone https://github.com/karleYius/bca152-freertos-multisensor.git
cd bca152-freertos-multisensor
code .
```

If the `code` command is unavailable, use **File → Open Folder** and select the folder containing `platformio.ini`. Run the PlatformIO commands below from that folder in the PlatformIO terminal. The first build resolves and downloads the ESP32 platform, framework, and toolchain packages configured by the project.

## Building the Project

```sh
pio run -e esp32dev
```

`esp32dev` is the default environment, so `pio run` selects it as well. It uses the `esp32dev` board with Espressif32 6.12.0 and ESP-IDF 5.5.0. The firmware calls native ESP-IDF and FreeRTOS APIs. The separate `native` environment runs host tests.

A successful firmware build ends with PlatformIO reporting `SUCCESS` for `esp32dev`. The application BIN and ELF are generated at `.pio/build/esp32dev/firmware.bin` and `.pio/build/esp32dev/firmware.elf`.

## Running the Wokwi Simulation

1. Open the project folder in VS Code and run `pio run -e esp32dev`. Check that the BIN and ELF match the paths in `wokwi.toml`.
2. Open the Command Palette and select **Wokwi: Start Simulator**. View the simulator serial output in its terminal. The project uses 115200 baud. [Wokwi PlatformIO guide](https://docs.wokwi.com/vscode/platformio)
3. Select the DHT22 and adjust temperature and humidity. Select the photoresistor and adjust the simulated light level. Allow a two-second sampling interval after each change and check the corresponding OLED pages.
4. Turn the KY-040 one step at a time to cycle through Temperature, Humidity, Light, and Motion. If the OLED is off, select the PIR and click **Simulate Motion** to wake it. To exercise inactivity, let the PIR return low and wait for at least 15 seconds to elapse since the last high reading. Then trigger motion again. [Wokwi PIR reference](https://docs.wokwi.com/parts/wokwi-pir-motion-sensor)
5. Set the DHT22 to 31 °C or 17 °C and check that the buzzer sounds after the next valid sample. Set it back to 24 °C and check that the sound stops. The valid normal range includes both 18 °C and 30 °C.

Wokwi supplies simulated inputs. The light page shows a relative ADC percentage, and simulated timing and audio can differ from physical hardware. See the [functional verification matrix](docs/functional-verification.md) for the default firmware checks still awaiting individual evidence.

<img width="1284" height="999" alt="image" src="https://github.com/user-attachments/assets/a9457066-fdbf-4cee-825f-077ca2c979bd" />


## Unit Testing

```sh
pio test -e native
```

The PlatformIO `native` environment builds the production decision functions and runs them on the host with Unity. The latest verified run passed all **17 tests**.

| Function | Cases | Checks |
|---|---:|---|
| `evaluateTemperature()`, `evaluateMeasurement()` | 8 | Below, within, and above the alarm range, both inclusive limits, and valid versus invalid readings. |
| `nextDisplayMode()`, `previousDisplayMode()` | 4 | Forward and reverse page selection, with wraparound in both directions. |
| `nextSystemState()` | 5 | Just before and at the timeout, remaining inactive without motion, waking on motion, and motion taking precedence at the timeout. |

These tests make boundary behavior repeatable without peripherals. GPIO timing, task scheduling, and actual OLED and buzzer output require runtime checks. [Unit test evidence](docs/unit-testing.md)

## Static Code Analysis

```sh
pio check -e esp32dev
pio check -e esp32dev --skip-packages
```

PlatformIO runs Cppcheck to flag suspicious code for review without executing the firmware. The recorded runs used Cppcheck 2.11, with project filters covering `src/`, `include/`, and `drivers/`. Run the first command for the standard check and the second to reproduce the package-excluded check.

| Recorded run | Result |
|---|---|
| Standard check | Exited with code 1. The verbose diagnostic identified a parse failure in Xtensa GCC's `bits/c++config.h`. |
| Package-excluded check | Exited with code 0. Reported 14 low-severity `unusedFunction` findings and zero medium- or high-severity findings. Both relocated drivers were included. |

Each finding was reviewed against an application call site or a FreeRTOS task registration. The review required no firmware changes or suppressions. The package-excluded run has limited header coverage, and the standard parser failure remains unresolved. [Static analysis findings](docs/static-analysis.md)

## Functional Verification

These manual checks are for the default firmware in Wokwi. The 17 passing native tests cover decision logic. Student observations from isolated fault variants are recorded below, and individual default-firmware observations are still pending. [Functional test matrix](docs/functional-verification.md)

| Test ID | Test scenario | Expected behavior | Result |
|---|---|---|---|
| FT-01 | Set the DHT22 to 26 °C | Temperature page shows 26.0 °C. | Passed |
| FT-02 | Set DHT22 humidity to 65% | Humidity page shows 65.0%. | Passed |
| FT-03 | Change the simulated illumination | Light page shows a different ADC percentage. | Passed |
| FT-04 | Turn clockwise from Temperature | OLED shows Humidity. | Passed |
| FT-05 | Turn counterclockwise from Humidity | OLED shows Temperature. | Passed |
| FT-06 | Set the temperature to 31 °C | Buzzer sounds and serial output reports a high-temperature alarm. | Passed |
| FT-07 | Return to 24 °C while the alarm sounds | Buzzer stops and serial output reports normal temperature. | Passed |
| FT-08 | Trigger the PIR on the Motion page | OLED reports motion and the system is ACTIVE. | Passed |
| FT-09 | Let 15 seconds elapse since the last PIR high reading | System enters INACTIVE and turns off the OLED. | Passed |
| FT-10 | Trigger the PIR while INACTIVE | System returns to ACTIVE and the OLED shows the selected page with current data. | Passed |


The default-firmware checks still need individual observations tied to the firmware BIN, along with the supplemental regression checks and both simulator captures. [Verification checklist](docs/verification-checklist.md)

### Fault Experiments

Each experiment ran in an isolated Wokwi project with one temporary build flag. The default `esp32dev` configuration has none of these flags, and the root Wokwi configuration points to the normal BIN and ELF. Returning to the root project restores the normal delay, priority, and logging mutex.

| Experiment | Modification | Actual observation | Engineering explanation |
|---|---|---|---|
| EX-01 — Remove blocking | `LAB_FAULT_INPUT_NO_BLOCK` skips the 10 ms delay in `InputTask`. | Initial sensor, encoder, and OLED sleep and wake checks worked. The task watchdog later named `IDLE1` while `InputTask` ran on CPU 1. The simulator subsequently became unresponsive. | A frequently runnable higher-priority task can deny CPU time to idle work on the same core. The watchdog excerpt is consistent with starvation. |
| EX-02 — Increase priority | `LAB_FAULT_INPUT_HIGH_PRIORITY` raises `InputTask` from priority 3 to 23 and retains the delay. | Sensor, encoder, and OLED sleep and wake checks worked. The reviewed run showed normal serial responsiveness and no watchdog warning or unexpected reset. | A high-priority task can preempt more work when ready. Its retained delay lets lower-priority tasks run between polls. |
| EX-03 — Remove serial mutex | `LAB_FAULT_NO_SERIAL_MUTEX` bypasses `monitor.serialMutex` around `vprintf()`. | Sensor, encoder, OLED sleep and wake, and alarm checks worked. The student reported no visible serial interleaving or corruption. | Lower-level output may serialize individual calls. The application mutex still gives each call exclusive access to the logging helper under concurrent use. |

The runtime results are based on student observations, including the EX-01 watchdog excerpt and the student's review of the EX-02 recording. [Fault experiment record](docs/fault-experiments.md)

## Engineering Decisions

- **Task boundaries and priorities.** Native ESP-IDF FreeRTOS APIs let the five tasks wait independently. Encoder and motion polling get priority over display rendering, while the alarm waits for a temperature sample.
- **Data and signals.** Single-slot queues keep memory use fixed and give the display and alarm the latest available reading. A slow consumer may skip older samples. Mutexes protect page selection and application logging, and the display releases the page mutex before I²C work. Event bits hold system conditions, while notifications let page changes and motion request a redraw between samples.
- **Inactivity and testable logic.** The ACTIVE/INACTIVE state machine controls display availability while sampling and alarm evaluation continue. Separating the navigation, alarm, and transition rules from peripheral code lets the native Unity tests check the same decisions used on the ESP32.
- **Build and simulation workflow.** PlatformIO selects the ESP-IDF firmware or host-test environment. Wokwi lets developers vary sensor inputs and observe task interactions before testing a physical circuit.

## Limitations

- Verification is primarily Wokwi-based. Physical sensor accuracy, electrical behavior, timing, and power consumption still need measurement. Inactivity turns off the OLED while the ESP32 continues running its tasks.
- Light readings are percentages of the ADC range without lux calibration. The temperature alarm uses fixed thresholds of 18 °C and 30 °C.
- The encoder button is wired and unused. Polling and debounce can miss fast turns, and DHT22 pulse decoding is sensitive to scheduling and electrical conditions.
- Default-firmware manual evidence and both simulator captures are pending. Full Cppcheck coverage remains limited by the Xtensa header parse failure.

## Future Improvements

- Test a physical ESP32 circuit over longer runs, measure response times and current draw, and compare the results with Wokwi.
- Calibrate the light sensor against a reference meter and check DHT22 readings against a reference instrument.
- Evaluate interrupt-driven encoder input for fast turns and use the push button to configure alarm thresholds.
- Measure the trade-off between reduced sampling during inactivity and alarm response time. Add timestamped logging to support longer reliability tests.

## References and Acknowledgments

Developed for the BCA152 Microcontrollers Laboratory Activity No. 1 at Mindanao State University – Iligan Institute of Technology. The project uses the Unity test framework through PlatformIO and includes C drivers for the DHT22 and SSD1306. [Laboratory report](docs/laboratory-report.pdf) · [DHT22 driver](drivers/dht22/dht22.c) · [SSD1306 driver](drivers/ssd1306/ssd1306.c)

- ESP32 peripheral APIs and task programming. [ESP-IDF Programming Guide](https://docs.espressif.com/projects/esp-idf/en/v5.5/esp32/) · [FreeRTOS documentation](https://www.freertos.org/Documentation/02-Kernel/07-Books-and-manual/01-RTOS_book)
- Project setup, build environments, and testing. [PlatformIO documentation](https://docs.piolabs.com/)
- Simulator setup and peripheral models. [Wokwi PlatformIO guide](https://docs.wokwi.com/vscode/platformio) · [DHT22](https://docs.wokwi.com/parts/wokwi-dht22) · [SSD1306](https://docs.wokwi.com/parts/board-ssd1306) · [Piezo buzzer](https://docs.wokwi.com/parts/wokwi-buzzer)
