#include "motion.h"
#include "rtos_objects.h"
#include "system_state.h"

void motionTask(void *)
{
    waitForStartup();
    TickType_t lastMotion = xTaskGetTickCount();
    for (;;) {
        const EventBits_t bits = xEventGroupGetBits(monitor.events);
        const bool active = (bits & EVENT_ACTIVE) != 0;
        const bool previousMotion = (bits & EVENT_MOTION) != 0;
        const TickType_t now = xTaskGetTickCount();
        const bool motion = gpio_get_level(PIR_PIN) == 1;
        if (motion) {
            lastMotion = now;
        }
        const bool nextActive = nextSystemState(
            active ? SystemState::ACTIVE : SystemState::INACTIVE,
            motion, now - lastMotion, pdMS_TO_TICKS(15000)) == SystemState::ACTIVE;
        if (motion != previousMotion || nextActive != active) {
            if (motion) {
                xEventGroupSetBits(monitor.events, EVENT_MOTION | EVENT_ACTIVE);
            } else {
                xEventGroupClearBits(monitor.events, EVENT_MOTION |
                                    (nextActive ? 0 : EVENT_ACTIVE));
            }
            xTaskNotifyGive(monitor.display);
            logMessage("State: %s | Motion: %s\n",
                       nextActive ? "ACTIVE" : "INACTIVE", motion ? "YES" : "NO");
        }
        vTaskDelay(pdMS_TO_TICKS(100));
    }
}
