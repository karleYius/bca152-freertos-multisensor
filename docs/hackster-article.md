# Real-Time Room Monitoring with ESP32 and FreeRTOS

## Project Overview

This BCA152 laboratory project monitors temperature, humidity, light and occupancy using a simulated ESP32 DevKitC V4. It shows four selectable pages on a small OLED and signals out-of-range temperatures with a piezo.

## Motivation

Reading a sensor, navigating a screen and responding to an alarm require different timing. This monitor provides a concrete example of coordinating those activities with native FreeRTOS.

## Features

Bidirectional page navigation, periodic measurements, automatic display sleep and PIR wake, and a temperature alarm that continues monitoring during inactivity.

## Components

ESP32 DevKitC V4, DHT22, photoresistor module, KY-040 encoder, PIR, SSD1306 and piezo buzzer.

## Circuit

DHT22 uses GPIO 4, the LDR uses GPIO 34, and the OLED uses GPIO 21 and 22 at address 0x3C. Encoder CLK/DT/SW use 18/19/23. PIR uses 27. The piezo positive connects to GPIO 25 and its negative to ground. See the repository's `diagram.json`. Insert the actual simulator circuit capture after verification.

## System Architecture

The ESP32 samples the sensors, uses a framebuffer to render pages over I²C and drives the piezo using LEDC. The repository includes the system, states and task communication diagrams.

## FreeRTOS Architecture

Input and motion run at priority 3, sensor and alarm at priority 2, and display at priority 1. Two one-slot queues carry independent latest-value copies. A direct notification signals display work. Event-group bits carry startup, occupancy, motion and alarm state. Two mutexes protect the display mode and serialized application diagnostic calls.

## How It Works

SensorTask acquires data every two seconds using a fixed wake reference. A rotation changes the selected page and wakes the display immediately. PIR high resets the inactivity clock. After 15 seconds without motion, the screen turns off while sensing and the audible alarm continue. AlarmTask plays a 2 kHz tone below 18 °C or above 30 °C when the measurement is valid.

## Testing and Verification

Use `pio run -e esp32dev`, `pio test -e native` and `pio check -e esp32dev --skip-packages`. The firmware built and all 17 native cases passed. Cppcheck passed at reduced scope with 14 low-severity reports contradicted by entry points or application call sites. Individual simulator and fault observations remain pending.

## Build and run

Open this repository in VS Code with PlatformIO and Wokwi installed. Build with `pio run -e esp32dev`, then run **Wokwi: Start Simulator**. The repository's `wokwi.toml` points to the generated firmware pair, and `diagram.json` defines the wiring. Use a 115200-baud serial monitor.

## Demonstration

Start the Wokwi simulator after building the firmware. Cycle the OLED pages, set DHT22 to 31 °C, restore it to 24 °C, let the OLED sleep, and trigger PIR to wake it. Insert a recorded demonstration or actual screenshots before publishing.

## Challenges Encountered

A 5 ms polling delay became zero ticks under the project's 100 Hz configuration. A multi-entry sensor FIFO could preserve stale readings while the display slept. Display notifications and independent overwrite mailboxes make wake-up rendering responsive to the newest available data.

## Lessons Learned

Task priority helps only when work becomes Ready. Blocking intervals, FIFO policy and ownership of shared peripheral state matter as much as the numeric priorities.

## Limitations

The LDR output is a raw-scaled percentage. Physical timing, calibration and electrical margins require further verification.

## Future Improvements

Measure real encoder and sensor timing, characterize light readings, and compare polling with interrupt-driven input.

## GitHub Repository

[bca152-freertos-multisensor](https://github.com/karleYius/bca152-freertos-multisensor)

## References

[ESP-IDF](https://docs.espressif.com/projects/esp-idf/en/v5.5/esp32/) · [FreeRTOS](https://www.freertos.org/Documentation) · [Wokwi PlatformIO setup](https://docs.wokwi.com/vscode/platformio)

## Publication checklist

1. Capture the entire seven-part circuit and one OLED screen showing a measured value.
2. Record a short clip showing an alarm tone, silence after returning to normal, OLED sleep and PIR wake.
3. Copy the draft to Hackster, attach the genuine captures and confirm the GitHub link.
4. Review and publish from the student account. If the course requires the collaborator, use the project's collaborator controls to invite Prof. Paul Rodolf P. Castor at `paulrodolf.castor@g.msuiit.edu.ph`.
