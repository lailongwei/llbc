// The MIT License (MIT)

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

#include <string>
#include <vector>

#include <gtest/gtest.h>

// Coverage targets exercised by this test (collected by tools/coverage/run_unit_test_coverage.sh):
// @coverage-target: llbc/src/core/timer/Timer.cpp
// @coverage-target: llbc/include/llbc/core/timer/TimerInl.h
// @coverage-target: llbc/src/core/timer/TimerScheduler.cpp

namespace
{

// Tracks how many captured copies are alive, so premature handler destruction is observable.
struct Probe
{
    explicit Probe(int &alive): alive(&alive), payload(64, 'p') { ++*this->alive; }
    Probe(const Probe &other): alive(other.alive), payload(other.payload) { ++*alive; }
    ~Probe() { --*alive; }

    bool IsIntact() const { return payload.size() == 64 && payload[63] == 'p'; }

    int *alive;
    std::string payload;
};

void ExpectAlive(const Probe &probe, const int &alive)
{
    ASSERT_EQ(1, alive);
    EXPECT_TRUE(probe.IsIntact());
}

LLBC_TimeSpan LongTimeout()
{
    return LLBC_TimeSpan::FromMillis(static_cast<sint64>(LLBC_CFG_CORE_TIMER_LONG_TIMEOUT_TIME) * 2);
}

struct Receiver
{
    void OnEvent(LLBC_Timer *) { ++count; }
    void ReplaceSelf(LLBC_Timer *timer)
    {
        ++count;
        timer->SetTimeoutHandler(this, &Receiver::OnEvent);
        timer->SetCancelHandler(this, &Receiver::OnEvent);
    }

    int count = 0;
};

void FreeHandler(LLBC_Timer *timer)
{
    timer->GetTimerData() = timer->GetTimerData().As<int>() + 1;
}

class SubTimer final : public LLBC_Timer
{
public:
    explicit SubTimer(LLBC_TimerScheduler *scheduler): LLBC_Timer(nullptr, nullptr, scheduler) {  }

    void OnTimeout() override
    {
        ++*timeoutCount;
        LLBC_Timer::OnTimeout();
    }

    void OnCancel() override
    {
        ++*cancelCount;
        LLBC_Timer::OnCancel();
    }

    int *timeoutCount = nullptr;
    int *cancelCount = nullptr;
};

} // namespace

TEST(TimerHandlerTest, KeepsTimeoutHandlerAliveAfterSelfDeletion)
{
    LLBC_TimerScheduler scheduler;
    int alive = 0;
    int fired = 0;
    auto *timer = new LLBC_Timer(nullptr, nullptr, &scheduler);
    timer->SetTimeoutHandler([probe = Probe(alive), &alive, &fired](LLBC_Timer *t) {
        delete t;
        ExpectAlive(probe, alive);
        ++fired;
    });

    ASSERT_EQ(LLBC_OK, timer->Schedule(LLBC_TimeSpan::zero, LLBC_TimeSpan::oneSec));
    scheduler.Update();

    EXPECT_EQ(1, fired);
    EXPECT_EQ(0, alive);
    EXPECT_EQ(0u, scheduler.GetTimerCount());
}

TEST(TimerHandlerTest, KeepsCancelHandlerAliveAfterSelfDeletion)
{
    for (const auto &delay : {LLBC_TimeSpan::oneSec, LongTimeout()})
    {
        LLBC_TimerScheduler scheduler;
        int alive = 0;
        int cancelled = 0;
        auto *timer = new LLBC_Timer(nullptr, nullptr, &scheduler);
        timer->SetCancelHandler([probe = Probe(alive), &alive, &cancelled](LLBC_Timer *t) {
            delete t;
            ExpectAlive(probe, alive);
            ++cancelled;
        });

        ASSERT_EQ(LLBC_OK, timer->Schedule(delay));
        EXPECT_EQ(LLBC_OK, timer->Cancel());

        EXPECT_EQ(1, cancelled);
        EXPECT_EQ(0, alive);
    }
}

