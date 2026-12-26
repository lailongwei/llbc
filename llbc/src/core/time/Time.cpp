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


#include "llbc/common/Export.h"

#include "llbc/core/utils/Util_Text.h"

#include "llbc/core/time/TimeSpan.h"
#include "llbc/core/time/Time.h"

#if LLBC_TARGET_PLATFORM_WIN32
#pragma warning(disable:4996)
#endif

__LLBC_NS_BEGIN

const LLBC_Time LLBC_Time::utcBegin;

LLBC_Time LLBC_Time::Now()
{
    return LLBC_Time(LLBC_GetMicroseconds());
}

LLBC_Time LLBC_Time::FromTimeStruct(const tm &timeStruct,
                                    int milliSec,
                                    int microSec)
{
    time_t calendarTimeInSecs = mktime(const_cast<tm *>(&timeStruct));
    return LLBC_Time(calendarTimeInSecs * LLBC_TimeConst::numOfMicrosPerSecond +
                     milliSec * LLBC_TimeConst::numOfMicrosPerMillisecond +
                     microSec);
}

LLBC_Time LLBC_Time::FromTimeParts(int year,
                                   int month,
                                   int day,
                                   int hour,
                                   int minute,
                                   int second,
                                   int milliSec, 
                                   int microSec)
{
    tm timeStruct;
    timeStruct.tm_year = year - 1900;
    timeStruct.tm_mon = month - 1;
    timeStruct.tm_mday = day;
    timeStruct.tm_isdst = 0;

    if (year == 1970 && month == 1 && day == 1)
    {
        int tz = LLBC_GetTimezone();
        int totalSeconds = hour * LLBC_TimeConst::numOfSecondsPerHour +
            minute * LLBC_TimeConst::numOfSecondsPerMinute + second;
        if (tz < 0 && totalSeconds < -tz)
        {
            hour = -tz / LLBC_TimeConst::numOfSecondsPerHour;
            minute = (-tz % LLBC_TimeConst::numOfSecondsPerHour) /
                LLBC_TimeConst::numOfSecondsPerMinute;
            second = -tz % LLBC_TimeConst::numOfSecondsPerMinute;
        }
    }

    timeStruct.tm_hour = hour;
    timeStruct.tm_min = minute;
    timeStruct.tm_sec = second;

    return FromTimeStruct(timeStruct, milliSec, microSec);
}

int LLBC_Time::GetMillisecond() const
{
    sint64 nowLocalMillis = 
        _time / LLBC_TimeConst::numOfMicrosPerMillisecond - 
        LLBC_GetTimezone() * LLBC_TimeConst::numOfMillisPerSecond;
    return static_cast<int>(
        nowLocalMillis % LLBC_TimeConst::numOfMillisPerSecond);
}

int LLBC_Time::GetMicrosecond() const
{
    sint64 nowLocalMicros =
        _time - LLBC_GetTimezone() * LLBC_TimeConst::numOfMicrosPerSecond;
    return static_cast<int>(
        nowLocalMicros % LLBC_TimeConst::numOfMicrosPerMillisecond);
}

LLBC_TimeSpan LLBC_Time::GetOffsetTimeOfHour() const
{
    return LLBC_TimeSpan(
        (_time - (LLBC_GetTimezone() * LLBC_TimeConst::numOfMicrosPerSecond)) %
            LLBC_TimeConst::numOfMicrosPerHour);
}

LLBC_TimeSpan LLBC_Time::GetOffsetTimeOfDay() const
{
    return LLBC_TimeSpan(
        (_time - (LLBC_GetTimezone() * LLBC_TimeConst::numOfMicrosPerSecond)) %
            LLBC_TimeConst::numOfMicrosPerDay);
}

LLBC_TimeSpan LLBC_Time::GetOffsetTimeOfWeek(bool startOnSunday) const
{
    return LLBC_TimeSpan::FromDays(GetDayOfWeek(startOnSunday),
                                   GetHour(),
                                   GetMinute(),
                                   GetSecond(),
                                   GetMillisecond(),
                                   GetMicrosecond());
}

LLBC_TimeSpan LLBC_Time::GetOffsetTimeOfMonth() const
{
    return LLBC_TimeSpan::FromDays(GetDayOfMonth() - 1,
                                   GetHour(),
                                   GetMinute(),
                                   GetSecond(),
                                   GetMillisecond(),
                                   GetMicrosecond());
}

LLBC_String LLBC_Time::Format(const char *format) const
{
    char buf[32];
    strftime(buf, sizeof(buf), format ? format : "%Y-%m-%d %H:%M:%S", &_localTimeStruct);

    return buf;
}

