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

#include <gtest/gtest.h>

#include <limits>
#include <sstream>
#include <string>
#include <type_traits>

// Coverage targets exercised by this test (collected by tools/coverage/run_unit_test_coverage.sh):
// @coverage-target: llbc/src/core/time/TimeSpan.cpp
// @coverage-target: llbc/include/llbc/core/time/TimeSpanInl.h

namespace
{

template <typename T, typename = void>
struct HasGetTotalDays : std::false_type {};
template <typename T>
struct HasGetTotalDays<T, std::void_t<decltype(std::declval<const LLBC_TimeSpan &>().GetTotalDays<T>())>>
    : std::true_type {};

template <typename T, typename = void>
struct HasGetTotalHours : std::false_type {};
template <typename T>
struct HasGetTotalHours<T, std::void_t<decltype(std::declval<const LLBC_TimeSpan &>().GetTotalHours<T>())>>
    : std::true_type {};

template <typename T, typename = void>
struct HasGetTotalMinutes : std::false_type {};
template <typename T>
struct HasGetTotalMinutes<T, std::void_t<decltype(std::declval<const LLBC_TimeSpan &>().GetTotalMinutes<T>())>>
    : std::true_type {};

template <typename T, typename = void>
struct HasGetTotalSeconds : std::false_type {};
template <typename T>
struct HasGetTotalSeconds<T, std::void_t<decltype(std::declval<const LLBC_TimeSpan &>().GetTotalSeconds<T>())>>
    : std::true_type {};

template <typename T, typename = void>
struct HasGetTotalMillis : std::false_type {};
template <typename T>
struct HasGetTotalMillis<T, std::void_t<decltype(std::declval<const LLBC_TimeSpan &>().GetTotalMillis<T>())>>
    : std::true_type {};

template <typename T, typename = void>
struct HasGetTotalMicros : std::false_type {};
template <typename T>
struct HasGetTotalMicros<T, std::void_t<decltype(std::declval<const LLBC_TimeSpan &>().GetTotalMicros<T>())>>
    : std::true_type {};

} // namespace