TEST(TimerHandlerTest, ReplacesTimeoutHandlerInsideItself)
{
    LLBC_TimerScheduler scheduler;
    int alive = 0;
    int oldCount = 0;
    int newCount = 0;
    LLBC_Timer timer(nullptr, nullptr, &scheduler);
    timer.SetTimeoutHandler([probe = Probe(alive), &alive, &oldCount, &newCount](LLBC_Timer *t) {
        ++oldCount;
        t->SetTimeoutHandler([&newCount](LLBC_Timer *) { ++newCount; });
        ExpectAlive(probe, alive);
    });

    ASSERT_EQ(LLBC_OK, timer.Schedule(LLBC_TimeSpan::zero, LLBC_TimeSpan::zero, 3));
    scheduler.Update();

    EXPECT_EQ(1, oldCount);
    EXPECT_EQ(2, newCount);
    EXPECT_EQ(0, alive);
}

TEST(TimerHandlerTest, ClearsTimeoutHandlerInsideItself)
{
    LLBC_TimerScheduler scheduler;
    int alive = 0;
    int count = 0;
    LLBC_Timer timer(nullptr, nullptr, &scheduler);
    timer.SetTimeoutHandler([probe = Probe(alive), &alive, &count](LLBC_Timer *t) {
        ++count;
        t->SetTimeoutHandler(nullptr);
        EXPECT_FALSE(t->GetTimeoutHandler());
        ExpectAlive(probe, alive);
    });

    ASSERT_EQ(LLBC_OK, timer.Schedule(LLBC_TimeSpan::zero, LLBC_TimeSpan::zero, 2));
    scheduler.Update();

    EXPECT_EQ(1, count);
    EXPECT_EQ(0, alive);
    EXPECT_FALSE(timer.GetTimeoutHandler());
}

TEST(TimerHandlerTest, ReplacesAndClearsCancelHandlerInsideItself)
{
    LLBC_TimerScheduler scheduler;
    int alive = 0;
    int nextAlive = 0;
    std::vector<int> order;
    LLBC_Timer timer(nullptr, nullptr, &scheduler);
    timer.SetCancelHandler([probe = Probe(alive), &alive, &nextAlive, &order](LLBC_Timer *t) {
        order.push_back(1);
        t->SetCancelHandler([next = Probe(nextAlive), &nextAlive, &order](LLBC_Timer *t2) {
            order.push_back(2);
            t2->SetCancelHandler(nullptr);
            ExpectAlive(next, nextAlive);
        });
        ExpectAlive(probe, alive);
    });

    for (int i = 0; i < 3; ++i)
    {
        ASSERT_EQ(LLBC_OK, timer.Schedule(LLBC_TimeSpan::oneSec));
        ASSERT_EQ(LLBC_OK, timer.Cancel());
        EXPECT_EQ(0, alive);
    }

    EXPECT_EQ((std::vector<int>{1, 2}), order);
    EXPECT_EQ(0, nextAlive);
    EXPECT_FALSE(timer.GetCancelHandler());
}

TEST(TimerHandlerTest, CrossReplacesHandlers)
{
    LLBC_TimerScheduler scheduler;
    std::vector<std::string> order;
    int alive = 0;
    LLBC_Timer timer(nullptr, nullptr, &scheduler);
    timer.SetTimeoutHandler([probe = Probe(alive), &alive, &order](LLBC_Timer *t) {
        order.push_back("timeout1");
        t->SetCancelHandler([&order](LLBC_Timer *c) {
            order.push_back("cancel2");
            c->SetTimeoutHandler([&order](LLBC_Timer *) { order.push_back("timeout2"); });
        });
        EXPECT_EQ(LLBC_OK, t->Schedule(LLBC_TimeSpan::zero, LLBC_TimeSpan::zero, 1));
        ExpectAlive(probe, alive);
    });
    timer.SetCancelHandler([&order](LLBC_Timer *) { order.push_back("cancel1"); });

    ASSERT_EQ(LLBC_OK, timer.Schedule(LLBC_TimeSpan::zero, LLBC_TimeSpan::zero, 1));
    scheduler.Update();
    scheduler.Update();

    EXPECT_EQ((std::vector<std::string>{"timeout1", "cancel2", "timeout2"}), order);
    EXPECT_EQ(0, alive);
    EXPECT_FALSE(timer.IsScheduled());
}