LLBC_String LLBC_Time::FormatAsGmt(const char *format) const
{
    char buf[32];
    tm gmtTimeStruct;
    GetGmtTime(gmtTimeStruct);
    strftime(buf, sizeof(buf), format ? format : "%Y-%m-%d %H:%M:%S", &gmtTimeStruct);

    return buf;
}

LLBC_Time LLBC_Time::AddYears(int years) const
{
    if (years == 0)
        return *this;

    tm newTimeStruct;
    GetLocalTime(newTimeStruct);

    newTimeStruct.tm_year += years;
    bool isLeap = IsLeapYear(GetYear());
    if (isLeap && 
        GetMonth() == 2 && GetDayOfMonth() == 29)
    {
        if (!IsLeapYear(GetYear() + years))
            newTimeStruct.tm_mday -= 1;
    }

    return FromTimeStruct(newTimeStruct, GetMillisecond(), GetMicrosecond());
}

LLBC_Time LLBC_Time::AddMonths(int months) const
{
    LLBC_Time yearAddedTime = AddYears(months / 12);

    months %= 12;
    tm newTimeStruct;
    yearAddedTime.GetLocalTime(newTimeStruct);

    if (months >= 0)
    {
        int remainingMonths = 11 - newTimeStruct.tm_mon;
        if (months > remainingMonths)
        {
            newTimeStruct.tm_year += 1;
            newTimeStruct.tm_mon = months - (12 - newTimeStruct.tm_mon);
        }
        else
        {
            newTimeStruct.tm_mon += months;
        }
    }
    else
    {
        months = -months;
        int elapsedMonths = newTimeStruct.tm_mon + 1;
        if (months >= elapsedMonths)
        {
            newTimeStruct.tm_year -= 1;
            newTimeStruct.tm_mon = 12 - (months - elapsedMonths) - 1;
        }
        else
        {
            newTimeStruct.tm_mon -= months;
        }
    }

    newTimeStruct.tm_mday = MIN(newTimeStruct.tm_mday, 
        GetMonthMaxDays(yearAddedTime.GetYear(), newTimeStruct.tm_mon + 1));

    return FromTimeStruct(newTimeStruct, GetMillisecond(), GetMicrosecond());
}

LLBC_Time LLBC_Time::AddDays(int days) const
{
    return *this + LLBC_TimeSpan(days * LLBC_TimeConst::numOfMicrosPerDay);
}

LLBC_Time LLBC_Time::AddHours(int hours) const
{
    return *this + LLBC_TimeSpan(hours * LLBC_TimeConst::numOfMicrosPerHour);
}

LLBC_Time LLBC_Time::AddMinutes(int minutes) const
{
    return *this + LLBC_TimeSpan(minutes * LLBC_TimeConst::numOfMicrosPerMinute);
}

LLBC_Time LLBC_Time::AddSeconds(int seconds) const
{
    return *this + LLBC_TimeSpan(seconds * LLBC_TimeConst::numOfMicrosPerSecond);
}

LLBC_Time LLBC_Time::AddMillis(int millis) const
{
    return *this + LLBC_TimeSpan(millis * LLBC_TimeConst::numOfMicrosPerMillisecond);
}

LLBC_Time LLBC_Time::AddMicros(int micros) const
{
    return *this + LLBC_TimeSpan(static_cast<sint64>(micros));
}

bool LLBC_Time::IsLeapYear(int year)
{
    return LLBC_IsLeapYear(year);
}

int LLBC_Time::GetMonthMaxDays(int year, int month)
{
    return LLBC_GetMonthMaxDays(year, month);
}

int LLBC_Time::GetMonthSpanDays(int year, int month)
{
    return LLBC_GetMonthSpanDays(year, month);
}

LLBC_TimeSpan LLBC_Time::operator-(const LLBC_Time &time) const
{
    return LLBC_TimeSpan(_time - time._time);
}

LLBC_TimeSpan LLBC_Time::operator+(const LLBC_Time &time) const
{
    return LLBC_TimeSpan(_time - time._time);
}

LLBC_Time LLBC_Time::operator+(const LLBC_TimeSpan &span) const
{
    return LLBC_Time(_time + span.GetTotalMicros());
}

LLBC_Time LLBC_Time::operator-(const LLBC_TimeSpan &span) const
{
    return LLBC_Time(_time - span.GetTotalMicros());
}

