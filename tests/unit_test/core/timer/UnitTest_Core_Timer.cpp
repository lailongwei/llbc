// The MIT License (MIT)
//
// Copyright (c) 2013 lailongwei<lailongwei@126.com>
//
// Permission is hereby granted, free of charge, to any person obtaining a copy of
// this software and associated documentation files (the "Software"), to deal in
// the Software without restriction, including without limitation the rights to
// use, copy, modify, merge, publish, distribute, sublicense, and/or sell copies of
// the Software, and to permit persons to whom the Software is furnished to do so,
// subject to the following conditions:
//
// The above copyright notice and this permission notice shall be included in all
// copies or substantial portions of the Software.
//
// THE SOFTWARE IS PROVIDED "AS IS", WITHOUT WARRANTY OF ANY KIND, EXPRESS OR
// IMPLIED, INCLUDING BUT NOT LIMITED TO THE WARRANTIES OF MERCHANTABILITY, FITNESS
// FOR A PARTICULAR PURPOSE AND NONINFRINGEMENT. IN NO EVENT SHALL THE AUTHORS OR
// COPYRIGHT HOLDERS BE LIABLE FOR ANY CLAIM, DAMAGES OR OTHER LIABILITY, WHETHER
// IN AN ACTION OF CONTRACT, TORT OR OTHERWISE, ARISING FROM, OUT OF OR IN
// CONNECTION WITH THE SOFTWARE OR THE USE OR OTHER DEALINGS IN THE SOFTWARE.

#include <llbc.h>
using namespace llbc;

#include <limits>
#include <gtest/gtest.h>

// @coverage-target: llbc/src/core/timer/Timer.cpp
// @coverage-target: llbc/src/core/timer/TimerScheduler.cpp

TEST(TimerTest, PreservesFirstAndRepeatPeriods)
{
    LLBC_TimerScheduler scheduler;
    LLBC_Timer timer(nullptr, nullptr, &scheduler);
    for (const auto micros : {1, 500, 999, 1000, 1500})
    {
        const auto span = LLBC_TimeSpan::FromMicros(micros);
        ASSERT_EQ(LLBC_OK, timer.Schedule(span));
        EXPECT_EQ(span, timer.GetFirstPeriod());
        EXPECT_EQ(span, timer.GetPeriod());
    }

    // A positive sub-millisecond interval must not select the default period.
    ASSERT_EQ(LLBC_OK, timer.Schedule(LLBC_TimeSpan::oneSec, LLBC_TimeSpan::oneMicrosec));
    EXPECT_EQ(LLBC_TimeSpan::oneMicrosec, timer.GetPeriod());
}

TEST(TimerTest, DoesNotRoundDownToThePreviousMinute)
{
    LLBC_TimerScheduler scheduler;
    LLBC_Timer timer(nullptr, nullptr, &scheduler);
    const auto offset = LLBC_TimeSpan::FromSeconds(30, 123, 456);
    ASSERT_EQ(LLBC_OK, timer.Schedule(LLBC_TimeSpan::oneMin - offset, LLBC_TimeSpan::oneMin));
    EXPECT_EQ(LLBC_TimeSpan::oneMin, offset + timer.GetFirstPeriod());
    EXPECT_EQ(LLBC_TimeSpan::oneMin, timer.GetPeriod());

    const auto minute = LLBC_TimeConst::numOfMicrosPerMinute;
    const auto target = LLBC_Time::FromMicros((LLBC_GetMicroseconds() / minute + 2) * minute);
    ASSERT_EQ(LLBC_OK, timer.Schedule(target, LLBC_TimeSpan::oneMin));
    EXPECT_GE(timer.GetTimeoutTime(), target);
}

TEST(TimerTest, KeepsPeriodicDeadlinesAlignedAfterLateUpdate)
{
    LLBC_TimerScheduler scheduler;
    LLBC_Time firstTimeout;
    LLBC_Timer timer([&firstTimeout](LLBC_Timer *t) {
        firstTimeout = t->GetTimeoutTime();
    }, nullptr, &scheduler);

    const auto delay = LLBC_TimeSpan::FromMicros(500);
    const auto period = LLBC_TimeSpan::FromMicros(1500);
    const auto earliest = LLBC_Time::Now() + delay;
    ASSERT_EQ(LLBC_OK, timer.Schedule(delay, period, 2));
    const auto latest = LLBC_Time::Now() + delay;

    // Check logical deadlines, not how promptly the OS wakes the thread.
    LLBC_Sleep(32);
    const auto beforeUpdate = LLBC_Time::Now();
    scheduler.Update();
    ASSERT_EQ(1u, timer.GetTriggeredCount());
    EXPECT_GE(firstTimeout, earliest);
    EXPECT_LE(firstTimeout, latest);
    EXPECT_GT(timer.GetTimeoutTime(), beforeUpdate);
    EXPECT_EQ(LLBC_TimeSpan::zero, (timer.GetTimeoutTime() - firstTimeout) % period);
}

TEST(TimerTest, KeepsLongTimeoutThresholdInMilliseconds)
{
    LLBC_TimerScheduler scheduler;
    LLBC_Timer timer(nullptr, nullptr, &scheduler);
    const auto threshold = LLBC_TimeSpan::FromMillis(LLBC_CFG_CORE_TIMER_LONG_TIMEOUT_TIME);
    ASSERT_EQ(LLBC_OK, timer.Schedule(threshold + LLBC_TimeSpan::oneMin));
    ASSERT_EQ(LLBC_OK, timer.Cancel());
    EXPECT_EQ(0u, scheduler.GetTimerCount());

    ASSERT_EQ(LLBC_OK, timer.Schedule(threshold / 2));
    ASSERT_EQ(LLBC_OK, timer.Cancel());
    EXPECT_EQ(1u, scheduler.GetTimerCount());
}

TEST(TimerTest, DoesNotWrapLargeDeadlinesIntoThePast)
{
    LLBC_TimerScheduler scheduler;
    LLBC_Timer timer(nullptr, nullptr, &scheduler);
    const auto maxSpan = LLBC_TimeSpan::FromMicros((std::numeric_limits<sint64>::max)());
    ASSERT_EQ(LLBC_OK, timer.Schedule(maxSpan, LLBC_TimeSpan::zero, 1));
    scheduler.Update();
    EXPECT_EQ(0u, timer.GetTriggeredCount());

    ASSERT_EQ(LLBC_OK, timer.Schedule(LLBC_TimeSpan::zero, maxSpan, 2));
    scheduler.Update();
    EXPECT_EQ(1u, timer.GetTriggeredCount());
}