TEST(TimerHandlerTest, KeepsNestedHandlersAlive)
{
    LLBC_TimerScheduler scheduler;
    auto *timer = new LLBC_Timer(nullptr, nullptr, &scheduler);
    int timeoutAlive = 0;
    int cancelAlive = 0;
    int finished = 0;
    timer->SetCancelHandler([probe = Probe(cancelAlive), &cancelAlive, &finished](LLBC_Timer *t) {
        t->SetTimeoutHandler(nullptr);
        t->SetCancelHandler(nullptr);
        delete t;
        ExpectAlive(probe, cancelAlive);
        ++finished;
    });
    timer->SetTimeoutHandler([probe = Probe(timeoutAlive), &timeoutAlive, &cancelAlive, &finished](LLBC_Timer *t) {
        EXPECT_EQ(LLBC_OK, t->Cancel());
        EXPECT_EQ(0, cancelAlive);
        ExpectAlive(probe, timeoutAlive);
        ++finished;
    });

    ASSERT_EQ(LLBC_OK, timer->Schedule(LLBC_TimeSpan::zero, LLBC_TimeSpan::oneSec));
    scheduler.Update();

    EXPECT_EQ(2, finished);
    EXPECT_EQ(0, timeoutAlive);
    EXPECT_EQ(0, cancelAlive);
    EXPECT_EQ(0u, scheduler.GetTimerCount());
}

TEST(TimerHandlerTest, SupportsReentrantDirectInvocation)
{
    int alive = 0;
    int depth = 0;
    LLBC_Timer timer;
    timer.SetTimeoutHandler([probe = Probe(alive), &alive, &depth](LLBC_Timer *t) {
        if (++depth == 1)
        {
            t->OnTimeout();
            t->SetTimeoutHandler(nullptr);
        }
        ExpectAlive(probe, alive);
    });

    timer.OnTimeout();
    EXPECT_EQ(2, depth);
    EXPECT_EQ(0, alive);
}

TEST(TimerHandlerTest, ReleasesEveryReplacedHandler)
{
    int alive = 0;
    LLBC_Timer timer;
    timer.SetTimeoutHandler([probe = Probe(alive), &alive](LLBC_Timer *t) {
        for (int i = 0; i < 10; ++i)
        {
            t->SetTimeoutHandler([next = Probe(alive)](LLBC_Timer *) { (void)next; });
            EXPECT_EQ(2, alive);
        }
        t->SetTimeoutHandler(t->GetTimeoutHandler());
        EXPECT_EQ(2, alive);
        EXPECT_TRUE(probe.IsIntact());
    });

    timer.OnTimeout();
    EXPECT_EQ(1, alive);
    timer.SetTimeoutHandler(timer.GetTimeoutHandler());
    EXPECT_EQ(1, alive);
    timer.SetTimeoutHandler(nullptr);
    EXPECT_EQ(0, alive);
}

TEST(TimerHandlerTest, PreservesMutableLambdaState)
{
    LLBC_TimerScheduler scheduler;
    std::vector<int> seen;
    LLBC_Timer timer(nullptr, nullptr, &scheduler);
    timer.SetTimeoutHandler([n = 0, &seen](LLBC_Timer *) mutable { seen.push_back(++n); });
    timer.SetCancelHandler([n = 10, &seen](LLBC_Timer *) mutable { seen.push_back(++n); });

    ASSERT_EQ(LLBC_OK, timer.Schedule(LLBC_TimeSpan::zero, LLBC_TimeSpan::zero, 3));
    scheduler.Update();
    timer.OnCancel();
    timer.OnCancel();

    EXPECT_EQ((std::vector<int>{1, 2, 3, 11, 12}), seen);
}

