#pragma once

#include <stdint.h>

enum class SystemState { ACTIVE, INACTIVE };

SystemState nextSystemState(SystemState current, bool motion,
                            uint32_t elapsed, uint32_t timeout);
