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

#pragma once

#include "llbc/core/time/Time.h"
#include "llbc/core/utils/Util_Delegate.h"

__LLBC_NS_BEGIN

struct LLBC_TimerData;
class LLBC_TimerScheduler;

class LLBC_Variant;

__LLBC_NS_END

__LLBC_NS_BEGIN

/**
 * \brief The timer encapsulation.
 */
class LLBC_EXPORT LLBC_Timer
{
public:
    /**
     * Default constructor.
     */
    LLBC_Timer(): LLBC_Timer(nullptr, nullptr, nullptr) {  }

    /**
     * Construct from delegate(s) and scheduler.
     * @param[in] timeoutDeleg - the timeout handler delegate.
     * @param[in] cancelDeleg  - the cancel handler delegate(optional).
     * @param[in] scheduler    - timer scheduler, if set to nullptr, it means use default scheduler, 
     *                           otherwise use you specific timer scheduler.
     * Note:
     *          The default scheduler is means:
     *              In entry thread, use LLBC library Startup() API create's timer scheduler.
     *              In llbc service logic thread, use Service's timer scheduler.
     *              In other non-llbc library style thread, scheduler is nullptr.
     */
    explicit LLBC_Timer(const LLBC_Delegate<void(LLBC_Timer *)> &timeoutDeleg,
                        const LLBC_Delegate<void(LLBC_Timer *)> &cancelDeleg = nullptr,
                        LLBC_TimerScheduler *scheduler = nullptr);
    virtual ~LLBC_Timer();

public:
    /**
     * Get timer Id.
     * @return LLBC_TimerId - timer Id.
     */
    LLBC_TimerId GetTimerId() const;

    /**
     * Get timer first period.
     * @return LLBC_TimeSpan - timer first period.
     */
    LLBC_TimeSpan GetFirstPeriod() const;

    /**
     * Get timer period.
     * @return LLBC_TimeSpan - timer period.
     */
    LLBC_TimeSpan GetPeriod() const;

    /**
     * Get total trigger count, if timer unscheduled, return LLBC_INFINITE.
     * @return size_t - max trigger count.
     */
    size_t GetTotalTriggerCount() const;

    /**
     * Get triggered count, if timer unscheduled, return 0.
     * @return size_t - has been trigger count.
     */
    size_t GetTriggeredCount() const;

public:
    /**
     * Get timeout handler.
     * @return LLBC_Delegate<void(LLBC_Timer *)> & - timeout handler.
     */
    const LLBC_Delegate<void(LLBC_Timer *)> &GetTimeoutHandler() const;

    /**
     * Set timeout handler.
     * @param[in] timeoutDeleg - the timeout delegate.
     */
    void SetTimeoutHandler(const LLBC_Delegate<void(LLBC_Timer *)> &timeoutDeleg);

    /**
     * @brief Set timeout handler(obj method).
     * @param obj    - the object.
     * @param method - the object method.
     */
    template <typename ObjType>
    void SetTimeoutHandler(ObjType *obj, void (ObjType::*method)(LLBC_Timer *));

    /**
     * Get cancel handler.
     * @return LLBC_Delegate<void(LLBC_Timer *)> & - cancel handler.
     */
     const LLBC_Delegate<void(LLBC_Timer *)> &GetCancelHandler() const;

    /**
     * Set cancel handler.
     * @param[in] cancelDeleg - the cancel delegate.
     */
    void SetCancelHandler(const LLBC_Delegate<void(LLBC_Timer *)> &cancelDeleg);

    /**
     * @brief Set cancel handler(obj method).
     * @param obj    - the object.
     * @param method - the object method.
     */
    template <typename ObjType>
    void SetCancelHandler(ObjType *obj, void (ObjType::*method)(LLBC_Timer *));

public:
    /**
     * Get timer data.
     * @return [const] LLBC_Variant & - the timer data.
     */
    LLBC_Variant &GetTimerData();
    const LLBC_Variant &GetTimerData() const;

    /**
     * Get timeout time(only available in timeout processing).
     * @return LLBC_Time - timeout time.
     */
    LLBC_Time GetTimeoutTime() const;

public:
    /**
     * Timeout event handler.
     */
     virtual void OnTimeout();

    /**
     * Timer cancel event handler.
     */
     virtual void OnCancel();

public:
    /**
     * Schedule timer.
     * @param[in] firstTime    - first timeout time, must be >= LLBC_Time::Now().
     * @param[in] period       - period time, if is zero, will use firstTime - LLBC_Time::Now().
     * @param[in] triggerCount - trigger count, default is LLBC_INFINITE, if triggerCount is 0, will normalize to 1.
     * @return int - return 0 if success, otherwise return -1.
     */
    virtual int Schedule(const LLBC_Time &firstTime,
                         const LLBC_TimeSpan &period = LLBC_TimeSpan::zero,
                         size_t triggerCount = LLBC_INFINITE);

    /**
     * Schedule timer.
     * @param[in] firstPeriod  - first period time, the minimum period value depends on the scheduling precision of
     *                           LLBC_TimerScheduler::Update().
     * @param[in] period       - period time, if is zero, will use firstPeriod.
     * @param[in] triggerCount - trigger count, default is LLBC_INFINITE, if triggerCount is 0, will normalize to 1.
     * @return int - return 0 if success, otherwise return -1.
     */
    virtual int Schedule(const LLBC_TimeSpan &firstPeriod,
                         const LLBC_TimeSpan &period = LLBC_TimeSpan::zero,
                         size_t triggerCount = LLBC_INFINITE);

    /**
     * Cancel this timer.
     * @return int - return 0 if succeed, otherwise return -1.
     */
    virtual int Cancel();

    /**
     * Check timer scheduled or not(this function not set last error).
     * @return bool - return true if is scheduling, otherwise return false.
     */
    bool IsScheduled() const;

    /**
     * Check timer is timeout handling or not(this function not set last error).
     * @return bool - return true if is timeout handling, otherwise return false.
     */
    bool IsHandlingTimeout() const;

    /**
     * Check timer is cancel handling or not(this function not set last error).
     * @return bool - return true if is cancel handling, otherwise return false.
     */
    bool IsHandlingCancel() const;

public:
    /**
     * Get timer string representation.
     * @return LLBC_String - the timer string representation.
     */
    virtual LLBC_String ToString() const;

private:
    /**
     * Friend class: LLBC_TimerScheduler.
     */
    friend class LLBC_TimerScheduler;

private:
    LLBC_DISABLE_ASSIGNMENT(LLBC_Timer);

private:
    typedef LLBC_Delegate<void(LLBC_Timer *)> _Deleg;

    /**
     * Ref-counted handler holder, keeps a running handler alive after the timer is deleted or the handler is replaced.
     */
    struct _Handler
    {
        explicit _Handler(const _Deleg &deleg): deleg(deleg), refCount(1) {  }

        void Release() { if (--refCount == 0) delete this; }

        _Deleg deleg;
        uint32 refCount;
    };

    static void _SetHandler(_Handler *&handler, const _Deleg &deleg);
    void _InvokeHandler(_Handler *handler);

    LLBC_TimerScheduler *_scheduler;
    LLBC_TimerData *_timerData;

    LLBC_Variant *_data;
    _Handler *_timeoutDeleg;
    _Handler *_cancelDeleg;

    static const LLBC_Delegate<void(LLBC_Timer *)> _invalidCancelDeleg;
};

__LLBC_NS_END

#include "llbc/core/timer/TimerInl.h"