TEST(TimerHandlerTest, SupportsFunctionAndMemberHandlers)
{
    Receiver receiver;
    LLBC_Timer timer;
    timer.GetTimerData() = 0;
    timer.SetTimeoutHandler(&FreeHandler);
    timer.SetCancelHandler(&FreeHandler);
    timer.OnTimeout();
    timer.OnCancel();
    EXPECT_EQ(2, timer.GetTimerData().As<int>());

    timer.SetTimeoutHandler(&receiver, &Receiver::ReplaceSelf);
    timer.OnTimeout();
    timer.OnTimeout();
    timer.OnCancel();
    EXPECT_EQ(3, receiver.count);
}

TEST(TimerHandlerTest, KeepsReplacementScheduledFromLongTimeoutCancel)
{
    LLBC_TimerScheduler scheduler;
    int fired = 0;
    LLBC_Timer timer(nullptr, nullptr, &scheduler);
    timer.SetTimeoutHandler([&fired](LLBC_Timer *) { ++fired; });
    timer.SetCancelHandler([](LLBC_Timer *t) {
        t->SetCancelHandler(nullptr);
        EXPECT_EQ(LLBC_OK, t->Schedule(LLBC_TimeSpan::zero, LLBC_TimeSpan::zero, 1));
    });

    ASSERT_EQ(LLBC_OK, timer.Schedule(LongTimeout()));
    ASSERT_EQ(LLBC_OK, timer.Cancel());
    ASSERT_TRUE(timer.IsScheduled());
    EXPECT_EQ(1u, scheduler.GetTimerCount());

    scheduler.Update();
    EXPECT_EQ(1, fired);
    EXPECT_FALSE(timer.IsScheduled());
    EXPECT_EQ(0u, scheduler.GetTimerCount());
}

TEST(TimerHandlerTest, RejectsRescheduleDuringDestruction)
{
    LLBC_TimerScheduler scheduler;
    int ret = LLBC_OK;
    int err = LLBC_ERROR_SUCCESS;
    {
        LLBC_Timer timer(nullptr, nullptr, &scheduler);
        timer.SetCancelHandler([&ret, &err](LLBC_Timer *t) {
            ret = t->Schedule(LLBC_TimeSpan::zero);
            err = LLBC_GetLastError();
        });
        ASSERT_EQ(LLBC_OK, timer.Schedule(LLBC_TimeSpan::zero));
    }

    EXPECT_EQ(LLBC_FAILED, ret);
    EXPECT_EQ(LLBC_ERROR_ILLEGAL, err);
    scheduler.Update();
    EXPECT_EQ(0u, scheduler.GetTimerCount());
}

TEST(TimerHandlerTest, StopsRescheduleWhenCancelHandlerDeletesTimer)
{
    for (const auto &delay : {LLBC_TimeSpan::zero, LongTimeout()})
    {
        LLBC_TimerScheduler scheduler;
        auto *timer = new LLBC_Timer(nullptr, [](LLBC_Timer *t) { delete t; }, &scheduler);
        ASSERT_EQ(LLBC_OK, timer->Schedule(delay));

        EXPECT_EQ(LLBC_FAILED, timer->Schedule(LLBC_TimeSpan::zero));
        EXPECT_EQ(LLBC_ERROR_ILLEGAL, LLBC_GetLastError());
        scheduler.Update();
        EXPECT_EQ(0u, scheduler.GetTimerCount());
    }
}