LLBC_Time &LLBC_Time::operator=(const LLBC_Time &time)
{
    if (this == &time ||
        *this == time)
        return *this;

    _time = time._time;
    memcpy(&_localTimeStruct, &time._localTimeStruct, sizeof(tm));

    return *this;
}

LLBC_String LLBC_Time::ToString() const
{
    LLBC_String repr;
    return repr.format("%s.%06lld",
                       Format().c_str(),
                       GetMillisecond() *
                           LLBC_TimeConst::numOfMicrosPerMillisecond + GetMicrosecond());
}

bool LLBC_Time::Deserialize(LLBC_Stream &stream)
{
    sint64 timeVal = 0;
    if (!stream.Read(timeVal))
        return false;

    _time = timeVal;
    FillTimeStruct();

    return true;
}

#define __LLBC_INL_TIME_STR_PART_TO_VAL(partStr, partLen, timePartVar) \
    if (UNLIKELY(partLen >= sizeof(numFmtBuf)))                        \
        return utcBegin;                                               \
                                                                       \
    if (LIKELY(partLen > 0))                                           \
    {                                                                  \
        memcpy(numFmtBuf, partStr, partLen);                           \
        numFmtBuf[partLen] = '\0';                                     \
        timePartVar = atoi(numFmtBuf);                                 \
    }                                                                  \

#define __LLBC_INL_TIME_PARSE_SEPARATORS(beg, end, sep) \
    strIt = beg;                                        \
    sepSize = 0;                                        \
    while (strIt != end)                                \
    {                                                   \
        if (*strIt == sep)                              \
        {                                               \
            sepPoses[sepSize++] = strIt;                \
            if (sepSize == 2)                           \
                break;                                  \
        }                                               \
                                                        \
        ++strIt;                                        \
    }                                                   \

