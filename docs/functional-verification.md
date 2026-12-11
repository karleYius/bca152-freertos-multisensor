# Wokwi functional verification

The user reports that three main hardware/simulator checks worked. Test IDs, the firmware hash, and individual observations were unavailable. All rows therefore remain PENDING. No direct Wokwi interaction or audio capture was available during submission preparation. Follow the [consolidated checklist](verification-checklist.md).

Build `pio run -e esp32dev` and open the simulation using `diagram.json` and `wokwi.toml`. Verify the serial monitor is at 115200 baud. Start each scenario from a known page and temperature, trigger motion to keep the OLED awake when needed, and allow one 2 s acquisition interval after sensor changes. Use one detent at a time for direction tests. Record the commit, stimulus, serial lines, screenshot or audio evidence and observed result.

| ID | Stimulus | Expected behavior | Actual | Status | Evidence |
|---|---|---|---|---|---|
| FT-01 | Temperature page, set DHT22 to 26 °C | Shows 26.0 C | Pending | PENDING | OLED capture |
| FT-02 | Humidity page, set 65% | Shows 65.0 % | Pending | PENDING | OLED capture |
| FT-03 | Light page, vary illumination | ADC percentage changes | Pending | PENDING | Before/after capture |
| FT-04 | Temperature page, one clockwise detent | Humidity page updates promptly | Pending | PENDING | OLED and serial |
| FT-05 | Humidity page, one counterclockwise detent | Temperature page updates promptly | Pending | PENDING | OLED and serial |
| FT-06 | Set 31 °C | Piezo sounds and serial reports high alarm | Pending | PENDING | Audio and serial |
| FT-07 | While alarming, set 24 °C | Piezo stops and serial reports normal | Pending | PENDING | Audio and serial |
| FT-08 | Trigger PIR with Motion page open | Motion detected, state ACTIVE | Pending | PENDING | OLED and serial |
| FT-09 | Let PIR go low and wait 15 s since last high | OLED turns off and serial shows INACTIVE | Pending | PENDING | Serial and timing |
| FT-10 | Trigger PIR while INACTIVE | OLED wakes with current page and latest available data | Pending | PENDING | OLED and serial |
| RG-01 | Set 17 °C, then 18 °C, then 30 °C | Alarm sounds only at 17 °C | Pending | PENDING | Audio and serial |
| RG-02 | Start on Motion, rotate clockwise, then reverse | Temperature, then Motion | Pending | PENDING | OLED video |
| RG-03 | Leave inactive 30 s, rotate, change readings several times, trigger PIR | No inactive page changes, no false wake detent, newest acquired values appear | Pending | PENDING | OLED and serial |
| RG-04 | Rotate quickly in both directions while active | No crash, final page agrees with accepted debounced events | Pending | PENDING | OLED and serial |
| RG-05 | Build with `-DLAB_FAULT_DHT_INVALID` using the fault procedure | Temperature/humidity unavailable, sensor error logged and piezo silent | Pending | PENDING | OLED and audio |
| RG-06 | Show humidity/light, then set −5 °C on temperature page | Percent and minus glyphs render | Pending | PENDING | OLED capture |
| RG-07 | Set 31 °C with OLED asleep, then set 24 °C | Alarm sounds and clears while display stays asleep | Pending | PENDING | Audio and serial |

Save the full circuit and one finished-system capture using the filenames in [the figure index](images/README.md).

## Fault runtime evidence

These observations were made on isolated fault images. The default FT and RG rows above retain their individual statuses.

| Check | Actual observation | Status | Evidence |
|---|---|---|---|
| EX-01 initial sensor updates | Readings initially updated correctly. | PASS | Student observation |
| EX-01 initial encoder | Navigation initially worked. | PASS | Student observation |
| EX-01 sleep and wake | OLED inactivity sleep and PIR wake worked. | PASS | Student observation |
| EX-01 extended execution | Task watchdog named IDLE1 on CPU 1, with InputTask running there. The simulator later became unresponsive. | FAULT SUCCESSFULLY DEMONSTRATED | [Student serial excerpt](fault-experiments.md#ex-01-runtime-evidence). Original logs and screenshots unavailable for inspection. |
| EX-02 sensor, encoder, sleep and wake | Sensor updates, encoder navigation, OLED sleep and PIR wake all worked. | PASS | [Student-confirmed recording review](fault-experiments.md#ex-02-runtime-evidence) |
| EX-02 serial and stability | Serial responsiveness was normal. No noticeable functional difference, watchdog warning or unexpected reset was observed. The student corrected the earlier watchdog report. | FUNCTIONAL CHECKS PASSED — NO WATCHDOG OBSERVED DURING RECORDED TEST | [Student-confirmed recording review](fault-experiments.md#ex-02-runtime-evidence). Recording unavailable for independent inspection. |
| EX-03 application checks | Sensor updates, encoder navigation, OLED sleep and PIR wake, and temperature alarm worked. | PASS | [Student observations](fault-experiments.md#ex-03-runtime-evidence) |
| EX-03 serial and stability | Serial output was normal and showed no visible corruption. No watchdog warning, unexpected reset or difference from normal firmware was reported. | NO VISIBLE SERIAL CORRUPTION UNDER TESTED CONDITIONS | [Student observations](fault-experiments.md#ex-03-runtime-evidence). Raw logs and captures unavailable for independent inspection. |
