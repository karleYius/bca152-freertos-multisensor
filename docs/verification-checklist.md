# Wokwi verification checklist

Open the default project in Wokwi, enable audio and use the 115200-baud serial monitor. Record the firmware BIN hash and attach evidence to the [functional matrix](functional-verification.md). Allow one 2-second acquisition interval after each sensor change and trigger PIR as needed to keep the screen active.

1. Set 26 °C and 65% humidity. Verify both pages and change the illumination to verify the Light page. Check the percent glyph and set −5 °C to check the minus glyph (FT-01–03, RG-06).
2. From Temperature, turn one detent clockwise to Humidity and one counterclockwise back. Verify both wrap directions and compare rapid turns with accepted encoder messages (FT-04–05, RG-02, RG-04).
3. Try 31, 24, 17, 18 and 30 °C in that order. Expect audible tones at 31 and 17 °C and silence at the normal values (FT-06–07, RG-01).
4. Trigger PIR on the Motion page. Let it go low, wait 15 simulated seconds and confirm sleep. While asleep, check that 31 → 24 °C sounds and clears the alarm. Remain inactive for 30 seconds, turn the encoder, set 28 °C and allow an acquisition. Trigger PIR again and confirm the previous page and current readings return (FT-08–10, RG-03, RG-07).
5. All three mandatory experiments have [recorded observations](fault-experiments.md). Transfer any available EX-01 watchdog capture, EX-02 recording and EX-03 serial capture from external storage. For RG-05, verify `UNAVAILABLE` and silence. Return to the default project and record FT-04, FT-07 and FT-10 if separate default-image evidence is still needed.
6. Capture the seven-part circuit and a running OLED screen, and preserve encoder, alarm, inactivity and wake evidence. Build, unit-test and Cppcheck outputs are in the submission ZIP. Add your identification and actual captures to the report before defense and submission.
