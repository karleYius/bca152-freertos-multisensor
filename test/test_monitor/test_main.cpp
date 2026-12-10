#include <unity.h>
#include "alarm.h"
#include "input.h"
#include "system_state.h"

void setUp() {}
void tearDown() {}

static void alarmBelow() { TEST_ASSERT_TRUE(evaluateTemperature(17.9f) == AlarmState::LOW_TEMPERATURE); }
static void alarmAtLow() { TEST_ASSERT_TRUE(evaluateTemperature(18) == AlarmState::NORMAL); }
static void alarmNormal() { TEST_ASSERT_TRUE(evaluateTemperature(24) == AlarmState::NORMAL); }
static void alarmAtHigh() { TEST_ASSERT_TRUE(evaluateTemperature(30) == AlarmState::NORMAL); }
static void alarmAbove() { TEST_ASSERT_TRUE(evaluateTemperature(30.1f) == AlarmState::HIGH_TEMPERATURE); }
static void invalidStartup() { TEST_ASSERT_TRUE(evaluateMeasurement(false, 0) == AlarmState::NORMAL); }
static void invalidAfterHigh() { TEST_ASSERT_TRUE(evaluateMeasurement(false, 34) == AlarmState::NORMAL); }
static void validMeasurement() { TEST_ASSERT_TRUE(evaluateMeasurement(true, 34) == AlarmState::HIGH_TEMPERATURE); }

static void forward() { TEST_ASSERT_TRUE(nextDisplayMode(DisplayMode::TEMPERATURE) == DisplayMode::HUMIDITY); }
static void reverse() { TEST_ASSERT_TRUE(previousDisplayMode(DisplayMode::LIGHT) == DisplayMode::HUMIDITY); }
static void forwardWrap() { TEST_ASSERT_TRUE(nextDisplayMode(DisplayMode::MOTION) == DisplayMode::TEMPERATURE); }
static void reverseWrap() { TEST_ASSERT_TRUE(previousDisplayMode(DisplayMode::TEMPERATURE) == DisplayMode::MOTION); }

static void activeBeforeTimeout()
{
    TEST_ASSERT_TRUE(nextSystemState(SystemState::ACTIVE, false, 1499, 1500) == SystemState::ACTIVE);
}
static void activeAtTimeout()
{
    TEST_ASSERT_TRUE(nextSystemState(SystemState::ACTIVE, false, 1500, 1500) == SystemState::INACTIVE);
}
static void inactiveWithoutMotion()
{
    TEST_ASSERT_TRUE(nextSystemState(SystemState::INACTIVE, false, 2000, 1500) == SystemState::INACTIVE);
}
static void inactiveWithMotion()
{
    TEST_ASSERT_TRUE(nextSystemState(SystemState::INACTIVE, true, 2000, 1500) == SystemState::ACTIVE);
}
static void motionTakesPrecedence()
{
    TEST_ASSERT_TRUE(nextSystemState(SystemState::ACTIVE, true, 1500, 1500) == SystemState::ACTIVE);
}

int main()
{
    UNITY_BEGIN();
    RUN_TEST(alarmBelow);
    RUN_TEST(alarmAtLow);
    RUN_TEST(alarmNormal);
    RUN_TEST(alarmAtHigh);
    RUN_TEST(alarmAbove);
    RUN_TEST(forward);
    RUN_TEST(reverse);
    RUN_TEST(forwardWrap);
    RUN_TEST(reverseWrap);
    RUN_TEST(activeBeforeTimeout);
    RUN_TEST(activeAtTimeout);
    RUN_TEST(inactiveWithoutMotion);
    RUN_TEST(inactiveWithMotion);
    RUN_TEST(invalidStartup);
    RUN_TEST(invalidAfterHigh);
    RUN_TEST(validMeasurement);
    RUN_TEST(motionTakesPrecedence);
    return UNITY_END();
}
