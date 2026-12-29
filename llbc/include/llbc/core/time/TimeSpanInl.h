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

#include "llbc/core/time/TimeConst.h"

__LLBC_NS_BEGIN

constexpr LLBC_TimeSpan LLBC_TimeSpan::FromDays(int days, int hours, int minutes, int seconds, int millis, int micros)
{
    return LLBC_TimeSpan(days * LLBC_TimeConst::numOfMicrosPerDay +
                         hours * LLBC_TimeConst::numOfMicrosPerHour +
                         minutes * LLBC_TimeConst::numOfMicrosPerMinute +
                         seconds * LLBC_TimeConst::numOfMicrosPerSecond +
                         millis * LLBC_TimeConst::numOfMicrosPerMillisecond +
                         micros);
}

constexpr LLBC_TimeSpan LLBC_TimeSpan::FromHours(int hours, int minutes, int seconds, int millis, int micros)
{
    return LLBC_TimeSpan(hours * LLBC_TimeConst::numOfMicrosPerHour +
                         minutes * LLBC_TimeConst::numOfMicrosPerMinute +
                         seconds * LLBC_TimeConst::numOfMicrosPerSecond +
                         millis * LLBC_TimeConst::numOfMicrosPerMillisecond +
                         micros);
}

constexpr LLBC_TimeSpan LLBC_TimeSpan::FromMinutes(int minutes, int seconds, int millis, int micros)
{
    return LLBC_TimeSpan(minutes * LLBC_TimeConst::numOfMicrosPerMinute +
                         seconds * LLBC_TimeConst::numOfMicrosPerSecond +
                         millis * LLBC_TimeConst::numOfMicrosPerMillisecond +
                         micros);
}

constexpr LLBC_TimeSpan LLBC_TimeSpan::FromSeconds(int seconds, int millis, int micros)
{
    return LLBC_TimeSpan(seconds * LLBC_TimeConst::numOfMicrosPerSecond +
                         millis * LLBC_TimeConst::numOfMicrosPerMillisecond +
                         micros);
}

constexpr LLBC_TimeSpan LLBC_TimeSpan::FromMillis(sint64 millis, sint64 micros)
{
    return LLBC_TimeSpan(millis * LLBC_TimeConst::numOfMicrosPerMillisecond +
                         micros);
}

constexpr LLBC_TimeSpan LLBC_TimeSpan::FromMicros(sint64 micros)
{
    return LLBC_TimeSpan(micros);
}

template <size_t _StrArrLen>
LLBC_TimeSpan LLBC_TimeSpan::FromSpanStr(const char (&spanStr)[_StrArrLen],
                                         const LLBC_TimeSep &timeSep)
{
    return LLBC_TimeSpan(spanStr, _StrArrLen - 1, timeSep);
}

inline LLBC_TimeSpan LLBC_TimeSpan::FromSpanStr(const char *spanStr,
                                                const LLBC_TimeSep &timeSep)
{
    return LLBC_TimeSpan(spanStr, strlen(spanStr), timeSep);
}

template <typename _StrType>
typename std::enable_if<LLBC_IsTemplSpec<_StrType, std::basic_string>::value, LLBC_TimeSpan>::type
LLBC_TimeSpan::FromSpanStr(const _StrType &spanStr,
                           const LLBC_TimeSep &timeSep)
{
    return LLBC_TimeSpan(spanStr.c_str(), spanStr.size(), timeSep);
}

inline LLBC_TimeSpan LLBC_TimeSpan::FromSpanStr(const LLBC_String &spanStr,
                                                const LLBC_TimeSep &timeSep)
{
    return LLBC_TimeSpan(spanStr.c_str(), spanStr.size(), timeSep);
}

constexpr LLBC_TimeSpan::LLBC_TimeSpan(const sint64 &spanInMicros)
: _span(spanInMicros)
{
}

template <size_t _StrArrLen>
LLBC_TimeSpan::LLBC_TimeSpan(const char (&spanStr)[_StrArrLen],
                             const LLBC_TimeSep &timeSep)