// ---------------------------------------------------------------------------
// 1. Generic GetTotal* support (constexpr + floating-point + SFINAE)
// ---------------------------------------------------------------------------
TEST(CoreTimeSpanTest, GetTotalGenericAndConstexpr)
{
    // Verify default return types.
    static_assert(std::is_same_v<decltype(std::declval<LLBC_TimeSpan>().GetTotalDays()), int>);
    static_assert(std::is_same_v<decltype(std::declval<LLBC_TimeSpan>().GetTotalHours()), sint64>);
    static_assert(std::is_same_v<decltype(std::declval<LLBC_TimeSpan>().GetTotalMinutes()), sint64>);
    static_assert(std::is_same_v<decltype(std::declval<LLBC_TimeSpan>().GetTotalSeconds()), sint64>);
    static_assert(std::is_same_v<decltype(std::declval<LLBC_TimeSpan>().GetTotalMillis()), sint64>);
    static_assert(std::is_same_v<decltype(std::declval<LLBC_TimeSpan>().GetTotalMicros()), sint64>);

    // Verify SFINAE accepts arithmetic types and rejects bool & non-arithmetic types.
    static_assert(HasGetTotalDays<int>::value);
    static_assert(HasGetTotalDays<sint64>::value);
    static_assert(HasGetTotalDays<double>::value);
    static_assert(HasGetTotalHours<float>::value);
    static_assert(HasGetTotalMinutes<long double>::value);
    static_assert(HasGetTotalSeconds<uint64>::value);
    static_assert(HasGetTotalMillis<double>::value);
    static_assert(HasGetTotalMicros<double>::value);

    static_assert(!HasGetTotalDays<bool>::value);
    static_assert(!HasGetTotalDays<const bool>::value);
    static_assert(!HasGetTotalHours<bool>::value);
    static_assert(!HasGetTotalMinutes<std::string>::value);
    static_assert(!HasGetTotalSeconds<void *>::value);
    static_assert(!HasGetTotalMillis<bool>::value);
    static_assert(!HasGetTotalMicros<LLBC_String>::value);

    // Constexpr evaluation for both integral and floating-point return types.
    constexpr LLBC_TimeSpan ts = LLBC_TimeSpan::FromDays(1, 12, 0, 0, 0, 0); // 1.5 days = 36 hours
    constexpr int totalDaysInt = ts.GetTotalDays();
    constexpr double totalDaysDouble = ts.GetTotalDays<double>();
    constexpr sint64 totalHours = ts.GetTotalHours();
    constexpr double totalHoursDouble = ts.GetTotalHours<double>();
    constexpr sint64 totalMinutes = ts.GetTotalMinutes();
    constexpr sint64 totalSeconds = ts.GetTotalSeconds();
    constexpr sint64 totalMillis = ts.GetTotalMillis();
    constexpr sint64 totalMicros = ts.GetTotalMicros();

    static_assert(totalDaysInt == 1);
    static_assert(totalDaysDouble == 1.5);
    static_assert(totalHours == 36);
    static_assert(totalHoursDouble == 36.0);
    static_assert(totalMinutes == 36 * 60);
    static_assert(totalSeconds == 36 * 3600);
    static_assert(totalMillis == 36LL * 3600 * 1000);
    static_assert(totalMicros == 36LL * 3600 * 1000000);

    EXPECT_EQ(totalDaysInt, 1);
    EXPECT_DOUBLE_EQ(totalDaysDouble, 1.5);

    // Fractional precision (issue #444 example: GetTotalMillis<double>() instead of GetTotalMicros() / 1000.0).
    constexpr LLBC_TimeSpan frac = LLBC_TimeSpan::FromMicros(1500); // 1.5 ms
    EXPECT_EQ(frac.GetTotalMillis(), 1);
    EXPECT_DOUBLE_EQ(frac.GetTotalMillis<double>(), 1.5);
    EXPECT_FLOAT_EQ(frac.GetTotalMillis<float>(), 1.5f);
    EXPECT_DOUBLE_EQ(frac.GetTotalSeconds<double>(), 0.0015);
    EXPECT_DOUBLE_EQ(frac.GetTotalMicros<double>(), 1500.0);

    // Negative fractional values.
    constexpr LLBC_TimeSpan negFrac = LLBC_TimeSpan::FromSeconds(-90); // -1.5 minutes
    EXPECT_EQ(negFrac.GetTotalMinutes(), -1);
    EXPECT_DOUBLE_EQ(negFrac.GetTotalMinutes<double>(), -1.5);
    EXPECT_DOUBLE_EQ(negFrac.GetTotalHours<double>(), -0.025);

    // Explicit narrowing integral type still works.
    EXPECT_EQ(ts.GetTotalSeconds<int>(), 36 * 3600);
    EXPECT_EQ(ts.GetTotalDays<sint64>(), 1LL);
}

