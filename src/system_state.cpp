#include "system_state.h"

SystemState nextSystemState(SystemState current, bool motion,
                            uint32_t elapsed, uint32_t timeout)
{
    if (motion) {
        return SystemState::ACTIVE;
    }
    if (current == SystemState::ACTIVE && elapsed >= timeout) {
        return SystemState::INACTIVE;
    }
    return current;
}