: LLBC_TimeSpan(spanStr, _StrArrLen -1, timeSep)
{
}

inline LLBC_TimeSpan::LLBC_TimeSpan(const char *spanStr,
                                    const LLBC_TimeSep &timeSep)
: LLBC_TimeSpan(spanStr, strlen(spanStr), timeSep)
{
}

template <typename _StrType, typename>
LLBC_TimeSpan::LLBC_TimeSpan(const _StrType &spanStr,
                             const LLBC_TimeSep &timeSep)
: LLBC_TimeSpan(spanStr.c_str(), spanStr.size(), timeSep)
{
}

inline LLBC_TimeSpan::LLBC_TimeSpan(const LLBC_String &spanStr,
    const LLBC_TimeSep &timeSep)
: LLBC_TimeSpan(spanStr.c_str(), spanStr.size(), timeSep)
{
}

constexpr int LLBC_TimeSpan::GetDays() const
{
    return static_cast<int>(_span / LLBC_TimeConst::numOfMicrosPerDay);
}

constexpr int LLBC_TimeSpan::GetHours() const
{
    return static_cast<int>((_span % LLBC_TimeConst::numOfMicrosPerDay) / 
        LLBC_TimeConst::numOfMicrosPerHour);
}

constexpr int LLBC_TimeSpan::GetMinutes() const
{
    return static_cast<int>((_span % LLBC_TimeConst::numOfMicrosPerHour) /
        LLBC_TimeConst::numOfMicrosPerMinute);
}

constexpr int LLBC_TimeSpan::GetSeconds() const
{
    return static_cast<int>((_span % LLBC_TimeConst::numOfMicrosPerMinute) /
         LLBC_TimeConst::numOfMicrosPerSecond);
}

constexpr int LLBC_TimeSpan::GetMillis() const
{
    return static_cast<int>((_span % LLBC_TimeConst::numOfMicrosPerSecond) /
        LLBC_TimeConst::numOfMicrosPerMillisecond);
}

constexpr int LLBC_TimeSpan::GetMicros() const
{
    return static_cast<int>(_span % LLBC_TimeConst::numOfMicrosPerMillisecond);
}

template <typename _Ret, typename>
constexpr _Ret LLBC_TimeSpan::GetTotalDays() const
{
    if constexpr (std::is_floating_point_v<_Ret>)
        return static_cast<_Ret>(_span) / static_cast<_Ret>(LLBC_TimeConst::numOfMicrosPerDay);
    else
        return static_cast<_Ret>(_span / LLBC_TimeConst::numOfMicrosPerDay);
}

template <typename _Ret, typename>
constexpr _Ret LLBC_TimeSpan::GetTotalHours() const
{
    if constexpr (std::is_floating_point_v<_Ret>)
        return static_cast<_Ret>(_span) / static_cast<_Ret>(LLBC_TimeConst::numOfMicrosPerHour);
    else
        return static_cast<_Ret>(_span / LLBC_TimeConst::numOfMicrosPerHour);
}

template <typename _Ret, typename>
constexpr _Ret LLBC_TimeSpan::GetTotalMinutes() const
{
    if constexpr (std::is_floating_point_v<_Ret>)
        return static_cast<_Ret>(_span) / static_cast<_Ret>(LLBC_TimeConst::numOfMicrosPerMinute);
    else
        return static_cast<_Ret>(_span / LLBC_TimeConst::numOfMicrosPerMinute);
}

template <typename _Ret, typename>
constexpr _Ret LLBC_TimeSpan::GetTotalSeconds() const
{
    if constexpr (std::is_floating_point_v<_Ret>)
        return static_cast<_Ret>(_span) / static_cast<_Ret>(LLBC_TimeConst::numOfMicrosPerSecond);
    else
        return static_cast<_Ret>(_span / LLBC_TimeConst::numOfMicrosPerSecond);
}

