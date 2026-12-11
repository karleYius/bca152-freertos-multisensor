# Development progress

## Submission checkpoint

- Firmware baseline `ceddbca` matches the cached remote ref. The isolated default build, 17 native tests and reduced-scope Cppcheck passed during submission preparation.
- Wokwi test IDs and experiment observations remain pending. The submission checklist collects the remaining runtime, capture and publication steps.
- The report is a review draft with pending evidence. The original laboratory document was unavailable.

## Historical notes

- Baseline `271a78f` on `main` matches cached `origin/main`. Encoder polling is 10 ms with a 100 Hz tick. Existing user-reported simulation applies to the baseline.
- Historical audit reviewed. Lab DOCX was absent. The pasted rubric supplies the reference requirements.
- Pre-existing untracked VS Code settings and historical audit artifacts are kept locally.
- Split startup, hardware tasks and host-testable decisions. Added independent latest-value queues, display notifications, validity gating, native LEDC alarm, and GPIO25 piezo wiring.
- Native PlatformIO tests passed 17 of 17. Standard Cppcheck failed and the package-excluded run passed. Wokwi observations and audio remain pending.
- In-place clean encountered Windows file access errors under the generated OneDrive build tree. A fresh temporary build directory was used for the recovery attempt.
- Public README, diagrams, Wokwi matrix, fault procedures, traceability, defense guide and article draft are available under the repository root and `docs/`.