TEST(TimerHandlerTest, DropsNestedRegistrationCreatedDuringReschedule)
{
    LLBC_TimerScheduler scheduler;
    int fired = 0;
    auto *timer = new LLBC_Timer([&fired](LLBC_Timer *) { ++fired; }, nullptr, &scheduler);
    timer->SetCancelHandler([](LLBC_Timer *t) {
        t->SetCancelHandler(nullptr);
        EXPECT_EQ(LLBC_OK, t->Schedule(LLBC_TimeSpan::zero, LLBC_TimeSpan::zero, 1));
    });
    ASSERT_EQ(LLBC_OK, timer->Schedule(LLBC_TimeSpan::oneSec));
    ASSERT_EQ(LLBC_OK, timer->Schedule(LLBC_TimeSpan::oneSec));
    EXPECT_EQ(LLBC_TimeSpan::oneSec, timer->GetFirstPeriod());

    delete timer;
    scheduler.Update();
    EXPECT_EQ(0, fired);
}

TEST(TimerHandlerTest, HandlesSelfDeletionDuringCancelAll)
{
    LLBC_TimerScheduler scheduler;
    int alive = 0;
    int cancelled = 0;
    for (int i = 0; i < 8; ++i)
    {
        auto *timer = new LLBC_Timer(nullptr, nullptr, &scheduler);
        timer->SetCancelHandler([probe = Probe(alive), &cancelled](LLBC_Timer *t) {
            delete t;
            EXPECT_TRUE(probe.IsIntact());
            ++cancelled;
        });
        ASSERT_EQ(LLBC_OK, timer->Schedule(i % 2 ? LongTimeout() : LLBC_TimeSpan::zero));
    }

    scheduler.CancelAll();
    EXPECT_EQ(8, cancelled);
    EXPECT_EQ(0, alive);
    scheduler.Update();
    EXPECT_EQ(4u, scheduler.GetTimerCount());
}

TEST(TimerHandlerTest, HandlesSelfDeletionDuringSchedulerDestruction)
{
    int alive = 0;
    int cancelled = 0;
    {
        LLBC_TimerScheduler scheduler;
        auto *timer = new LLBC_Timer(nullptr, nullptr, &scheduler);
        timer->SetCancelHandler([probe = Probe(alive), &alive, &cancelled](LLBC_Timer *t) {
            delete t;
            ExpectAlive(probe, alive);
            ++cancelled;
        });
        ASSERT_EQ(LLBC_OK, timer->Schedule(LLBC_TimeSpan::oneSec));
    }

    EXPECT_EQ(1, cancelled);
    EXPECT_EQ(0, alive);
}

TEST(TimerHandlerTest, ReleasesHandlerWhenCallbackThrows)
{
    int alive = 0;
    auto *timer = new LLBC_Timer;
    timer->SetTimeoutHandler([probe = Probe(alive), &alive](LLBC_Timer *t) {
        delete t;
        ExpectAlive(probe, alive);
        throw 1;
    });

    EXPECT_THROW(timer->OnTimeout(), int);
    EXPECT_EQ(0, alive);
}

TEST(TimerHandlerTest, SupportsSubclassForwardingToBaseHandlers)
{
    LLBC_TimerScheduler scheduler;
    int timeoutCount = 0;
    int cancelCount = 0;
    int alive = 0;
    auto *timer = new SubTimer(&scheduler);
    timer->timeoutCount = &timeoutCount;
    timer->cancelCount = &cancelCount;
    timer->SetTimeoutHandler([probe = Probe(alive), &alive](LLBC_Timer *t) {
        EXPECT_EQ(LLBC_OK, t->Cancel());
        delete t;
        ExpectAlive(probe, alive);
    });

    ASSERT_EQ(LLBC_OK, timer->Schedule(LLBC_TimeSpan::zero, LLBC_TimeSpan::oneSec));
    scheduler.Update();

    EXPECT_EQ(1, timeoutCount);
    EXPECT_EQ(1, cancelCount);
    EXPECT_EQ(0, alive);
    EXPECT_EQ(0u, scheduler.GetTimerCount());
}