template <typename _Ret, typename>
constexpr _Ret LLBC_TimeSpan::GetTotalMillis() const
{
    if constexpr (std::is_floating_point_v<_Ret>)
        return static_cast<_Ret>(_span) / static_cast<_Ret>(LLBC_TimeConst::numOfMicrosPerMillisecond);
    else
        return static_cast<_Ret>(_span / LLBC_TimeConst::numOfMicrosPerMillisecond);
}

template <typename _Ret, typename>
constexpr _Ret LLBC_TimeSpan::GetTotalMicros() const
{
    return static_cast<_Ret>(_span);
}

constexpr LLBC_TimeSpan LLBC_TimeSpan::AddDays(int days) const
{
    return AddMicros(LLBC_TimeConst::numOfMicrosPerDay * days);
}

constexpr LLBC_TimeSpan LLBC_TimeSpan::AddHours(int hours) const
{
    return AddMicros(LLBC_TimeConst::numOfMicrosPerHour * hours);
}

constexpr LLBC_TimeSpan LLBC_TimeSpan::AddMinutes(int minutes) const
{
    return AddMicros(LLBC_TimeConst::numOfMicrosPerMinute * minutes);
}

constexpr LLBC_TimeSpan LLBC_TimeSpan::AddSeconds(int seconds) const
{
    return AddMicros(LLBC_TimeConst::numOfMicrosPerSecond * seconds);
}

constexpr LLBC_TimeSpan LLBC_TimeSpan::AddMillis(sint64 millis) const
{
    return AddMicros(LLBC_TimeConst::numOfMicrosPerMillisecond * millis);
}

constexpr LLBC_TimeSpan LLBC_TimeSpan::AddMicros(sint64 micros) const
{
    LLBC_TimeSpan span;
    span._span = _span + micros;

    return span;
}

constexpr LLBC_TimeSpan LLBC_TimeSpan::operator-() const
{
    return LLBC_TimeSpan(-_span);
}

constexpr LLBC_TimeSpan LLBC_TimeSpan::operator+(const LLBC_TimeSpan &span) const
{
    return LLBC_TimeSpan(_span + span._span);
}

constexpr LLBC_TimeSpan LLBC_TimeSpan::operator-(const LLBC_TimeSpan &span) const
{
    return LLBC_TimeSpan(_span - span._span);
}

constexpr LLBC_TimeSpan LLBC_TimeSpan::operator*(double scale) const
{
    return LLBC_TimeSpan(static_cast<sint64>(_span * scale));
}

constexpr LLBC_TimeSpan LLBC_TimeSpan::operator/(double scale) const
{
    if (UNLIKELY(!(scale < -std::numeric_limits<double>::epsilon() ||
                   scale > std::numeric_limits<double>::epsilon())))
        return LLBC_TimeSpan();

    const double result = static_cast<double>(_span) / scale;
    constexpr double maxSint64PlusOne = 9223372036854775808.0; // 2^63, exact in IEEE-754 double.
    constexpr double minSint64 = -9223372036854775808.0;       // -2^63, exact in IEEE-754 double.
    if (UNLIKELY(result >= maxSint64PlusOne))
        return LLBC_TimeSpan((std::numeric_limits<sint64>::max)());
    if (UNLIKELY(result <= minSint64))
        return LLBC_TimeSpan((std::numeric_limits<sint64>::min)());

    return LLBC_TimeSpan(static_cast<sint64>(result));
}

constexpr LLBC_TimeSpan LLBC_TimeSpan::operator%(sint64 span) const
{
    if (UNLIKELY(span == 0 || (_span == (std::numeric_limits<sint64>::min)() && span == -1)))
        return LLBC_TimeSpan();

    return LLBC_TimeSpan(_span % span);
}

constexpr LLBC_TimeSpan LLBC_TimeSpan::operator%(const LLBC_TimeSpan &span) const
{
    return *this % span._span;
}