// ---------------------------------------------------------------------------
// 2. Overflow / truncation prevention for large time spans
// ---------------------------------------------------------------------------
TEST(CoreTimeSpanTest, GetTotalLargeSpanNoOverflow)
{
    constexpr sint64 maxSpan = (std::numeric_limits<sint64>::max)();
    constexpr sint64 minSpan = (std::numeric_limits<sint64>::min)();

    // Span exceeding INT_MAX seconds (~68.1 years): 100 years worth of seconds.
    constexpr sint64 sec100Years = 100LL * 365 * 86400; // 3,153,600,000 > INT_MAX (2,147,483,647)
    constexpr LLBC_TimeSpan span100Years = LLBC_TimeSpan::FromMicros(sec100Years * LLBC_TimeConst::numOfMicrosPerSecond);
    EXPECT_EQ(span100Years.GetTotalSeconds(), sec100Years);
    EXPECT_EQ(span100Years.GetTotalMinutes(), sec100Years / 60);
    EXPECT_EQ(span100Years.GetTotalHours(), sec100Years / 3600);
    EXPECT_EQ(span100Years.GetTotalDays(), 100 * 365);

    // INT64_MAX boundary (~292,471 years): hours, minutes, seconds all exceed INT_MAX.
    constexpr LLBC_TimeSpan maxTs = LLBC_TimeSpan::FromMicros(maxSpan);
    EXPECT_EQ(maxTs.GetTotalDays(), static_cast<int>(maxSpan / LLBC_TimeConst::numOfMicrosPerDay));
    EXPECT_EQ(maxTs.GetTotalHours(), maxSpan / LLBC_TimeConst::numOfMicrosPerHour);
    EXPECT_GT(maxTs.GetTotalHours(), static_cast<sint64>((std::numeric_limits<int>::max)()));
    EXPECT_EQ(maxTs.GetTotalMinutes(), maxSpan / LLBC_TimeConst::numOfMicrosPerMinute);
    EXPECT_EQ(maxTs.GetTotalSeconds(), maxSpan / LLBC_TimeConst::numOfMicrosPerSecond);
    EXPECT_EQ(maxTs.GetTotalMillis(), maxSpan / LLBC_TimeConst::numOfMicrosPerMillisecond);
    EXPECT_EQ(maxTs.GetTotalMicros(), maxSpan);

    // Exact integer precision above 2^53 (double would lose low bits).
    constexpr sint64 highPrecisionMicros = (1LL << 55) + 3;
    constexpr LLBC_TimeSpan hpTs = LLBC_TimeSpan::FromMicros(highPrecisionMicros);
    EXPECT_EQ(hpTs.GetTotalMicros(), highPrecisionMicros);

    // INT64_MIN boundary.
    constexpr LLBC_TimeSpan minTs = LLBC_TimeSpan::FromMicros(minSpan);
    EXPECT_EQ(minTs.GetTotalDays(), static_cast<int>(minSpan / LLBC_TimeConst::numOfMicrosPerDay));
    EXPECT_EQ(minTs.GetTotalHours(), minSpan / LLBC_TimeConst::numOfMicrosPerHour);
    EXPECT_LT(minTs.GetTotalHours(), static_cast<sint64>((std::numeric_limits<int>::min)()));
    EXPECT_EQ(minTs.GetTotalMinutes(), minSpan / LLBC_TimeConst::numOfMicrosPerMinute);
    EXPECT_EQ(minTs.GetTotalSeconds(), minSpan / LLBC_TimeConst::numOfMicrosPerSecond);
    EXPECT_EQ(minTs.GetTotalMillis(), minSpan / LLBC_TimeConst::numOfMicrosPerMillisecond);
    EXPECT_EQ(minTs.GetTotalMicros(), minSpan);
}

