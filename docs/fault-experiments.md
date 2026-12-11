# Controlled FreeRTOS fault experiments

Runtime observations are pending. Collect a baseline serial trace and encoder/PIR response in the normal Wokwi project. To prepare a variant from the current checkout, run the helper from the repository root. It prints a separate simulator folder and verifies that the BIN embeds the ELF hash. Open the printed folder in a separate VS Code window and start Wokwi there.

```powershell
.\tools\Prepare-WokwiFault.ps1 -Scenario EX-01
```

Use EX-02, EX-03 or RG-05 as the scenario for the other runs. Repeat the same baseline stimulus and record serial and response. Stop promptly if the simulated watchdog loops.

| Experiment | Build flag and source | Expected effect | Actual observation |
|---|---|---|---|
| EX-01 | `LAB_FAULT_INPUT_NO_BLOCK`, excludes `vTaskDelay(POLL)` in input.cpp | Input remains Ready/Running when no other call blocks. Lower-priority work sharing a core can be delayed. The second core and incidental blocking may limit the effect. | PENDING |
| EX-02 | `LAB_FAULT_INPUT_HIGH_PRIORITY`, sets InputTask priority to `configMAX_PRIORITIES - 2` in main.cpp | Input wins more scheduling decisions when Ready. Its one-tick delay keeps opportunities for other tasks. | PENDING |
| EX-03 | `LAB_FAULT_NO_SERIAL_MUTEX`, skips the application logging mutex in `src/rtos_objects.cpp` | Rotate and trigger PIR during acquisition and alarm transitions. The library may still serialize individual printf calls, so interleaving may be absent. | PENDING |

RG-05 uses `LAB_FAULT_DHT_INVALID`. The helper restores the incoming process environment and places variant outputs outside the normal project. Close each variant window, return to the default project and repeat FT-04, FT-07 and FT-10. Record the default BIN hash and observations. Existing local variant results and paths are recorded in the submission audit. Fault macros are opt-in and absent from the default build.

## Build evidence

The retained EX-01–03 builds each exited 0 and their BIN/ELF hashes match. They predate the driver relocation. The task behaviors under test were preserved by the later layout refactors.

| Variant | BIN SHA-256 prefix | Verified in ELF | Runtime |
|---|---|---|---|
| EX-01 | `3814be68a191` | InputTask lacks the default `vTaskDelay` call. | PENDING |
| EX-02 | `2be8887ca082` | Startup passes priority 23 to InputTask. | PENDING |
| EX-03 | `9d99b75325b7` | `logMessage` omits the semaphore take and give. | PENDING |

These checks verify the intended compiled variants. They do not measure scheduling effects, watchdog behavior or serial interleaving.