LLBC_Time LLBC_Time::FromTimeStr(const char *timeStr,
                                 size_t timeStrLen,
                                 const LLBC_TimeSep &timeSep)
{
    // Time string format:
    // - yy-mm-dd HH:MM:SS[.micro_sec]
    // 
    // eg:
    //                                 yyyy mm dd  HH MM SS micro_sec
    // 03 =>                                             03  000000
    // 02:03 =>                                       02 03  000000
    // 01:02:03 =>                                 01 02 03  000000
    // 08 01:02:03 =>                          08  01 02 03  000000
    // 07-08 01:02:03 =>                    07 08  01 02 03  000000
    // 06-07-08 01:02:03 =>              06 07 08  01 02 03  000000
    // 2006-07-08 01:02:03 =>          2006 07 08  01 02 03  000000
    // 2006-07-08 01:02:03.123456 =>   2006 07 08  01 02 03  123456

    // Argument check.
    if (UNLIKELY(!timeStr || timeStrLen == 0))
        return utcBegin;

    // Temporary workaround for NBSP (no-break space, UTF-8 encoding: 0xC2A0, Unicode code point U+00A0).
    thread_local LLBC_String nbspReplacedStr;
    if (UNLIKELY(strstr(timeStr, u8"\u00A0")))
    {
        nbspReplacedStr.assign(timeStr, timeStrLen);
        nbspReplacedStr.findreplace(u8"\u00A0", " ");

        timeStr = nbspReplacedStr.c_str();
        timeStrLen = nbspReplacedStr.length();
    }

    // Remove leading whitespace characters.
    const char *originTimeStr = timeStr;
    while (*timeStr != '\0')
    {
        if (LIKELY(!LLBC_IsSpace(*timeStr)))
            break;
        ++timeStr;
    }

    if (UNLIKELY(*timeStr == '\0'))
        return utcBegin;
    timeStrLen -= static_cast<size_t>(timeStr - originTimeStr);

    // Remove trailing whitespace characters.
    const char *timeStrEnd = timeStr + timeStrLen - 1;
    while (timeStrEnd != timeStr && LLBC_IsSpace(*timeStrEnd))
        --timeStrEnd;
    ++timeStrEnd;

    // Define time string parse helper variables.
    size_t sepSize;
    const char *strIt;
    const char *sepPoses[2]{nullptr, nullptr};

    // Parse <Date> part.
    char numFmtBuf[12];
    int year = 1970, month = 1, day = 1;
    const char *datePartEnd = timeStr;
    while (++datePartEnd != timeStrEnd)
    {
        LLBC_BreakIf(*datePartEnd == timeSep.datetimeSep ||
                     (timeSep.datetimeSep == ' ' && LLBC_IsSpace(*datePartEnd)));
    }
    if (datePartEnd != timeStrEnd)
    {
        __LLBC_INL_TIME_PARSE_SEPARATORS(timeStr, datePartEnd, timeSep.YMDSep)
        if (sepSize == 2)
        {
            const size_t yearPartLen = static_cast<size_t>(sepPoses[0] - timeStr);
            __LLBC_INL_TIME_STR_PART_TO_VAL(timeStr, yearPartLen, year);

            const size_t monthPartLen = static_cast<size_t>(sepPoses[1] - sepPoses[0] - 1);
            __LLBC_INL_TIME_STR_PART_TO_VAL(sepPoses[0] + 1, monthPartLen, month);

            const size_t dayPartLen = static_cast<size_t>(datePartEnd - sepPoses[1] - 1);
            __LLBC_INL_TIME_STR_PART_TO_VAL(sepPoses[1] + 1, dayPartLen, day);
        }
        else if (sepSize == 1)
        {
            const size_t monthPartLen = static_cast<size_t>(sepPoses[0] - timeStr);
            __LLBC_INL_TIME_STR_PART_TO_VAL(timeStr, monthPartLen, month);

            const size_t dayPartLen = static_cast<size_t>(datePartEnd - sepPoses[0] - 1);
            __LLBC_INL_TIME_STR_PART_TO_VAL(sepPoses[0] + 1, dayPartLen, day);
        }
        else
        {
            const size_t dayPartLen = static_cast<size_t>(datePartEnd - timeStr);
            __LLBC_INL_TIME_STR_PART_TO_VAL(timeStr, dayPartLen, day);
        }
    }

    // Parse <TimeOfDay> part.
    int hour = 0, minute = 0, second = 0, microSec = 0;
    if (datePartEnd != timeStrEnd)
    {
        timeStr = datePartEnd + 1;
        while (*timeStr != '\0')
        {
            if (LIKELY(!LLBC_IsSpace(*timeStr)))
                break;
            ++timeStr;
        }
    }

    __LLBC_INL_TIME_PARSE_SEPARATORS(timeStr, timeStrEnd, timeSep.HMSSep)

    const char *secPart;
    if (sepSize == 2)
    {
        const size_t hourPartLen = static_cast<size_t>(sepPoses[0] - timeStr);
        __LLBC_INL_TIME_STR_PART_TO_VAL(timeStr, hourPartLen, hour);

        const size_t minutePartLen = static_cast<size_t>(sepPoses[1] - sepPoses[0] - 1);
        __LLBC_INL_TIME_STR_PART_TO_VAL( sepPoses[0] + 1, minutePartLen, minute);
        secPart = sepPoses[1] + 1;
    }
    else if (sepSize == 1)
    {
        const size_t minutePartLen = static_cast<size_t>(sepPoses[0] - timeStr);
        __LLBC_INL_TIME_STR_PART_TO_VAL(timeStr, minutePartLen, minute);
        secPart = sepPoses[0] + 1;
    }
    else
    {
        secPart = timeStr;
    }

    const char *microSecSepPos = secPart;
    while (microSecSepPos != timeStrEnd)
    {
        if (*microSecSepPos == timeSep.microSecSep)
            break;
        ++microSecSepPos;
    }

    const char *secPartEnd = microSecSepPos != timeStrEnd ? microSecSepPos : timeStrEnd;
    const size_t secPartLen = static_cast<size_t>(secPartEnd - secPart);
    __LLBC_INL_TIME_STR_PART_TO_VAL(secPart, secPartLen, second);
    if (microSecSepPos != timeStrEnd)
    {
        const size_t microPartLen = static_cast<size_t>(timeStrEnd - microSecSepPos - 1);
        __LLBC_INL_TIME_STR_PART_TO_VAL(microSecSepPos + 1, microPartLen, microSec);
    }

    return FromTimeParts(year, month, day, hour, minute, second, microSec / 1000, microSec % 1000);
}

#undef __LLBC_INL_TIME_STR_PART_TO_VAL
#undef __LLBC_INL_TIME_PARSE_SEPARATORS