// ---------------------------------------------------------------------------
// 3. Negative ToString() formatting & FromSpanStr() round-trip
// ---------------------------------------------------------------------------
TEST(CoreTimeSpanTest, ToStringAndFromSpanStrNegative)
{
    // Zero and positive baselines.
    EXPECT_EQ(LLBC_TimeSpan::zero.ToString(), "00 00:00:00.000000");
    EXPECT_EQ(LLBC_TimeSpan::FromDays(1, 2, 3, 4, 5, 6).ToString(), "01 02:03:04.005006");
    EXPECT_EQ(LLBC_TimeSpan::FromMicros(123).ToString(), "00 00:00:00.000123");

    // Negative spans: single leading '-', all components positive and zero-padded.
    EXPECT_EQ(LLBC_TimeSpan::FromMicros(-1).ToString(), "-00 00:00:00.000001");
    EXPECT_EQ(LLBC_TimeSpan::FromMicros(-123).ToString(), "-00 00:00:00.000123");
    EXPECT_EQ(LLBC_TimeSpan::FromMillis(-123, -456).ToString(), "-00 00:00:00.123456");
    EXPECT_EQ(LLBC_TimeSpan::negOneSec.ToString(), "-00 00:00:01.000000");
    EXPECT_EQ(LLBC_TimeSpan::negOneMin.ToString(), "-00 00:01:00.000000");
    EXPECT_EQ(LLBC_TimeSpan::negOneHour.ToString(), "-00 01:00:00.000000");
    EXPECT_EQ(LLBC_TimeSpan::negOneDay.ToString(), "-01 00:00:00.000000");
    EXPECT_EQ((-LLBC_TimeSpan::FromDays(1, 2, 3, 4, 5, 6)).ToString(), "-01 02:03:04.005006");
    EXPECT_EQ((-LLBC_TimeSpan::FromDays(123, 23, 59, 59, 999, 999)).ToString(), "-123 23:59:59.999999");

    // Extreme boundaries (INT64_MAX & INT64_MIN without signed negation UB).
    const LLBC_TimeSpan maxTs = LLBC_TimeSpan::FromMicros((std::numeric_limits<sint64>::max)());
    const LLBC_TimeSpan minTs = LLBC_TimeSpan::FromMicros((std::numeric_limits<sint64>::min)());
    EXPECT_EQ(maxTs.ToString(), "106751991 04:00:54.775807");
    EXPECT_EQ(minTs.ToString(), "-106751991 04:00:54.775808");

    // Round-trip: FromSpanStr(span.ToString()) == span for positive, zero, negative, and extremes.
    const LLBC_TimeSpan roundTripCases[] = {
        LLBC_TimeSpan::zero,
        LLBC_TimeSpan::oneMicrosec,
        LLBC_TimeSpan::negOneMicrosec,
        LLBC_TimeSpan::FromMicros(-123),
        LLBC_TimeSpan::negOneSec,
        -LLBC_TimeSpan::FromDays(1, 2, 3, 4, 5, 6),
        LLBC_TimeSpan::FromDays(1, 2, 3, 4, 5, 6),
        maxTs,
        minTs,
    };
    for (const auto &ts : roundTripCases)
    {
        EXPECT_EQ(LLBC_TimeSpan::FromSpanStr(ts.ToString()), ts) << "Failed round-trip for: " << ts.ToString();
    }

    // Short negative / positive string forms and edge inputs.
    EXPECT_EQ(LLBC_TimeSpan::FromSpanStr("-03"), LLBC_TimeSpan::FromSeconds(-3));
    EXPECT_EQ(LLBC_TimeSpan::FromSpanStr("+03"), LLBC_TimeSpan::FromSeconds(3));
    EXPECT_EQ(LLBC_TimeSpan::FromSpanStr("-01:02"), -LLBC_TimeSpan::FromMinutes(1, 2));
    EXPECT_EQ(LLBC_TimeSpan::FromSpanStr("-01:02:03.000456"), -LLBC_TimeSpan::FromHours(1, 2, 3, 0, 456));
    EXPECT_EQ(LLBC_TimeSpan::FromSpanStr("  -05 01:02:03.000004  "), -LLBC_TimeSpan::FromDays(5, 1, 2, 3, 0, 4));
    EXPECT_EQ(LLBC_TimeSpan::FromSpanStr("- 05 01:02:03"), -LLBC_TimeSpan::FromDays(5, 1, 2, 3));
    EXPECT_EQ(LLBC_TimeSpan::FromSpanStr("-"), LLBC_TimeSpan::zero);
    EXPECT_EQ(LLBC_TimeSpan::FromSpanStr("+"), LLBC_TimeSpan::zero);
    EXPECT_EQ(LLBC_TimeSpan::FromSpanStr("   -   "), LLBC_TimeSpan::zero);
    EXPECT_EQ(LLBC_TimeSpan::FromSpanStr("--01:02:03"), LLBC_TimeSpan::zero);
    EXPECT_EQ(LLBC_TimeSpan::FromSpanStr("+-01:02:03"), LLBC_TimeSpan::zero);
    EXPECT_EQ(LLBC_TimeSpan::FromSpanStr("-01 -02:03:04"), LLBC_TimeSpan::zero);

    // Custom separator with negative span.
    LLBC_TimeSep customSep;
    customSep.datetimeSep = '#';
    customSep.HMSSep = '/';
    customSep.microSecSep = '*';
    EXPECT_EQ(LLBC_TimeSpan::FromSpanStr("-6#08/56/55*123456", customSep),
              -LLBC_TimeSpan::FromDays(6, 8, 56, 55, 123, 456));

    // Stream operator<< output for negative span.
    std::ostringstream oss;
    oss << -LLBC_TimeSpan::FromDays(1, 2, 3, 4, 5, 6);
    EXPECT_EQ(oss.str(), "-01 02:03:04.005006");
}

