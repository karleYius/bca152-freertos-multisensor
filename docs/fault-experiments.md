# Controlled FreeRTOS fault experiments

EX-01 and EX-02 have student-confirmed runtime observations. EX-03 remains pending. Collect a baseline serial trace and encoder/PIR response in the normal Wokwi project before testing a variant. The repository helper prints a separate simulator folder and verifies that the BIN embeds the ELF hash. Open that folder in a separate VS Code window and start Wokwi there.

```powershell
.\tools\Prepare-WokwiFault.ps1 -Scenario EX-01
```

Use EX-02, EX-03 or RG-05 as the scenario for the other runs. Repeat the same baseline stimulus and record serial and response. Stop promptly if the simulated watchdog loops.

| Experiment | Build flag and source | Expected effect | Actual observation |
|---|---|---|---|
| EX-01 | `LAB_FAULT_INPUT_NO_BLOCK`, excludes `vTaskDelay(POLL)` in input.cpp | Input remains Ready/Running when no other call blocks. Lower-priority work sharing a core can be delayed. | **FAULT SUCCESSFULLY DEMONSTRATED**. Initial sensor updates, encoder navigation, OLED sleep and PIR wake passed. Extended operation triggered the task watchdog and the simulator later became unresponsive. |
| EX-02 | `LAB_FAULT_INPUT_HIGH_PRIORITY` raises InputTask from 3 to 23 in `src/main.cpp`. | InputTask can preempt lower-priority work when ready. Its 10 ms delay gives other tasks time to run. | **FUNCTIONAL CHECKS PASSED — NO WATCHDOG OBSERVED DURING RECORDED TEST**. Sensor updates, encoder navigation, OLED sleep and PIR wake passed. Serial responsiveness was normal. No reset or noticeable functional difference was reported. |
| EX-03 | `LAB_FAULT_NO_SERIAL_MUTEX`, skips the application logging mutex in `src/rtos_objects.cpp` | Rotate and trigger PIR during acquisition and alarm transitions. The library may still serialize individual printf calls, so interleaving may be absent. | PENDING |

RG-05 uses `LAB_FAULT_DHT_INVALID`. The helper restores the incoming process environment and places variant outputs outside the normal project. Close each variant window, return to the default project and repeat FT-04, FT-07 and FT-10. Record the default BIN hash and observations. Existing local variant results and paths are recorded in the submission audit. Fault macros are opt-in and absent from the default build.

## EX-01 runtime evidence

The student reported these Wokwi watchdog lines:

```text
task_wdt: - IDLE1 (CPU 1)
task_wdt: CPU 0: IDLE0
task_wdt: CPU 1: InputTask
```

Removing the 10 ms delay kept InputTask runnable for extended periods. The watchdog output is consistent with InputTask starving IDLE1 on CPU 1. No CPU utilization was measured. The student supplied observations and the excerpt above. Original screenshots and full serial logs were unavailable for inspection.

## EX-02 runtime evidence

The student corrected the initial watchdog report after reviewing the EX-02 recording. The reviewed run showed no watchdog warning or unexpected reset. This observation applies to the recorded test. The higher priority changes which ready task runs first, while the retained 10 ms delay lets lower-priority tasks run during each blocked interval. No CPU utilization or scheduling latency was measured. The recording was not available for independent inspection.

## Build evidence

The retained EX-01–03 builds each exited 0 and their BIN/ELF hashes match. They predate the driver relocation. The task behaviors under test were preserved by the later layout refactors.

| Variant | BIN SHA-256 prefix | Verified in ELF | Runtime |
|---|---|---|---|
| EX-01 | `c168cac28d04` | The separate current-layout build omits InputTask's default `vTaskDelay` call. | FAULT SUCCESSFULLY DEMONSTRATED |
| EX-02 | `0f00d8df78cb` | Current-layout build starts InputTask at priority 23 and retains the delay. | FUNCTIONAL CHECKS PASSED — NO WATCHDOG OBSERVED DURING RECORDED TEST |
| EX-03 | `9d99b75325b7` | `logMessage` omits the semaphore take and give. | PENDING |

The binary checks verify the intended compiled variants. The EX-01 and EX-02 runtime results come from the student's Wokwi runs.
