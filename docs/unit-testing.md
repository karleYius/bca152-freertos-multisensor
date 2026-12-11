# Native unit testing

`pio test -e native` used PlatformIO Native and Unity against the same decision functions in `src/alarm.cpp`, `src/input.cpp` and `src/system_state.cpp` linked on ESP32. The final run exited 0 with **17 passed and 0 failed**.

| Test | Requirement | Expected | Actual |
|---|---|---|---|
| alarmBelow | FR-07 | 17.9 °C low | PASS |
| alarmAtLow | FR-07 | 18 °C normal | PASS |
| alarmNormal | FR-07 | 24 °C normal | PASS |
| alarmAtHigh | FR-07 | 30 °C normal | PASS |
| alarmAbove | FR-07 | 30.1 °C high | PASS |
| forward | FR-06 | Temperature → Humidity | PASS |
| reverse | FR-06 | Light → Humidity | PASS |
| forwardWrap | FR-06 | Motion → Temperature | PASS |
| reverseWrap | FR-06 | Temperature → Motion | PASS |
| activeBeforeTimeout | FR-08/09 | ACTIVE at 1499 of 1500 ticks | PASS |
| activeAtTimeout | FR-08/09 | INACTIVE at 1500 ticks | PASS |
| inactiveWithoutMotion | FR-09 | Stays INACTIVE | PASS |
| inactiveWithMotion | FR-10 | Becomes ACTIVE | PASS |
| invalidStartup | FR-07 | Invalid 0 °C inhibits alarm | PASS |
| invalidAfterHigh | FR-07 | Invalid 34 °C inhibits alarm | PASS |
| validMeasurement | FR-07 | Valid 34 °C triggers high alarm | PASS |
| motionTakesPrecedence | FR-08/10 | PIR high keeps ACTIVE at timeout | PASS |

The suite validates return values. Pin transitions, sensor timing, OLED transfers, task timing and audible output are covered by the pending simulator procedures.