inline LLBC_TimeSpan &LLBC_TimeSpan::operator+=(const LLBC_TimeSpan &span)
{
    _span += span._span;
    return *this;
}

inline LLBC_TimeSpan &LLBC_TimeSpan::operator-=(const LLBC_TimeSpan &span)
{
    _span -= span._span;
    return *this;
}

inline LLBC_TimeSpan &LLBC_TimeSpan::operator*=(double scale)
{
    _span = static_cast<sint64>(_span * scale);
    return *this;
}

inline LLBC_TimeSpan &LLBC_TimeSpan::operator/=(double scale)
{
    *this = *this / scale;
    return *this;
}

inline LLBC_TimeSpan &LLBC_TimeSpan::operator%=(sint64 span)
{
    *this = *this % span;
    return *this;
}

inline LLBC_TimeSpan &LLBC_TimeSpan::operator%=(const LLBC_TimeSpan &span)
{
    *this = *this % span._span;
    return *this;
}

constexpr bool LLBC_TimeSpan::operator==(const LLBC_TimeSpan &span) const
{
    return _span == span._span;
}

constexpr bool LLBC_TimeSpan::operator!=(const LLBC_TimeSpan &span) const
{
    return !(*this == span);
}

constexpr bool LLBC_TimeSpan::operator<(const LLBC_TimeSpan &span) const
{
    return _span < span._span;
}

constexpr bool LLBC_TimeSpan::operator>(const LLBC_TimeSpan &span) const
{
    return _span > span._span;
}

constexpr bool LLBC_TimeSpan::operator<=(const LLBC_TimeSpan &span) const
{
    return _span<= span._span;
}

constexpr bool LLBC_TimeSpan::operator>=(const LLBC_TimeSpan &span) const
{
    return _span >= span._span;
}

inline LLBC_String LLBC_TimeSpan::ToString() const
{
    const bool isNegative = _span < 0;
    const uint64 absSpan = isNegative ?
        (static_cast<uint64>(-(_span + 1)) + 1ULL) : static_cast<uint64>(_span);

    const uint64 days = absSpan / static_cast<uint64>(LLBC_TimeConst::numOfMicrosPerDay);
    const uint64 dayRem = absSpan % static_cast<uint64>(LLBC_TimeConst::numOfMicrosPerDay);
    const uint32 dayRemSecs = static_cast<uint32>(dayRem / static_cast<uint64>(LLBC_TimeConst::numOfMicrosPerSecond));
    const uint32 micros = static_cast<uint32>(dayRem % static_cast<uint64>(LLBC_TimeConst::numOfMicrosPerSecond));
    const uint32 hours = dayRemSecs / static_cast<uint32>(LLBC_TimeConst::numOfSecondsPerHour);
    const uint32 minutes = (dayRemSecs % static_cast<uint32>(LLBC_TimeConst::numOfSecondsPerHour)) /
        static_cast<uint32>(LLBC_TimeConst::numOfSecondsPerMinute);
    const uint32 seconds = dayRemSecs % static_cast<uint32>(LLBC_TimeConst::numOfSecondsPerMinute);

    return LLBC_String().format("%s%02u %02u:%02u:%02u.%06u",
                                isNegative ? "-" : "",
                                static_cast<unsigned int>(days),
                                static_cast<unsigned int>(hours),
                                static_cast<unsigned int>(minutes),
                                static_cast<unsigned int>(seconds),
                                static_cast<unsigned int>(micros));
}

inline void LLBC_TimeSpan::Serialize(LLBC_Stream &stream) const
{
    stream.Write(_span);
}

inline bool LLBC_TimeSpan::Deserialize(LLBC_Stream &stream)
{
    sint64 spanVal = 0;
    if (!stream.Read(spanVal))
        return false;

    _span = spanVal;

    return true;
}

__LLBC_NS_END

inline std::ostream &operator<<(std::ostream &stream, const LLBC_NS LLBC_TimeSpan &span)
{
    return stream <<span.ToString();
}