LLBC_TimeSpan LLBC_Time::GetIntervalTo(const LLBC_TimeSpan &timeCycle,
                                       LLBC_TimeSpan toTimeOfTimeCycle,
                                       bool startOnSunday) const
{
    // !For now, GetIntervalToTimeOfMonth() is not supported.

    // Calc fromTimeOfTimeCycle.
    LLBC_TimeSpan fromTimeOfTimeCycle;
    if (timeCycle == LLBC_TimeSpan::oneHour)
        fromTimeOfTimeCycle = GetOffsetTimeOfHour();
    else if (timeCycle == LLBC_TimeSpan::oneDay)
        fromTimeOfTimeCycle = GetOffsetTimeOfDay();
    else // oneWeek
        fromTimeOfTimeCycle = GetOffsetTimeOfWeek(startOnSunday);

    // Normalize toTimeOfTimeCycle.
    if (UNLIKELY(toTimeOfTimeCycle < LLBC_TimeSpan::zero))
        toTimeOfTimeCycle = toTimeOfTimeCycle % timeCycle + timeCycle;
    else if (toTimeOfTimeCycle >= timeCycle)
        toTimeOfTimeCycle %= timeCycle;

    // Debug assertion.
    #if LLBC_DEBUG
    llbc_assert((toTimeOfTimeCycle >= LLBC_TimeSpan::zero && toTimeOfTimeCycle < timeCycle) &&
                "llbc framework internal error");
    #endif

    // Calc interval-to.
    const LLBC_TimeSpan diff = toTimeOfTimeCycle - fromTimeOfTimeCycle;
    return diff < LLBC_TimeSpan::zero ? diff + timeCycle : diff;
}

LLBC_TimeSpan LLBC_Time::GetCrossedCycles(const LLBC_Time &from,
                                          const LLBC_Time &to,
                                          const LLBC_TimeSpan &timeCycle,
                                          LLBC_TimeSpan timeOfTimeCycle)
{
    // If span <= 0, return zero.
    const LLBC_TimeSpan diff = to - from;
    if (UNLIKELY(diff <= LLBC_TimeSpan::zero))
        return LLBC_TimeSpan::zero;

    timeOfTimeCycle += LLBC_TimeSpan(LLBC_GetTimezone() * LLBC_TimeConst::numOfMicrosPerSecond);
    timeOfTimeCycle %= timeCycle;

    constexpr LLBC_TimeSpan utcBeginWeekOffset = LLBC_TimeSpan::FromDays(4);
    if (timeCycle == LLBC_TimeSpan::oneWeek)
        timeOfTimeCycle = (timeOfTimeCycle - utcBeginWeekOffset + LLBC_TimeSpan::oneWeek) % LLBC_TimeSpan::oneWeek;

    auto normalizedFrom = from - timeOfTimeCycle;
    auto normalizedTo = to - timeOfTimeCycle;

    normalizedFrom = LLBC_Time(
        normalizedFrom.GetTimestampInMicros() -
            ((normalizedFrom.GetTimestampInMicros() + timeCycle.GetTotalMicros()) % timeCycle.GetTotalMicros()));
    normalizedTo = LLBC_Time(
        normalizedTo.GetTimestampInMicros() -
            ((normalizedTo.GetTimestampInMicros() + timeCycle.GetTotalMicros()) % timeCycle.GetTotalMicros()));

    return normalizedTo - normalizedFrom;
}

int LLBC_Time::GetCrossedMonths(const LLBC_Time &from,
                                const LLBC_Time &to,
                                const LLBC_TimeSpan &timeOfMonth)
{
    // If span <= 0, return zero.
    const LLBC_TimeSpan diff = to - from;
    if (UNLIKELY(diff <= LLBC_TimeSpan::zero))
        return 0;

    if (UNLIKELY(timeOfMonth >= LLBC_TimeSpan::oneDay * 31)) 
        return 0;

    const static auto preMonthMaxDays = [](int year, int month) 
    {
        month  = (month == 0) ? 11 : month - 1;
        if (month == 1)
            return ((year % 4 == 0 && year % 100 != 0) || (year % 400 == 0)) ? 29 : 28;

        const static int daysInMonth[] = { 31, 28, 31, 30, 31, 30, 31, 31, 30, 31, 30, 31 };
        return daysInMonth[month];
    };

    const auto fromMaxCycle = LLBC_TimeSpan::FromDays(preMonthMaxDays(from.GetYear(), from.GetMonth()));
    const auto toMaxCycle = LLBC_TimeSpan::FromDays(preMonthMaxDays(to.GetYear(), to.GetMonth()));

    const auto normalizedFrom = from - ((timeOfMonth > fromMaxCycle) ? fromMaxCycle: timeOfMonth);
    const auto normalizedTo = to - ((timeOfMonth > toMaxCycle) ? toMaxCycle: timeOfMonth);

    const auto diffYears = normalizedTo.GetYear() - normalizedFrom.GetYear();
    const auto diffMonths = normalizedTo.GetMonth() - normalizedFrom.GetMonth();

    return diffYears * 12 + diffMonths;
}

__LLBC_NS_END

#if LLBC_TARGET_PLATFORM_WIN32
#pragma warning(default:4996)
#endif