// ---------------------------------------------------------------------------
// 4. Division-by-zero and modulo safety (operator/, /=, %, %=)
// ---------------------------------------------------------------------------
TEST(CoreTimeSpanTest, DivisionAndModuloSafety)
{
    constexpr LLBC_TimeSpan ts = LLBC_TimeSpan::FromSeconds(10);
    constexpr double eps = std::numeric_limits<double>::epsilon();

    // Constexpr division by zero / epsilon / NaN returns zero without crash or UB.
    constexpr LLBC_TimeSpan divPosZero = ts / 0.0;
    constexpr LLBC_TimeSpan divNegZero = ts / -0.0;
    constexpr LLBC_TimeSpan divEps = ts / eps;
    constexpr LLBC_TimeSpan divNegEps = ts / -eps;
    constexpr LLBC_TimeSpan divNormal = ts / 2.5;
    static_assert(divPosZero == LLBC_TimeSpan());
    static_assert(divNegZero == LLBC_TimeSpan());
    static_assert(divEps == LLBC_TimeSpan());
    static_assert(divNegEps == LLBC_TimeSpan());
    static_assert(divNormal == LLBC_TimeSpan::FromSeconds(4));

    EXPECT_EQ(divPosZero, LLBC_TimeSpan::zero);
    EXPECT_EQ(divNegZero, LLBC_TimeSpan::zero);
    EXPECT_EQ(divEps, LLBC_TimeSpan::zero);
    EXPECT_EQ(divNegEps, LLBC_TimeSpan::zero);
    EXPECT_EQ(divNormal, LLBC_TimeSpan::FromSeconds(4));

    // NaN and infinities.
    const double nanVal = std::numeric_limits<double>::quiet_NaN();
    const double infVal = std::numeric_limits<double>::infinity();
    EXPECT_EQ(ts / nanVal, LLBC_TimeSpan::zero);
    EXPECT_EQ(ts / infVal, LLBC_TimeSpan::zero);
    EXPECT_EQ(ts / -infVal, LLBC_TimeSpan::zero);

    // Negative span divided by zero and valid scales.
    EXPECT_EQ((-ts) / 0.0, LLBC_TimeSpan::zero);
    EXPECT_EQ((-ts) / -2.0, LLBC_TimeSpan::FromSeconds(5));
    EXPECT_EQ(ts / -2.0, LLBC_TimeSpan::FromSeconds(-5));

    // Tiny non-zero scale causing float-to-int64 overflow saturates safely without UB.
    constexpr LLBC_TimeSpan satMax = LLBC_TimeSpan::FromDays(1) / 1e-15;
    constexpr LLBC_TimeSpan satMin = (-LLBC_TimeSpan::FromDays(1)) / 1e-15;
    constexpr LLBC_TimeSpan satMaxNeg = (-LLBC_TimeSpan::FromDays(1)) / -1e-15;
    constexpr LLBC_TimeSpan satMinNeg = LLBC_TimeSpan::FromDays(1) / -1e-15;
    static_assert(satMax.GetTotalMicros() == (std::numeric_limits<sint64>::max)());
    static_assert(satMin.GetTotalMicros() == (std::numeric_limits<sint64>::min)());
    static_assert(satMaxNeg.GetTotalMicros() == (std::numeric_limits<sint64>::max)());
    static_assert(satMinNeg.GetTotalMicros() == (std::numeric_limits<sint64>::min)());
    EXPECT_EQ(satMax.GetTotalMicros(), (std::numeric_limits<sint64>::max)());
    EXPECT_EQ(satMin.GetTotalMicros(), (std::numeric_limits<sint64>::min)());
    EXPECT_EQ((LLBC_TimeSpan::FromDays(100000000) / 0.1).GetTotalMicros(), (std::numeric_limits<sint64>::max)());
    EXPECT_EQ((LLBC_TimeSpan::zero / 1e-15), LLBC_TimeSpan::zero);

    // operator/= safety.
    LLBC_TimeSpan mutTs = ts;
    mutTs /= 0.0;
    EXPECT_EQ(mutTs, LLBC_TimeSpan::zero);

    mutTs = ts;
    mutTs /= -0.0;
    EXPECT_EQ(mutTs, LLBC_TimeSpan::zero);

    mutTs = ts;
    mutTs /= nanVal;
    EXPECT_EQ(mutTs, LLBC_TimeSpan::zero);

    mutTs = ts;
    mutTs /= eps;
    EXPECT_EQ(mutTs, LLBC_TimeSpan::zero);

    mutTs = ts;
    mutTs /= 2.0;
    EXPECT_EQ(mutTs, LLBC_TimeSpan::FromSeconds(5));

    // Modulo by zero and INT64_MIN % -1 (avoids SIGFPE).
    constexpr LLBC_TimeSpan minTs = LLBC_TimeSpan::FromMicros((std::numeric_limits<sint64>::min)());
    constexpr LLBC_TimeSpan modZeroInt = ts % 0;
    constexpr LLBC_TimeSpan modZeroSpan = ts % LLBC_TimeSpan();
    constexpr LLBC_TimeSpan modMinNegOne = minTs % -1;
    constexpr LLBC_TimeSpan modMinNegOneSpan = minTs % LLBC_TimeSpan::FromMicros(-1);
    constexpr LLBC_TimeSpan modNormal = LLBC_TimeSpan::FromMicros(1000) % 300;
    static_assert(modZeroInt == LLBC_TimeSpan());
    static_assert(modZeroSpan == LLBC_TimeSpan());
    static_assert(modMinNegOne == LLBC_TimeSpan());
    static_assert(modMinNegOneSpan == LLBC_TimeSpan());
    static_assert(modNormal == LLBC_TimeSpan::FromMicros(100));

    EXPECT_EQ(modZeroInt, LLBC_TimeSpan::zero);
    EXPECT_EQ(modZeroSpan, LLBC_TimeSpan::zero);
    EXPECT_EQ(modMinNegOne, LLBC_TimeSpan::zero);
    EXPECT_EQ(modMinNegOneSpan, LLBC_TimeSpan::zero);
    EXPECT_EQ(modNormal, LLBC_TimeSpan::FromMicros(100));

    // operator%= safety.
    mutTs = ts;
    mutTs %= 0;
    EXPECT_EQ(mutTs, LLBC_TimeSpan::zero);

    mutTs = ts;
    mutTs %= LLBC_TimeSpan::zero;
    EXPECT_EQ(mutTs, LLBC_TimeSpan::zero);

    mutTs = minTs;
    mutTs %= -1;
    EXPECT_EQ(mutTs, LLBC_TimeSpan::zero);

    mutTs = minTs;
    mutTs %= LLBC_TimeSpan::negOneMicrosec;
    EXPECT_EQ(mutTs, LLBC_TimeSpan::zero);

    mutTs = LLBC_TimeSpan::FromSeconds(10);
    mutTs %= LLBC_TimeSpan::FromSeconds(3);
    EXPECT_EQ(mutTs, LLBC_TimeSpan::FromSeconds(1));
}
