/*
 * Copyright (c) 2026 Hani Ammar
 *
 * Permission is hereby granted, free of charge, to any person obtaining a copy
 * of this software and associated documentation files (the "Software"), to deal
 * in the Software without restriction, including without limitation the rights
 * to use, copy, modify, merge, publish, distribute, sublicense, and/or sell
 * copies of the Software, and to permit persons to whom the Software is
 * furnished to do so, subject to the following conditions:
 *
 * The above copyright notice and this permission notice shall be included in
 * all copies or substantial portions of the Software.
 *
 * THE SOFTWARE IS PROVIDED "AS IS", WITHOUT WARRANTY OF ANY KIND, EXPRESS OR
 * IMPLIED, INCLUDING BUT NOT LIMITED TO THE WARRANTIES OF MERCHANTABILITY,
 * FITNESS FOR A PARTICULAR PURPOSE AND NONINFRINGEMENT. IN NO EVENT SHALL THE
 * AUTHORS OR COPYRIGHT HOLDERS BE LIABLE FOR ANY CLAIM, DAMAGES OR OTHER
 * LIABILITY, WHETHER IN AN ACTION OF CONTRACT, TORT OR OTHERWISE, ARISING FROM,
 * OUT OF OR IN CONNECTION WITH THE SOFTWARE OR THE USE OR OTHER DEALINGS IN THE
 * SOFTWARE.
 */

#ifndef QENTEM_BIG_INT_TESTS_H
#define QENTEM_BIG_INT_TESTS_H

#include "Qentem/QTest.hpp"
#include "Qentem/BigInt.hpp"
#include "Qentem/StringStream.hpp"

namespace Qentem {
namespace Test {

template <typename BigInt_T>
QENTEM_NOINLINE static void BigIntToStream(StringStream<char> &stream, BigInt_T b_int) {
    stream.Clear();

    if (b_int.IsNotZero()) {
        Digit::BigIntToString(stream, b_int);

        StringUtils::Reverse(stream.Storage(), SizeT{0}, static_cast<SizeT>(stream.Length()),
                             static_cast<SizeT>(stream.Length()));
    } else {
        stream.Write('0');
    }
}

/////////////////////////////////////////////////////////

using BigInt_8_128 = BigInt<SizeT8, 128U>;
using BigInt_8_63  = BigInt<SizeT8, 63U>;
using BigInt_8_64  = BigInt_8_63;
using BigInt_8_23  = BigInt<SizeT8, 23U>;

using BigInt_16_128 = BigInt<SizeT16, 128U>;
using BigInt_16_63  = BigInt<SizeT16, 63U>;
using BigInt_16_120 = BigInt<SizeT16, 120U>;

using BigInt_32_128  = BigInt<SizeT32, 128U>;
using BigInt_32_1024 = BigInt<SizeT32, 1024U>;
using BigInt_32_63   = BigInt<SizeT32, 63U>;
using BigInt_32_120  = BigInt<SizeT32, 120U>;

using BigInt_64_128  = BigInt<SizeT64, 128U>;
using BigInt_64_1024 = BigInt<SizeT64, 1024U>;
using BigInt_64_15   = BigInt<SizeT64, 15U>;
using BigInt_64_120  = BigInt<SizeT64, 120U>;

/////////////////////////////////////////////////////////
using DivstepTestBigInt = BigInt<SizeT8, 16U>;
using DivstepTestState  = BigInt<SizeT8, 24U>;

template <typename BigInt_T>
QENTEM_NOINLINE static void SetTwosComplement(BigInt_T &value, SizeT64I number) noexcept {
    using Number_T = typename BigInt_T::NumberType;

    static_assert(sizeof(Number_T) == 1U);

    const SizeT64  raw       = static_cast<SizeT64>(number);
    const Number_T extension = (number < 0) ? static_cast<Number_T>(~Number_T{0}) : Number_T{0};

    SizeT32 index = 0;

    do {
        Number_T limb = extension;

        if (index < 8U) {
            limb = static_cast<Number_T>(raw >> (index * 8U));
        }

        value.Storage()[index] = limb;

        ++index;
    } while (index <= BigInt_T::MaxIndex());
}

template <typename BigInt_T>
QENTEM_NOINLINE static bool IsTwosComplement(const BigInt_T &value, SizeT64I expected) noexcept {
    using Number_T = typename BigInt_T::NumberType;

    const SizeT64  raw       = static_cast<SizeT64>(expected);
    const Number_T extension = (expected < 0) ? static_cast<Number_T>(~Number_T{0}) : Number_T{0};

    bool    valid = true;
    SizeT32 index = 0;

    do {
        Number_T expected_limb = extension;

        if (index < 8U) {
            expected_limb = static_cast<Number_T>(raw >> (index * 8U));
        }

        valid &= (value.Storage()[index] == expected_limb);

        ++index;
    } while (index <= BigInt_T::MaxIndex());

    return valid;
}

template <typename BigInt_T>
QENTEM_NOINLINE static void SetUnsigned32(BigInt_T &value, SizeT32 number) noexcept {
    using Number_T = typename BigInt_T::NumberType;

    SizeT32 index = 0;

    do {
        Number_T limb = 0;

        if (index < 4U) {
            limb = static_cast<Number_T>(number >> (index * 8U));
        }

        value.Storage()[index] = limb;

        ++index;
    } while (index <= BigInt_T::MaxIndex());
}

template <typename BigInt_T>
static SizeT32 GetUnsigned32(const BigInt_T &value) noexcept {
    return static_cast<SizeT32>(value.Storage()[0]) | (static_cast<SizeT32>(value.Storage()[1]) << 8U);
}

template <typename BigInt_T>
QENTEM_NOINLINE static bool IsFixedZero(const BigInt_T &value) noexcept {
    bool    zero  = true;
    SizeT32 index = 0;

    do {
        zero &= (value.Storage()[index] == 0);
        ++index;
    } while (index <= BigInt_T::MaxIndex());

    return zero;
}

QENTEM_NOINLINE static SizeT32 TestGCD(SizeT32 a, SizeT32 b) noexcept {
    while (b != 0) {
        const SizeT32 remainder = (a % b);
        a                       = b;
        b                       = remainder;
    }

    return a;
}

/////////////////////////////////////////////////////////

static void TestBigInt1(QTest &test) {
    test.IsEqual(BigInt_8_128::ByteWidth(), 1U, __LINE__);
    test.IsEqual(BigInt_8_128::BitWidth(), 8U, __LINE__);
    test.IsEqual(BigInt_8_128::TotalBitWidth(), 128U, __LINE__);
    test.IsEqual(BigInt_8_128::MaxIndex(), 15U, __LINE__);

    test.IsEqual(BigInt_8_63::BitWidth(), 8U, __LINE__);
    test.IsEqual(BigInt_8_63::TotalBitWidth(), 64U, __LINE__);
    test.IsEqual(BigInt_8_63::MaxIndex(), 7U, __LINE__);

    test.IsEqual(BigInt_8_23::BitWidth(), 8U, __LINE__);
    test.IsEqual(BigInt_8_23::TotalBitWidth(), 24U, __LINE__);
    test.IsEqual(BigInt_8_23::MaxIndex(), 2U, __LINE__);

    //////////////////////////////

    test.IsEqual(BigInt_16_128::ByteWidth(), 2U, __LINE__);
    test.IsEqual(BigInt_16_128::BitWidth(), 16U, __LINE__);
    test.IsEqual(BigInt_16_128::TotalBitWidth(), 128U, __LINE__);
    test.IsEqual(BigInt_16_128::MaxIndex(), 7U, __LINE__);

    test.IsEqual(BigInt_16_63::BitWidth(), 16U, __LINE__);
    test.IsEqual(BigInt_16_63::TotalBitWidth(), 64U, __LINE__);
    test.IsEqual(BigInt_16_63::MaxIndex(), 3U, __LINE__);

    test.IsEqual(BigInt_16_120::BitWidth(), 16U, __LINE__);
    test.IsEqual(BigInt_16_120::TotalBitWidth(), 128U, __LINE__);
    test.IsEqual(BigInt_16_120::MaxIndex(), 7U, __LINE__);

    //////////////////////////////

    test.IsEqual(BigInt_32_128::ByteWidth(), 4U, __LINE__);
    test.IsEqual(BigInt_32_128::BitWidth(), 32U, __LINE__);
    test.IsEqual(BigInt_32_128::TotalBitWidth(), 128U, __LINE__);
    test.IsEqual(BigInt_32_128::MaxIndex(), 3U, __LINE__);

    test.IsEqual(BigInt_32_1024::ByteWidth(), 4U, __LINE__);
    test.IsEqual(BigInt_32_1024::BitWidth(), 32U, __LINE__);
    test.IsEqual(BigInt_32_1024::TotalBitWidth(), 1024U, __LINE__);
    test.IsEqual(BigInt_32_1024::MaxIndex(), 31U, __LINE__);

    test.IsEqual(BigInt_32_63::BitWidth(), 32U, __LINE__);
    test.IsEqual(BigInt_32_63::TotalBitWidth(), 64U, __LINE__);
    test.IsEqual(BigInt_32_63::MaxIndex(), 1U, __LINE__);

    test.IsEqual(BigInt_32_120::BitWidth(), 32U, __LINE__);
    test.IsEqual(BigInt_32_120::TotalBitWidth(), 128U, __LINE__);
    test.IsEqual(BigInt_32_120::MaxIndex(), 3U, __LINE__);

    //////////////////////////////

    test.IsEqual(BigInt_64_128::ByteWidth(), 8U, __LINE__);
    test.IsEqual(BigInt_64_128::BitWidth(), 64U, __LINE__);
    test.IsEqual(BigInt_64_128::TotalBitWidth(), 128U, __LINE__);
    test.IsEqual(BigInt_64_128::MaxIndex(), 1U, __LINE__);

    test.IsEqual(BigInt_64_1024::ByteWidth(), 8U, __LINE__);
    test.IsEqual(BigInt_64_1024::BitWidth(), 64U, __LINE__);
    test.IsEqual(BigInt_64_1024::TotalBitWidth(), 1024U, __LINE__);
    test.IsEqual(BigInt_64_1024::MaxIndex(), 15U, __LINE__);

    test.IsEqual(BigInt_64_15::BitWidth(), 64U, __LINE__);
    test.IsEqual(BigInt_64_15::TotalBitWidth(), 64U, __LINE__);
    test.IsEqual(BigInt_64_15::MaxIndex(), 0U, __LINE__);

    test.IsEqual(BigInt_64_120::BitWidth(), 64U, __LINE__);
    test.IsEqual(BigInt_64_120::TotalBitWidth(), 128U, __LINE__);
    test.IsEqual(BigInt_64_120::MaxIndex(), 1U, __LINE__);
}

static void TestBigInt2(QTest &test) {
    BigInt_8_64  b_int_1{SizeT64{18446460386757245432ULL}};
    BigInt_8_64  b_int_2{SizeT32{4294901244U}};
    BigInt_8_64  b_int_3{SizeT16{65534U}};
    BigInt_8_64  b_int_4{SizeT8{205U}};
    BigInt_8_128 b_int_128{};

    {
        BigInt<SizeT8, 32U> tmp{3151912412U};
        tmp.CopyRange(b_int_1, 0, 2);
        test.IsEqual(tmp.Storage()[0], SizeT8{248}, __LINE__);
        test.IsEqual(tmp.Storage()[1], SizeT8{249}, __LINE__);
        test.IsEqual(tmp.Storage()[2], SizeT8{0}, __LINE__);
        test.IsEqual(tmp.Storage()[3], SizeT8{0}, __LINE__);
    }

    const SizeT8 *s_64 = b_int_1.Storage();
    test.IsEqual(b_int_1.Index(), 7U, __LINE__);
    test.IsEqual(s_64[7], SizeT8{255U}, __LINE__);
    test.IsEqual(s_64[6], SizeT8{254U}, __LINE__);
    test.IsEqual(s_64[5], SizeT8{253U}, __LINE__);
    test.IsEqual(s_64[4], SizeT8{252U}, __LINE__);
    test.IsEqual(s_64[3], SizeT8{251U}, __LINE__);
    test.IsEqual(s_64[2], SizeT8{250U}, __LINE__);
    test.IsEqual(s_64[1], SizeT8{249U}, __LINE__);
    test.IsEqual(s_64[0], SizeT8{248U}, __LINE__);

    const SizeT8 *s_32 = b_int_2.Storage();
    test.IsEqual(b_int_2.Index(), 3U, __LINE__);
    test.IsEqual(s_32[3], SizeT8{255U}, __LINE__);
    test.IsEqual(s_32[2], SizeT8{254U}, __LINE__);
    test.IsEqual(s_32[1], SizeT8{253U}, __LINE__);
    test.IsEqual(s_32[0], SizeT8{252U}, __LINE__);

    const SizeT8 *s_16 = b_int_3.Storage();
    test.IsEqual(b_int_3.Index(), 1U, __LINE__);
    test.IsEqual(s_16[1], SizeT8{255U}, __LINE__);
    test.IsEqual(s_16[0], SizeT8{254U}, __LINE__);

    const SizeT8 *s_8 = b_int_4.Storage();
    test.IsEqual(b_int_4.Index(), 0U, __LINE__);
    test.IsEqual(s_8[0], SizeT8{205U}, __LINE__);

    //////////////////////////////////////////

    b_int_1 = SizeT8{255U};
    b_int_2 = SizeT32{4294967295U};
    b_int_3 = SizeT16{65535U};
    b_int_4 = SizeT64{18446744073709551615ULL};

    test.IsEqual(b_int_1.Index(), 0U, __LINE__);
    test.IsEqual(b_int_2.Index(), 3U, __LINE__);
    test.IsEqual(b_int_3.Index(), 1U, __LINE__);
    test.IsEqual(b_int_4.Index(), 7U, __LINE__);

    test.IsEqual(SizeT8{b_int_1}, SizeT8{255U}, __LINE__);
    test.IsEqual(SizeT32{b_int_2}, SizeT32{4294967295U}, __LINE__);
    test.IsEqual(SizeT16{b_int_3}, SizeT16{65535U}, __LINE__);
    test.IsEqual(SizeT64{b_int_4}, SizeT64{18446744073709551615ULL}, __LINE__);

    test.IsEqual(SizeT32{b_int_4}, SizeT32{4294967295U}, __LINE__);
    test.IsEqual(SizeT16{b_int_4}, SizeT16{65535U}, __LINE__);
    test.IsEqual(SizeT8{b_int_4}, SizeT64{255U}, __LINE__);

    ///////////////////////////

    b_int_1 = b_int_4;
    b_int_3 = b_int_2;

    test.IsEqual(b_int_1.Index(), 7U, __LINE__);
    test.IsEqual(b_int_3.Index(), 3U, __LINE__);
    test.IsEqual(SizeT64{b_int_3}, SizeT64{4294967295U}, __LINE__);
    test.IsEqual(SizeT64{b_int_1}, SizeT64{18446744073709551615ULL}, __LINE__);

    b_int_1.Clear();
    b_int_3.Clear();

    test.IsEqual(b_int_1.Index(), 0U, __LINE__);
    test.IsEqual(b_int_3.Index(), 0U, __LINE__);
    test.IsEqual(SizeT64{b_int_3}, SizeT64{0}, __LINE__);
    test.IsEqual(SizeT64{b_int_1}, SizeT64{0}, __LINE__);

    b_int_1 = QUtility::Move(b_int_4);
    b_int_3 = QUtility::Move(b_int_2);

    test.IsEqual(b_int_1.Index(), 7U, __LINE__);
    test.IsEqual(b_int_3.Index(), 3U, __LINE__);
    test.IsEqual(SizeT64{b_int_3}, SizeT64{4294967295U}, __LINE__);
    test.IsEqual(SizeT64{b_int_1}, SizeT64{18446744073709551615ULL}, __LINE__);
    ///////////////////////////

    const BigInt_8_64 b_int_5{QUtility::Move(b_int_1)};
    const BigInt_8_64 b_int_6{QUtility::Move(b_int_3)};

    test.IsEqual(b_int_1.Index(), 0U, __LINE__);
    test.IsEqual(b_int_3.Index(), 0U, __LINE__);
    test.IsEqual(b_int_5.Index(), 7U, __LINE__);
    test.IsEqual(b_int_6.Index(), 3U, __LINE__);
    test.IsEqual(SizeT64{b_int_3}, SizeT64{0}, __LINE__);
    test.IsEqual(SizeT64{b_int_1}, SizeT64{0}, __LINE__);
    test.IsEqual(SizeT64{b_int_6}, SizeT64{4294967295U}, __LINE__);
    test.IsEqual(SizeT64{b_int_5}, SizeT64{18446744073709551615ULL}, __LINE__);

    ///////////////////////////

    const BigInt_8_64 b_int_7{b_int_5};
    const BigInt_8_64 b_int_8{b_int_6};

    test.IsEqual(b_int_5.Index(), 7U, __LINE__);
    test.IsEqual(b_int_6.Index(), 3U, __LINE__);
    test.IsEqual(b_int_7.Index(), 7U, __LINE__);
    test.IsEqual(b_int_8.Index(), 3U, __LINE__);
    test.IsEqual(SizeT64{b_int_8}, SizeT64{4294967295U}, __LINE__);
    test.IsEqual(SizeT64{b_int_7}, SizeT64{18446744073709551615ULL}, __LINE__);
    test.IsEqual(SizeT64{b_int_6}, SizeT64{4294967295U}, __LINE__);
    test.IsEqual(SizeT64{b_int_5}, SizeT64{18446744073709551615ULL}, __LINE__);
    test.IsEqual(b_int_5.Number(), SizeT8{255U}, __LINE__);
    ///////////////////////////

    const BigInt_8_64 b_int_9{};
    const BigInt_8_64 b_int_10{b_int_9};
    test.IsEqual(b_int_9.Index(), 0U, __LINE__);
    test.IsEqual(b_int_10.Index(), 0U, __LINE__);
    test.IsEqual(SizeT64{b_int_9}, SizeT64{0}, __LINE__);
    test.IsEqual(SizeT64{b_int_10}, SizeT64{0}, __LINE__);
    ///////////////////////////
    b_int_1 = SizeT8{255U};
    b_int_4 = SizeT64{18446744073709551615ULL};

    b_int_4 = b_int_1;
    test.IsEqual(SizeT64{b_int_4}, SizeT8{255U}, __LINE__);
    test.IsEqual(b_int_4.Number(), SizeT8{255U}, __LINE__);
    test.IsEqual(b_int_4.FindFirstBit(), SizeT32{0U}, __LINE__);
    test.IsEqual(b_int_4.FindLastBit(), SizeT32{7U}, __LINE__);

    b_int_4 <<= 56U;
    test.IsEqual(SizeT64{b_int_4}, SizeT64{18374686479671623680ULL}, __LINE__);
    test.IsEqual(b_int_4.FindFirstBit(), SizeT32{56U}, __LINE__);
    test.IsEqual(b_int_4.FindLastBit(), SizeT32{63U}, __LINE__);

    b_int_4 = SizeT64{18446744073709551615ULL};
    test.IsEqual(b_int_4.FindFirstBit(), SizeT32{0U}, __LINE__);
    b_int_4 <<= 32U;
    test.IsEqual(SizeT64{b_int_4}, SizeT64{18446744069414584320ULL}, __LINE__);

    b_int_4 = SizeT64{18374686479671623935ULL};
    test.IsEqual(b_int_4.Index(), 7U, __LINE__);
    b_int_4 <<= 32U;
    test.IsEqual(b_int_4.Index(), 4U, __LINE__);
    test.IsEqual(SizeT64{b_int_4}, SizeT64{1095216660480ULL}, __LINE__);
    test.IsEqual(b_int_4.Number(), SizeT8{0}, __LINE__);
    test.IsEqual(b_int_4.FindFirstBit(), SizeT32{32U}, __LINE__);
    test.IsEqual(b_int_4.FindLastBit(), SizeT32{39U}, __LINE__);

    b_int_4 = 0U;
    b_int_4 |= SizeT64{18374686479671623935ULL};
    test.IsEqual(SizeT64{b_int_4}, SizeT64{18374686479671623935ULL}, __LINE__);
    b_int_4.Clear();
    test.IsTrue(b_int_4.IsZero(), __LINE__);
    b_int_4 |= SizeT64{263882790666240ULL};
    b_int_4 |= SizeT64{158260954923008ULL};
    test.IsEqual(SizeT64{b_int_4}, SizeT64{281406257233920ULL}, __LINE__);
    b_int_4 &= SizeT64{17293839061777121520ULL};
    test.IsEqual(SizeT64{b_int_4}, SizeT64{16492674416640ULL}, __LINE__);

    b_int_4 &= SizeT8{1U};
    test.IsTrue(b_int_4.IsZero(), __LINE__);
    test.IsEqual(b_int_4.Index(), 0U, __LINE__);

    b_int_4.Storage()[5] = SizeT8{3U};
    b_int_4.SetIndex(5U);
    test.IsEqual(b_int_4.Index(), 5U, __LINE__);
    test.IsEqual(SizeT64{b_int_4}, SizeT64{3298534883328}, __LINE__);

    b_int_128 = 0x123456U;

    b_int_128 &= SizeT8{0xFF};
    b_int_128 |= SizeT32{0x100000};

    test.IsEqual(SizeT64{b_int_128}, SizeT64{0x100056}, __LINE__);

    BigInt<SizeT64, 128U> b_int_64_128{};

    b_int_64_128.Storage()[0] = 0x1234U;
    b_int_64_128.Storage()[1] = 0x5678U;
    b_int_64_128.SetIndex(1U);

    b_int_64_128 &= SizeT32{0xFFFFU};

    test.IsEqual(b_int_64_128.Storage()[0], SizeT64{0x1234}, __LINE__);
    test.IsEqual(b_int_64_128.Storage()[1], SizeT64{0}, __LINE__);
    test.IsEqual(b_int_64_128.Index(), 0U, __LINE__);
}

static void TestBigInt3(QTest &test) {
    BigInt_64_128 b_int_1{};

    test.IsTrue(b_int_1.IsZero(), __LINE__);
    test.IsFalse(b_int_1.IsNotZero(), __LINE__);

    b_int_1 = 18446744073709551615ULL;
    test.IsFalse(b_int_1.IsZero(), __LINE__);
    test.IsTrue(b_int_1.IsNotZero(), __LINE__);
    test.IsFalse(b_int_1.IsMultiLimb(), __LINE__);
    b_int_1 <<= 64U;
    test.IsTrue(b_int_1.IsMultiLimb(), __LINE__);
    b_int_1 |= 18446744073709551615ULL;
    test.IsTrue(b_int_1.IsMultiLimb(), __LINE__);

    test.IsEqual(b_int_1.Index(), 1U, __LINE__);
    test.IsEqual(SizeT8{b_int_1}, SizeT8{255U}, __LINE__);
    test.IsEqual(SizeT16{b_int_1}, SizeT16{65535U}, __LINE__);
    test.IsEqual(SizeT32{b_int_1}, SizeT32{4294967295U}, __LINE__);
    test.IsEqual(SizeT64{b_int_1}, SizeT64{18446744073709551615ULL}, __LINE__);

    const SizeT64 *s_64 = b_int_1.Storage();
    test.IsEqual(SizeT64{s_64[0]}, SizeT64{18446744073709551615ULL}, __LINE__);
    test.IsEqual(SizeT64{s_64[1]}, SizeT64{18446744073709551615ULL}, __LINE__);

    b_int_1 >>= 96U;
    test.IsEqual(b_int_1.Index(), 0U, __LINE__);
    b_int_1 <<= 32U;
    test.IsEqual(b_int_1.Index(), 0U, __LINE__);
    b_int_1 |= SizeT32{4294967295U};
    test.IsEqual(b_int_1.Index(), 0U, __LINE__);
    b_int_1 <<= 64U;
    test.IsEqual(b_int_1.Index(), 1U, __LINE__);
    b_int_1 |= 18446744073709551615ULL;
    test.IsEqual(b_int_1.Index(), 1U, __LINE__);
    test.IsEqual(SizeT64{s_64[0]}, SizeT64{18446744073709551615ULL}, __LINE__);
    test.IsEqual(SizeT64{s_64[1]}, SizeT64{18446744073709551615ULL}, __LINE__);

    b_int_1 >>= 128U;
    test.IsEqual(b_int_1.Index(), 0U, __LINE__);
    test.IsEqual(SizeT64{s_64[0]}, SizeT64{0}, __LINE__);
    test.IsEqual(SizeT64{s_64[1]}, SizeT64{0}, __LINE__);
    test.IsTrue(b_int_1.IsZero(), __LINE__);
    test.IsFalse(b_int_1.IsNotZero(), __LINE__);

    b_int_1 = 18446744073709551615ULL;
    b_int_1 <<= 96U;
    test.IsEqual(b_int_1.Index(), 1U, __LINE__);
    test.IsEqual(SizeT64{s_64[0]}, SizeT64{0}, __LINE__);
    test.IsEqual(SizeT64{s_64[1]}, SizeT64{18446744069414584320ULL}, __LINE__);
    b_int_1 >>= 96U;
    test.IsEqual(b_int_1.Index(), 0U, __LINE__);
    test.IsEqual(SizeT64{s_64[0]}, SizeT64{4294967295ULL}, __LINE__);
    test.IsEqual(SizeT64{s_64[1]}, SizeT64{0}, __LINE__);
    test.IsFalse(b_int_1.IsZero(), __LINE__);
    test.IsTrue(b_int_1.IsNotZero(), __LINE__);

    b_int_1 = 18446744073709551615ULL;
    b_int_1 <<= 32U;
    b_int_1 >>= 16U;
    test.IsEqual(b_int_1.Index(), 1U, __LINE__);
    test.IsEqual(SizeT64{s_64[0]}, SizeT64{18446744073709486080ULL}, __LINE__);
    test.IsEqual(SizeT64{s_64[1]}, SizeT64{65535ULL}, __LINE__);

    b_int_1 = 18446744073709551615ULL;
    b_int_1 <<= 64U;
    b_int_1 |= 18446744073709551615ULL;
    b_int_1 >>= 96U;
    test.IsEqual(b_int_1.Index(), 0U, __LINE__);
    test.IsEqual(SizeT64{s_64[0]}, SizeT64{4294967295ULL}, __LINE__);
    test.IsEqual(SizeT64{s_64[1]}, SizeT64{0}, __LINE__);
    b_int_1 >>= 16U;
    test.IsEqual(SizeT64{s_64[0]}, SizeT64{65535ULL}, __LINE__);
    b_int_1 >>= 13U;
    test.IsEqual(SizeT64{s_64[0]}, SizeT64{7ULL}, __LINE__);
    b_int_1 >>= 2U;
    test.IsEqual(SizeT64{s_64[0]}, SizeT64{1ULL}, __LINE__);
    b_int_1 >>= 1U;
    test.IsEqual(SizeT64{s_64[0]}, SizeT64{0}, __LINE__);
    test.IsTrue(b_int_1.IsZero(), __LINE__);
    test.IsFalse(b_int_1.IsNotZero(), __LINE__);

    b_int_1 = 18446744073709551615ULL;
    b_int_1 <<= 128U;
    test.IsEqual(b_int_1.Index(), 0U, __LINE__);
    test.IsEqual(SizeT64{s_64[0]}, SizeT64{0}, __LINE__);
    test.IsEqual(SizeT64{s_64[1]}, SizeT64{0}, __LINE__);

    b_int_1 = 18446744073709551615ULL;
    b_int_1 <<= 64U;
    b_int_1 |= 18446744073709551615ULL;
    b_int_1 <<= 96U;
    test.IsEqual(b_int_1.Index(), 1U, __LINE__);
    test.IsEqual(SizeT64{s_64[0]}, SizeT64{0}, __LINE__);
    test.IsEqual(SizeT64{s_64[1]}, SizeT64{18446744069414584320ULL}, __LINE__);

    b_int_1 = 18446744073709551615ULL;
    b_int_1 <<= 64U;
    b_int_1 |= 18446744073709551615ULL;
    b_int_1 <<= 65U;
    test.IsEqual(SizeT64{s_64[1]}, SizeT64{18446744073709551614ULL}, __LINE__);
    b_int_1 >>= 64U;
    b_int_1 &= 65535ULL;
    test.IsEqual(SizeT64{s_64[0]}, SizeT64{65534ULL}, __LINE__);

    b_int_1 = 18446744073709551615ULL;
    b_int_1 <<= 64U;
    test.IsEqual(b_int_1.FindFirstBit(), SizeT32{64}, __LINE__);

    b_int_1 = 9223372036854775808ULL;
    b_int_1 <<= 64U;
    test.IsEqual(b_int_1.FindFirstBit(), SizeT32{127}, __LINE__);
}

static void TestBigInt4(QTest &test) {
    BigInt_32_128 b_int{};

    b_int = 9U;

    test.IsEqual(b_int.Index(), 0U, __LINE__);
    test.IsTrue(b_int == 9U, __LINE__);
    test.IsFalse(b_int != 9U, __LINE__);
    test.IsTrue(b_int >= 9U, __LINE__);
    test.IsTrue(b_int <= 9U, __LINE__);

    test.IsTrue(b_int > 8U, __LINE__);
    test.IsFalse(b_int < 8U, __LINE__);
    test.IsTrue(b_int >= 8U, __LINE__);
    test.IsFalse(b_int <= 8U, __LINE__);

    test.IsFalse(b_int > 10U, __LINE__);
    test.IsTrue(b_int < 10U, __LINE__);
    test.IsFalse(b_int >= 10U, __LINE__);
    test.IsTrue(b_int <= 10U, __LINE__);
    //*****
    test.IsTrue(9U == b_int, __LINE__);
    test.IsFalse(9U != b_int, __LINE__);
    test.IsTrue(9U >= b_int, __LINE__);
    test.IsTrue(9U <= b_int, __LINE__);

    test.IsFalse(8U > b_int, __LINE__);
    test.IsTrue(8U < b_int, __LINE__);
    test.IsFalse(8U >= b_int, __LINE__);
    test.IsTrue(8U <= b_int, __LINE__);

    test.IsTrue(10U > b_int, __LINE__);
    test.IsFalse(10U < b_int, __LINE__);
    test.IsTrue(10U >= b_int, __LINE__);
    test.IsFalse(10U <= b_int, __LINE__);

    b_int = 38654705673ULL;
    test.IsEqual(b_int.Index(), 1U, __LINE__);

    test.IsFalse(b_int == 9U, __LINE__);
    test.IsTrue(b_int != 9U, __LINE__);
    test.IsTrue(b_int >= 9U, __LINE__);
    test.IsFalse(b_int <= 9U, __LINE__);

    test.IsTrue(b_int > 8U, __LINE__);
    test.IsFalse(b_int < 8U, __LINE__);
    test.IsTrue(b_int >= 8U, __LINE__);
    test.IsFalse(b_int <= 8U, __LINE__);

    test.IsTrue(b_int > 10U, __LINE__);
    test.IsFalse(b_int < 10U, __LINE__);
    test.IsTrue(b_int >= 10U, __LINE__);
    test.IsFalse(b_int <= 10U, __LINE__);
    //*****
    test.IsFalse(9U == b_int, __LINE__);
    test.IsTrue(9U != b_int, __LINE__);
    test.IsFalse(9U >= b_int, __LINE__);
    test.IsTrue(9U <= b_int, __LINE__);

    test.IsFalse(8U > b_int, __LINE__);
    test.IsTrue(8U < b_int, __LINE__);
    test.IsFalse(8U >= b_int, __LINE__);
    test.IsTrue(8U <= b_int, __LINE__);

    test.IsFalse(10U > b_int, __LINE__);
    test.IsTrue(10U < b_int, __LINE__);
    test.IsFalse(10U >= b_int, __LINE__);
    test.IsTrue(10U <= b_int, __LINE__);

    //////////////////////////////////////////
    b_int.Clear();
    b_int += SizeT16(10);

    test.IsTrue(b_int == 10U, __LINE__);

    b_int -= SizeT16(2);
    test.IsTrue(b_int == 8U, __LINE__);

    b_int += SizeT32(8388608);
    test.IsTrue(b_int == 8388616U, __LINE__);

    b_int -= SizeT32(8388600U);
    test.IsTrue(b_int == 16U, __LINE__);

    /******************** */
    b_int -= SizeT32(17U);
    test.IsEqual(b_int.Index(), 3U, __LINE__);
    test.IsEqual(b_int.Storage()[0], SizeT32{4294967295U}, __LINE__);
    test.IsEqual(b_int.Storage()[1], SizeT32{4294967295U}, __LINE__);
    test.IsEqual(b_int.Storage()[2], SizeT32{4294967295U}, __LINE__);
    test.IsEqual(b_int.Storage()[3], SizeT32{4294967295U}, __LINE__);

    b_int += SizeT32(1U);
    test.IsEqual(b_int.Index(), 0U, __LINE__);

    b_int -= SizeT64(18446744073709551615ULL);
    test.IsEqual(b_int.Index(), 3U, __LINE__);
    test.IsEqual(b_int.Storage()[0], SizeT32{1U}, __LINE__);
    test.IsEqual(b_int.Storage()[1], SizeT32{0U}, __LINE__);
    test.IsEqual(b_int.Storage()[2], SizeT32{4294967295U}, __LINE__);
    test.IsEqual(b_int.Storage()[3], SizeT32{4294967295U}, __LINE__);
    /******************** */

    b_int = 18446744073709551615ULL;
    b_int += 18446744073709551615ULL;
    test.IsEqual(b_int.Storage()[0], SizeT32(4294967294U), __LINE__);

    b_int += 18446744073709551615ULL;

    test.IsEqual(b_int.Index(), 2U, __LINE__);
    test.IsEqual(b_int.Storage()[0], SizeT32(4294967293U), __LINE__);
    test.IsEqual(b_int.Storage()[1], SizeT32(4294967295U), __LINE__);
    test.IsEqual(b_int.Storage()[2], SizeT32{2U}, __LINE__);
    test.IsEqual(b_int.Storage()[3], SizeT32{0U}, __LINE__);

    b_int -= 18446744073709551613ULL;
    test.IsEqual(b_int.Index(), 2U, __LINE__);
    test.IsEqual(b_int.Storage()[0], SizeT32{0U}, __LINE__);
    test.IsEqual(b_int.Storage()[1], SizeT32{0U}, __LINE__);
    test.IsEqual(b_int.Storage()[2], SizeT32{2U}, __LINE__);
    test.IsEqual(b_int.Storage()[3], SizeT32{0U}, __LINE__);

    b_int -= 1ULL;
    test.IsEqual(b_int.Index(), 2U, __LINE__);
    test.IsEqual(b_int.Storage()[0], SizeT32{4294967295U}, __LINE__);
    test.IsEqual(b_int.Storage()[1], SizeT32{4294967295U}, __LINE__);
    test.IsEqual(b_int.Storage()[2], SizeT32{1U}, __LINE__);
    test.IsEqual(b_int.Storage()[3], SizeT32{0U}, __LINE__);

    //////////////////
    b_int.Storage()[0] = SizeT32{4294967295U};
    b_int.Storage()[1] = SizeT32{4294967295U};
    b_int.Storage()[2] = SizeT32{4294967295U};
    b_int.Storage()[3] = SizeT32{4294967295U};
    b_int.SetIndex(3);
    b_int += 1ULL;

    test.IsEqual(b_int.Index(), 0U, __LINE__);
    test.IsEqual(b_int.Storage()[0], SizeT32{0U}, __LINE__);
    test.IsEqual(b_int.Storage()[1], SizeT32{0U}, __LINE__);
    test.IsEqual(b_int.Storage()[2], SizeT32{0U}, __LINE__);
    test.IsEqual(b_int.Storage()[3], SizeT32{0U}, __LINE__);

    b_int.Storage()[0] = SizeT32{4294967295U};
    b_int.Storage()[1] = SizeT32{4294967295U};
    b_int.Storage()[2] = SizeT32{4294967295U};
    b_int.Storage()[3] = SizeT32{4294967295U};
    b_int.SetIndex(3);
    b_int += 10ULL;

    test.IsEqual(b_int.Index(), 0U, __LINE__);
    test.IsEqual(b_int.Storage()[0], SizeT32{9U}, __LINE__);
    test.IsEqual(b_int.Storage()[1], SizeT32{0U}, __LINE__);
    test.IsEqual(b_int.Storage()[2], SizeT32{0U}, __LINE__);
    test.IsEqual(b_int.Storage()[3], SizeT32{0U}, __LINE__);

    b_int.Storage()[0] = SizeT32{4294967295U};
    b_int.Storage()[1] = SizeT32{4294967295U};
    b_int.Storage()[2] = SizeT32{4294967295U};
    b_int.Storage()[3] = SizeT32{4294967295U};
    b_int.SetIndex(3);
    b_int += SizeT64(18446744073709551615ULL);

    test.IsEqual(b_int.Index(), 1U, __LINE__);
    test.IsEqual(b_int.Storage()[0], SizeT32{4294967294U}, __LINE__);
    test.IsEqual(b_int.Storage()[1], SizeT32{4294967295U}, __LINE__);
    test.IsEqual(b_int.Storage()[2], SizeT32{0U}, __LINE__);
    test.IsEqual(b_int.Storage()[3], SizeT32{0U}, __LINE__);
}

static void TestBigInt5(QTest &test) {
    BigInt_8_64 b_int{};

    b_int.Add(SizeT8{10});
    test.IsEqual(b_int.Number(), SizeT32{10}, __LINE__);

    b_int.Add(SizeT8{10}, 1U);
    test.IsEqual(b_int.Index(), 1U, __LINE__);
    test.IsEqual(SizeT64(b_int), SizeT64{2570ULL}, __LINE__);

    b_int.Add(SizeT8{1}, 7U);
    test.IsEqual(b_int.Index(), 7U, __LINE__);
    test.IsEqual(SizeT64(b_int), SizeT64{72057594037930506ULL}, __LINE__);

    b_int.Subtract(SizeT8{1});
    test.IsEqual(b_int.Index(), 7U, __LINE__);
    test.IsEqual(SizeT64(b_int), SizeT64{72057594037930505ULL}, __LINE__);

    b_int.Subtract(SizeT8{9});
    test.IsEqual(b_int.Index(), 7U, __LINE__);
    test.IsEqual(SizeT64(b_int), SizeT64{72057594037930496ULL}, __LINE__);

    b_int.Subtract(SizeT8{1}, 7U);
    test.IsEqual(b_int.Index(), 1U, __LINE__);
    test.IsEqual(SizeT64(b_int), SizeT64{2560ULL}, __LINE__);

    b_int.Subtract(SizeT8{8}, 1U);
    test.IsEqual(b_int.Index(), 1U, __LINE__);
    test.IsEqual(SizeT64(b_int), SizeT64{512ULL}, __LINE__);

    b_int.Add(SizeT8{1}, 0U);
    test.IsEqual(b_int.Index(), 1U, __LINE__);
    test.IsEqual(SizeT64(b_int), SizeT64{513ULL}, __LINE__);

    b_int.Subtract(SizeT8{2}, 1U);
    test.IsEqual(b_int.Index(), 0U, __LINE__);
    test.IsEqual(SizeT64(b_int), SizeT64{1ULL}, __LINE__);

    b_int = 9223372036854775808ULL;
    test.IsEqual(SizeT64(b_int), SizeT64{9223372036854775808ULL}, __LINE__);
    b_int -= 1U;
    test.IsEqual(SizeT64(b_int), SizeT64{9223372036854775807ULL}, __LINE__);
    b_int -= 281474976710655ULL;
    test.IsEqual(SizeT64(b_int), SizeT64{9223090561878065152ULL}, __LINE__);

    b_int -= 65280U;
    test.IsEqual(SizeT64(b_int), SizeT64{9223090561877999872ULL}, __LINE__);

    b_int -= 4611686018427355136ULL;
    test.IsEqual(SizeT64(b_int), SizeT64{4611404543450644736ULL}, __LINE__);

    b_int -= 4611404543450644736ULL;
    test.IsEqual(b_int.Index(), SizeT32{0}, __LINE__);
    test.IsEqual(SizeT64(b_int), SizeT64{0}, __LINE__);
    test.IsTrue(b_int.IsZero(), __LINE__);
}

static void TestBigInt6(QTest &test, StringStream<char> &stream) {
    BigInt_8_128   b_int_8_128;
    BigInt_16_128  b_int_16_128;
    BigInt_32_1024 b_int_32_1024;
    BigInt_64_1024 b_int_64_1024;

    b_int_8_128   = 1U;
    b_int_16_128  = 1U;
    b_int_32_1024 = 1U;
    b_int_64_1024 = 1U;

    //////////////////////////////////////

    for (SizeT32 i = 0; i < 38; i++) {
        b_int_8_128 *= 10U;
    }

    BigIntToStream(stream, b_int_8_128);

    test.IsEqual(b_int_8_128.Index(), 15U, __LINE__);
    test.IsEqual(stream, "100000000000000000000000000000000000000", __LINE__);

    for (SizeT32 i = 0; i < 38; i++) {
        b_int_8_128 /= 10U;
    }

    test.IsEqual(b_int_8_128.Index(), 0U, __LINE__);
    test.IsEqual(SizeT32(b_int_8_128), 1U, __LINE__);

    //////////////////////////////////////

    for (SizeT32 i = 0; i < 55; i++) {
        b_int_8_128 *= 5U;
    }

    BigIntToStream(stream, b_int_8_128);

    test.IsEqual(b_int_8_128.Index(), 15U, __LINE__);
    test.IsEqual(stream, "277555756156289135105907917022705078125", __LINE__);

    for (SizeT32 i = 0; i < 55; i++) {
        b_int_8_128 /= 5U;
    }

    test.IsEqual(b_int_8_128.Index(), 0U, __LINE__);
    test.IsEqual(SizeT32(b_int_8_128), 1U, __LINE__);

    //////////////////////////////////////

    for (SizeT32 i = 0; i < 80; i++) {
        b_int_8_128 *= 3U;
    }

    BigIntToStream(stream, b_int_8_128);

    test.IsEqual(b_int_8_128.Index(), 15U, __LINE__);
    test.IsEqual(stream, "147808829414345923316083210206383297601", __LINE__);

    for (SizeT32 i = 0; i < 80; i++) {
        b_int_8_128 /= 3U;
    }

    test.IsEqual(b_int_8_128.Index(), 0U, __LINE__);
    test.IsEqual(SizeT32(b_int_8_128), 1U, __LINE__);

    //////////////////////////////////////

    for (SizeT32 i = 0; i < 45; i++) {
        b_int_8_128 *= 7U;
    }

    BigIntToStream(stream, b_int_8_128);

    test.IsEqual(b_int_8_128.Index(), 15U, __LINE__);
    test.IsEqual(stream, "107006904423598033356356300384937784807", __LINE__);

    for (SizeT32 i = 0; i < 45; i++) {
        b_int_8_128 /= 7U;
    }

    test.IsEqual(b_int_8_128.Index(), 0U, __LINE__);
    test.IsEqual(SizeT32(b_int_8_128), 1U, __LINE__);

    /*************************/

    for (SizeT32 i = 0; i < 38; i++) {
        b_int_16_128 *= 10U;
    }

    BigIntToStream(stream, b_int_16_128);

    test.IsEqual(b_int_16_128.Index(), 7U, __LINE__);
    test.IsEqual(stream, "100000000000000000000000000000000000000", __LINE__);

    for (SizeT32 i = 0; i < 38; i++) {
        b_int_16_128 /= 10U;
    }

    test.IsEqual(b_int_16_128.Index(), 0U, __LINE__);
    test.IsEqual(SizeT32(b_int_16_128), 1U, __LINE__);

    //////////////////////////////////////

    for (SizeT32 i = 0; i < 55; i++) {
        b_int_16_128 *= 5U;
    }

    BigIntToStream(stream, b_int_16_128);

    test.IsEqual(b_int_16_128.Index(), 7U, __LINE__);
    test.IsEqual(stream, "277555756156289135105907917022705078125", __LINE__);

    for (SizeT32 i = 0; i < 55; i++) {
        b_int_16_128 /= 5U;
    }

    test.IsEqual(b_int_16_128.Index(), 0U, __LINE__);
    test.IsEqual(SizeT32(b_int_16_128), 1U, __LINE__);

    //////////////////////////////////////

    for (SizeT32 i = 0; i < 80; i++) {
        b_int_16_128 *= 3U;
    }

    BigIntToStream(stream, b_int_16_128);

    test.IsEqual(b_int_16_128.Index(), 7U, __LINE__);
    test.IsEqual(stream, "147808829414345923316083210206383297601", __LINE__);

    for (SizeT32 i = 0; i < 80; i++) {
        b_int_16_128 /= 3U;
    }

    test.IsEqual(b_int_16_128.Index(), 0U, __LINE__);
    test.IsEqual(SizeT32(b_int_16_128), 1U, __LINE__);

    //////////////////////////////////////

    for (SizeT32 i = 0; i < 45; i++) {
        b_int_16_128 *= 7U;
    }

    BigIntToStream(stream, b_int_16_128);

    test.IsEqual(b_int_16_128.Index(), 7U, __LINE__);
    test.IsEqual(stream, "107006904423598033356356300384937784807", __LINE__);

    for (SizeT32 i = 0; i < 45; i++) {
        b_int_16_128 /= 7U;
    }

    test.IsEqual(b_int_16_128.Index(), 0U, __LINE__);
    test.IsEqual(SizeT32(b_int_16_128), 1U, __LINE__);

    /*************************/

    for (SizeT32 i = 0; i < 38; i++) {
        b_int_32_1024 *= 10U;
    }

    BigIntToStream(stream, b_int_32_1024);

    test.IsEqual(b_int_32_1024.Index(), 3U, __LINE__);
    test.IsEqual(stream, "100000000000000000000000000000000000000", __LINE__);

    for (SizeT32 i = 0; i < 38; i++) {
        b_int_32_1024 /= 10U;
    }

    test.IsEqual(b_int_32_1024.Index(), 0U, __LINE__);
    test.IsEqual(SizeT32(b_int_32_1024), 1U, __LINE__);

    //////////////////////////////////////

    for (SizeT32 i = 0; i < 55; i++) {
        b_int_32_1024 *= 5U;
    }

    BigIntToStream(stream, b_int_32_1024);

    test.IsEqual(b_int_32_1024.Index(), 3U, __LINE__);
    test.IsEqual(stream, "277555756156289135105907917022705078125", __LINE__);

    for (SizeT32 i = 0; i < 55; i++) {
        b_int_32_1024 /= 5U;
    }

    test.IsEqual(b_int_32_1024.Index(), 0U, __LINE__);
    test.IsEqual(SizeT32(b_int_32_1024), 1U, __LINE__);

    //////////////////////////////////////

    for (SizeT32 i = 0; i < 80; i++) {
        b_int_32_1024 *= 3U;
    }

    BigIntToStream(stream, b_int_32_1024);

    test.IsEqual(b_int_32_1024.Index(), 3U, __LINE__);
    test.IsEqual(stream, "147808829414345923316083210206383297601", __LINE__);

    for (SizeT32 i = 0; i < 80; i++) {
        b_int_32_1024 /= 3U;
    }

    test.IsEqual(b_int_32_1024.Index(), 0U, __LINE__);
    test.IsEqual(SizeT32(b_int_32_1024), 1U, __LINE__);

    //////////////////////////////////////

    for (SizeT32 i = 0; i < 45; i++) {
        b_int_32_1024 *= 7U;
    }

    BigIntToStream(stream, b_int_32_1024);

    test.IsEqual(b_int_32_1024.Index(), 3U, __LINE__);
    test.IsEqual(stream, "107006904423598033356356300384937784807", __LINE__);

    for (SizeT32 i = 0; i < 45; i++) {
        b_int_32_1024 /= 7U;
    }

    test.IsEqual(b_int_32_1024.Index(), 0U, __LINE__);
    test.IsEqual(SizeT32(b_int_32_1024), 1U, __LINE__);

    /*************************/

    for (SizeT32 i = 0; i < 38; i++) {
        b_int_64_1024 *= 10U;
    }

    BigIntToStream(stream, b_int_64_1024);

    test.IsEqual(b_int_64_1024.Index(), 1U, __LINE__);
    test.IsEqual(stream, "100000000000000000000000000000000000000", __LINE__);

    for (SizeT32 i = 0; i < 38; i++) {
        b_int_64_1024 /= 10U;
    }

    test.IsEqual(b_int_64_1024.Index(), 0U, __LINE__);
    test.IsEqual(SizeT32(b_int_64_1024), 1U, __LINE__);

    //////////////////////////////////////

    for (SizeT32 i = 0; i < 55; i++) {
        b_int_64_1024 *= 5U;
    }

    BigIntToStream(stream, b_int_64_1024);

    test.IsEqual(b_int_64_1024.Index(), 1U, __LINE__);
    test.IsEqual(stream, "277555756156289135105907917022705078125", __LINE__);

    for (SizeT32 i = 0; i < 55; i++) {
        b_int_64_1024 /= 5U;
    }

    test.IsEqual(b_int_64_1024.Index(), 0U, __LINE__);
    test.IsEqual(SizeT32(b_int_64_1024), 1U, __LINE__);

    //////////////////////////////////////

    for (SizeT32 i = 0; i < 80; i++) {
        b_int_64_1024 *= 3U;
    }

    BigIntToStream(stream, b_int_64_1024);

    test.IsEqual(b_int_64_1024.Index(), 1U, __LINE__);
    test.IsEqual(stream, "147808829414345923316083210206383297601", __LINE__);

    for (SizeT32 i = 0; i < 80; i++) {
        b_int_64_1024 /= 3U;
    }

    test.IsEqual(b_int_64_1024.Index(), 0U, __LINE__);
    test.IsEqual(SizeT32(b_int_64_1024), 1U, __LINE__);

    //////////////////////////////////////

    for (SizeT32 i = 0; i < 45; i++) {
        b_int_64_1024 *= 7U;
    }

    BigIntToStream(stream, b_int_64_1024);

    test.IsEqual(b_int_64_1024.Index(), 1U, __LINE__);
    test.IsEqual(stream, "107006904423598033356356300384937784807", __LINE__);

    for (SizeT32 i = 0; i < 45; i++) {
        b_int_64_1024 /= 7U;
    }

    test.IsEqual(b_int_64_1024.Index(), 0U, __LINE__);
    test.IsEqual(SizeT32(b_int_64_1024), 1U, __LINE__);
}

static void TestBigInt7(QTest &test, StringStream<char> &stream) {
    BigInt_64_1024 b_int_64_1024{1U};

    for (SizeT32 i = 0; i < 16; i++) {
        b_int_64_1024.Multiply(18446744073709551615UL);
    }

    BigIntToStream(stream, b_int_64_1024);

    test.IsEqual(b_int_64_1024.Index(), 15U, __LINE__);
    test.IsEqual(
        stream,
        "179769313486231590617005494896502488139538923424507473845653439431848569886227202866765261632299351819569917639009010788373365912036255753178371299382143631760131695224907130882552454362167933328609537509415576609030163673758148226168953269623548572115351901405836315903312675793605327103910016259918212890625",
        __LINE__);

    ////////////////////////////

    for (SizeT32 i = 0; i < 15; i++) {
        b_int_64_1024.Divide(18446744073709551615UL);
    }

    BigIntToStream(stream, b_int_64_1024);

    test.IsEqual(b_int_64_1024.Index(), 0U, __LINE__);
    test.IsEqual(stream, "18446744073709551615", __LINE__);

    ////////////////////////////
    b_int_64_1024 = 1U;

    for (SizeT32 i = 0; i < 16; i++) {
        b_int_64_1024.Multiply(7450580596923828125UL);
    }

    BigIntToStream(stream, b_int_64_1024);

    test.IsEqual(b_int_64_1024.Index(), 15U, __LINE__);
    test.IsEqual(
        stream,
        "90165806814313825983973933227508139041490368359926875342795693812529005764464055301218345628050495798421500774741975300465031443140291383385712235482720436807778572320717638422232867180676543016238356187158612124626088658407772165881848454717422232232161596041965234693549291478120721876621246337890625",
        __LINE__);
    ////////////////////////////

    for (SizeT32 i = 0; i < 16; i++) {
        b_int_64_1024.Divide(7450580596923828125UL);
    }

    BigIntToStream(stream, b_int_64_1024);

    test.IsEqual(b_int_64_1024.Index(), 0U, __LINE__);
    test.IsEqual(stream, "1", __LINE__);
}

static void TestBigInt8(QTest &test, StringStream<char> &stream) {
    BigInt_64_1024 b_int{};

    b_int = 0xFFFFFFFFFFFFFFFF;
    b_int <<= 64U;
    b_int |= 0xFFFFFFFFFFFFFFFF;
    b_int <<= 64U;
    b_int |= 0xFFFFFFFFFFFFFFFF;
    b_int <<= 64U;
    b_int |= 0xFFFFFFFFFFFFFFFF;
    b_int <<= 64U;
    b_int |= 0xFFFFFFFFFFFFFFFF;
    b_int <<= 64U;
    b_int |= 0xFFFFFFFFFFFFFFFF;
    b_int <<= 64U;
    b_int |= 0xFFFFFFFFFFFFFFFF;
    b_int <<= 64U;
    b_int |= 0xFFFFFFFFFFFFFFFF;
    b_int <<= 64U;
    b_int |= 0xFFFFFFFFFFFFFFFF;
    b_int <<= 64U;
    b_int |= 0xFFFFFFFFFFFFFFFF;
    b_int <<= 64U;
    b_int |= 0xFFFFFFFFFFFFFFFF;
    b_int <<= 64U;
    b_int |= 0xFFFFFFFFFFFFFFFF;
    b_int <<= 64U;
    b_int |= 0xFFFFFFFFFFFFFFFF;
    b_int <<= 64U;
    b_int |= 0xFFFFFFFFFFFFFFFF;
    b_int <<= 64U;
    b_int |= 0xFFFFFFFFFFFFFFFF;
    b_int <<= 64U;
    b_int |= 0xFFFFFFFFFFFFFFFF;

    BigIntToStream(stream, b_int);

    test.IsEqual(b_int.Index(), 15U, __LINE__);
    test.IsEqual(
        stream,
        "179769313486231590772930519078902473361797697894230657273430081157732675805500963132708477322407536021120113879871393357658789768814416622492847430639474124377767893424865485276302219601246094119453082952085005768838150682342462881473913110540827237163350510684586298239947245938479716304835356329624224137215",
        __LINE__);
}

static void TestBigInt9(QTest &test, StringStream<char> &stream) {
    BigInt_64_1024 b_int{};
    BigInt_8_64    b_int_a{};
    BigInt_8_64    b_int_b{};
    BigInt_8_128   b_int_c{};

    b_int.SetIndex(b_int.MaxIndex());
    test.IsEqual(b_int.Index(), SizeT64{15}, __LINE__);

    b_int.Normalize();
    test.IsEqual(b_int.Index(), SizeT64{0}, __LINE__);

    b_int = 0xFFFFFFFFFFFFFFFF;
    b_int <<= 64U;
    b_int |= 0xFFFFFFFFFFFFFFFF;
    b_int <<= 64U;

    b_int.SetIndex(b_int.MaxIndex());
    b_int.Normalize();
    test.IsEqual(b_int.Index(), SizeT64{2}, __LINE__);

    b_int_a = 144115188075855871ULL;
    b_int_b = 256U;

    b_int_b.Multiply(b_int_c, b_int_a);
    BigIntToStream(stream, b_int_c);

    test.IsEqual(stream, "36893488147419102976", __LINE__);

    b_int_a = 18446744073709551615ULL;

    b_int_c = 255U;
    b_int_c <<= 8U;
    b_int_c |= 255U;
    b_int_c <<= 8U;
    b_int_c |= 255U;
    b_int_c <<= 8U;
    b_int_c |= 255U;
    b_int_c <<= 8U;
    b_int_c |= 255U;
    b_int_c <<= 8U;
    b_int_c |= 255U;
    b_int_c <<= 8U;
    b_int_c |= 255U;
    b_int_c <<= 8U;
    b_int_c |= 255U;

    test.IsEqual(b_int_a.Index(), 7U, __LINE__);
    test.IsEqual(b_int_c.MaxIndex(), 15U, __LINE__);
    test.IsEqual(b_int_c.Index(), 7U, __LINE__);
    test.IsEqual(b_int_c.MaxIndex(), 15U, __LINE__);

    BigIntToStream(stream, b_int_c);
    test.IsEqual(stream, "18446744073709551615", __LINE__);

    b_int_b.Copy(b_int_c);

    b_int_a.Multiply(b_int_c, b_int_b);

    test.IsEqual(b_int_c.MaxIndex(), 15U, __LINE__);
    test.IsEqual(b_int_c.Index(), 15U, __LINE__);

    BigIntToStream(stream, b_int_c);
    test.IsEqual(stream, "340282366920938463426481119284349108225", __LINE__);

    b_int_a = 9205322385119247870ULL;

    b_int_a.Multiply(b_int_c, b_int_b);

    test.IsEqual(b_int_c.MaxIndex(), 15U, __LINE__);
    test.IsEqual(b_int_c.Index(), 15U, __LINE__);

    BigIntToStream(stream, b_int_c);

    test.IsEqual(stream, "169808226154284360409097388803743810050", __LINE__);

    b_int_b.Multiply(b_int_c, b_int_a);

    BigIntToStream(stream, b_int_c);

    test.IsEqual(stream, "169808226154284360409097388803743810050", __LINE__);

    b_int_b = 127U;
    b_int_b <<= 8U;
    b_int_b |= 191U;
    b_int_b <<= 8U;
    b_int_b |= 223U;
    b_int_b <<= 8U;
    b_int_b |= 239U;
    b_int_b <<= 8U;
    b_int_b |= 231U;
    b_int_b <<= 8U;
    b_int_b |= 123U;
    b_int_b <<= 8U;
    b_int_b |= 47U;
    b_int_b <<= 8U;
    b_int_b |= 88U;

    b_int_b.Multiply(b_int_c, b_int_a);
    BigIntToStream(stream, b_int_c);

    test.IsEqual(stream, "84737960211428776666119659056051974480", __LINE__);

    b_int_b = 127U;

    b_int_b.Multiply(b_int_c, b_int_a);
    BigIntToStream(stream, b_int_c);

    test.IsEqual(stream, "1169075942910144479490", __LINE__);

    b_int_b <<= 8U;
    b_int_b |= 191U;

    b_int_b.Multiply(b_int_c, b_int_a);
    BigIntToStream(stream, b_int_c);

    test.IsEqual(stream, "301041657960554763092610", __LINE__);

    b_int_b <<= 8U;
    b_int_b |= 223U;

    b_int_a.Multiply(b_int_c, b_int_b);
    BigIntToStream(stream, b_int_c);

    test.IsEqual(stream, "77068717224793900943983170", __LINE__);

    b_int_b <<= 8U;
    b_int_b |= 239U;

    b_int_a.Multiply(b_int_c, b_int_b);
    BigIntToStream(stream, b_int_c);

    test.IsEqual(stream, "19729593809619288685159932450", __LINE__);

    b_int_b <<= 8U;
    b_int_b |= 231U;

    b_int_b.Multiply(b_int_c, b_int_a);
    BigIntToStream(stream, b_int_c);

    test.IsEqual(stream, "5050776017388967374363488965170", __LINE__);

    b_int_b <<= 8U;
    b_int_b |= 123U;

    b_int_b.Multiply(b_int_c, b_int_a);
    BigIntToStream(stream, b_int_c);

    test.IsEqual(stream, "1292998660452707902490422842571530", __LINE__);

    b_int_b <<= 8U;
    b_int_b |= 47U;

    b_int_b.Multiply(b_int_c, b_int_a);
    BigIntToStream(stream, b_int_c);

    test.IsEqual(stream, "331007657075893655687700348302961570", __LINE__);
    ////////////////////////////////////////////////
    b_int_a = 4U;
    b_int_a.Square(b_int_c);

    BigIntToStream(stream, b_int_c);

    test.IsEqual(stream, "16", __LINE__);

    b_int_a = 16U;
    b_int_a.Square(b_int_c);

    BigIntToStream(stream, b_int_c);

    test.IsEqual(stream, "256", __LINE__);

    b_int_a = 4294967295U;
    b_int_a.Square(b_int_c);
    b_int_c += 4294967295U;
    b_int_c += 4294967295U;

    BigIntToStream(stream, b_int_c);

    test.IsEqual(stream, "18446744073709551615", __LINE__);

    b_int_a = 0U;
    b_int_a.Square(b_int_c);

    BigIntToStream(stream, b_int_c);

    test.IsEqual(stream, "0", __LINE__);

    b_int_a = 1U;
    b_int_a.Square(b_int_c);

    BigIntToStream(stream, b_int_c);

    test.IsEqual(stream, "1", __LINE__);
    ////////////////////////////////////////////////
    b_int_a = 255U;

    b_int_a.Square(b_int_c);

    BigIntToStream(stream, b_int_c);

    test.IsEqual(stream, "65025", __LINE__);

    b_int_a <<= 8U;
    b_int_a |= 254U;

    b_int_a.Square(b_int_c);

    BigIntToStream(stream, b_int_c);

    test.IsEqual(stream, "4294705156", __LINE__);

    b_int_a <<= 8U;
    b_int_a |= 53U;

    b_int_a.Square(b_int_c);

    BigIntToStream(stream, b_int_c);

    test.IsEqual(stream, "281459575437049", __LINE__);

    b_int_a <<= 8U;
    b_int_a |= 252U;

    b_int_a.Square(b_int_c);

    BigIntToStream(stream, b_int_c);

    test.IsEqual(stream, "18445736900446801936", __LINE__);

    b_int_a <<= 8U;
    b_int_a |= 251U;

    b_int_a.Square(b_int_c);

    BigIntToStream(stream, b_int_c);

    test.IsEqual(stream, "1208859814059621380595225", __LINE__);

    b_int_a <<= 8U;
    b_int_a |= 250U;

    b_int_a.Square(b_int_c);

    BigIntToStream(stream, b_int_c);

    test.IsEqual(stream, "79223836774352080444962648100", __LINE__);

    b_int_a <<= 8U;
    b_int_a |= 205U;

    b_int_a.Square(b_int_c);

    BigIntToStream(stream, b_int_c);

    test.IsEqual(stream, "5192013366843967486848097953450025", __LINE__);

    b_int_a <<= 8U;
    b_int_a |= 155U;

    b_int_a.Square(b_int_c);

    BigIntToStream(stream, b_int_c);

    test.IsEqual(stream, "340263788009486258936411497651121265625", __LINE__);
}

static void TestBigInt10(QTest &test, StringStream<char> &stream) {
    BigInt_8_64  b_int_a{};
    BigInt_8_64  b_int_b{4294967295ULL};
    BigInt_8_128 b_int_c{};

    b_int_a.Add(b_int_b);
    b_int_a += b_int_b;
    b_int_a.Add(b_int_b);
    b_int_a.Add(b_int_b);
    b_int_a += b_int_b;

    BigIntToStream(stream, b_int_a);
    test.IsEqual(stream, "21474836475", __LINE__);

    b_int_a.Subtract(b_int_b);
    b_int_a -= b_int_b;
    b_int_a.Subtract(b_int_b);
    b_int_a.Subtract(b_int_b);
    b_int_a -= b_int_b;

    test.IsFalse(b_int_a.IsMultiLimb(), __LINE__);
    test.IsTrue(b_int_a.IsZero(), __LINE__);

    for (unsigned x = 0; x <= 1000; ++x) {
        b_int_a += 155U;
    }

    for (unsigned x = 0; x <= 1000; ++x) {
        b_int_a -= 155U;
    }

    test.IsFalse(b_int_a.IsMultiLimb(), __LINE__);
    test.IsTrue(b_int_a.IsZero(), __LINE__);

    for (unsigned x = 0; x <= 1000; ++x) {
        b_int_a += 1U;
    }

    for (unsigned x = 0; x <= 1000; ++x) {
        b_int_a -= 1U;
    }

    b_int_a = 18446744073709551615ULL;

    b_int_b = 1U;
    b_int_a += b_int_b; // Overflow

    test.IsFalse(b_int_a.IsMultiLimb(), __LINE__);
    test.IsTrue(b_int_a.IsZero(), __LINE__);

    b_int_a -= b_int_b;

    test.IsEqual(b_int_a.Index(), b_int_a.MaxIndex(), __LINE__);
    test.IsFalse(b_int_a.IsZero(), __LINE__);

    BigIntToStream(stream, b_int_a);
    test.IsEqual(stream, "18446744073709551615", __LINE__);

    b_int_a = 16777216ULL; // [0,0,0,1]
    b_int_b = 1U;

    b_int_a -= b_int_b;

    BigIntToStream(stream, b_int_a);
    test.IsEqual(stream, "16777215", __LINE__);

    b_int_a = 16777216ULL;
    b_int_b = 255ULL;

    b_int_a -= b_int_b;

    BigIntToStream(stream, b_int_a);
    test.IsEqual(stream, "16776961", __LINE__);

    b_int_a = 65536ULL;
    b_int_b = 65535ULL;

    b_int_a -= b_int_b;

    BigIntToStream(stream, b_int_a);
    test.IsEqual(stream, "1", __LINE__);

    b_int_a = 4294967296ULL; // [0,0,0,0,1]
    b_int_b = 1U;

    b_int_a -= b_int_b;

    BigIntToStream(stream, b_int_a);
    test.IsEqual(stream, "4294967295", __LINE__);

    b_int_a = 255U;
    b_int_b = 256U;

    test.IsFalse(b_int_a >= b_int_b, __LINE__);
    test.IsTrue(b_int_b >= b_int_a, __LINE__);
    test.IsFalse(b_int_a > b_int_b, __LINE__);
    test.IsTrue(b_int_b > b_int_a, __LINE__);

    test.IsTrue(b_int_a <= b_int_b, __LINE__);
    test.IsFalse(b_int_b <= b_int_a, __LINE__);
    test.IsTrue(b_int_a < b_int_b, __LINE__);
    test.IsFalse(b_int_b < b_int_a, __LINE__);

    test.IsTrue(b_int_a != b_int_b, __LINE__);
    test.IsTrue(b_int_b != b_int_a, __LINE__);

    test.IsFalse(b_int_b == b_int_a, __LINE__);
    test.IsFalse(b_int_a == b_int_b, __LINE__);

    b_int_a = 0U;
    b_int_b = 0U;

    test.IsTrue(b_int_a >= b_int_b, __LINE__);
    test.IsTrue(b_int_b >= b_int_a, __LINE__);
    test.IsFalse(b_int_a > b_int_b, __LINE__);
    test.IsFalse(b_int_b > b_int_a, __LINE__);

    test.IsTrue(b_int_a <= b_int_b, __LINE__);
    test.IsTrue(b_int_b <= b_int_a, __LINE__);
    test.IsFalse(b_int_a < b_int_b, __LINE__);
    test.IsFalse(b_int_b < b_int_a, __LINE__);

    test.IsTrue(b_int_a == b_int_b, __LINE__);
    test.IsTrue(b_int_a == b_int_b, __LINE__);
    test.IsFalse(b_int_b != b_int_a, __LINE__);
    test.IsFalse(b_int_b != b_int_a, __LINE__);

    b_int_a = 123456U;
    b_int_b = 123456U;

    test.IsTrue(b_int_a >= b_int_b, __LINE__);
    test.IsTrue(b_int_b >= b_int_a, __LINE__);
    test.IsFalse(b_int_a > b_int_b, __LINE__);
    test.IsFalse(b_int_b > b_int_a, __LINE__);

    test.IsTrue(b_int_a <= b_int_b, __LINE__);
    test.IsTrue(b_int_b <= b_int_a, __LINE__);
    test.IsFalse(b_int_a < b_int_b, __LINE__);
    test.IsFalse(b_int_b < b_int_a, __LINE__);

    test.IsTrue(b_int_a == b_int_b, __LINE__);
    test.IsTrue(b_int_a == b_int_b, __LINE__);
    test.IsFalse(b_int_b != b_int_a, __LINE__);
    test.IsFalse(b_int_b != b_int_a, __LINE__);

    b_int_a = 65536U;  // [0,0,1]
    b_int_b = 131072U; // [0,0,2]

    test.IsFalse(b_int_a >= b_int_b, __LINE__);
    test.IsTrue(b_int_b >= b_int_a, __LINE__);
    test.IsFalse(b_int_a > b_int_b, __LINE__);
    test.IsTrue(b_int_b > b_int_a, __LINE__);

    test.IsTrue(b_int_a <= b_int_b, __LINE__);
    test.IsFalse(b_int_b <= b_int_a, __LINE__);
    test.IsTrue(b_int_a < b_int_b, __LINE__);
    test.IsFalse(b_int_b < b_int_a, __LINE__);

    test.IsTrue(b_int_a != b_int_b, __LINE__);
    test.IsTrue(b_int_a != b_int_b, __LINE__);
    test.IsFalse(b_int_b == b_int_a, __LINE__);
    test.IsFalse(b_int_b == b_int_a, __LINE__);

    b_int_a = 65792U; // [0,1,1]
    b_int_b = 65536U; // [0,0,1]

    test.IsTrue(b_int_a >= b_int_b, __LINE__);
    test.IsFalse(b_int_b >= b_int_a, __LINE__);
    test.IsTrue(b_int_a > b_int_b, __LINE__);
    test.IsFalse(b_int_b > b_int_a, __LINE__);

    test.IsFalse(b_int_a <= b_int_b, __LINE__);
    test.IsTrue(b_int_b <= b_int_a, __LINE__);
    test.IsFalse(b_int_a < b_int_b, __LINE__);
    test.IsTrue(b_int_b < b_int_a, __LINE__);

    test.IsTrue(b_int_a != b_int_b, __LINE__);
    test.IsTrue(b_int_a != b_int_b, __LINE__);
    test.IsFalse(b_int_b == b_int_a, __LINE__);
    test.IsFalse(b_int_b == b_int_a, __LINE__);

    b_int_a = 257U; // [1,1]
    b_int_b = 256U; // [0,1]

    test.IsTrue(b_int_a >= b_int_b, __LINE__);
    test.IsFalse(b_int_b >= b_int_a, __LINE__);
    test.IsTrue(b_int_a > b_int_b, __LINE__);
    test.IsFalse(b_int_b > b_int_a, __LINE__);

    test.IsFalse(b_int_a <= b_int_b, __LINE__);
    test.IsTrue(b_int_b <= b_int_a, __LINE__);
    test.IsFalse(b_int_a < b_int_b, __LINE__);
    test.IsTrue(b_int_b < b_int_a, __LINE__);

    test.IsTrue(b_int_a != b_int_b, __LINE__);
    test.IsTrue(b_int_a != b_int_b, __LINE__);
    test.IsFalse(b_int_b == b_int_a, __LINE__);
    test.IsFalse(b_int_b == b_int_a, __LINE__);

    b_int_a = 18446744073709551615ULL;
    b_int_b = 18446744073709551614ULL;

    test.IsTrue(b_int_a >= b_int_b, __LINE__);
    test.IsFalse(b_int_b >= b_int_a, __LINE__);
    test.IsTrue(b_int_a > b_int_b, __LINE__);
    test.IsFalse(b_int_b > b_int_a, __LINE__);

    test.IsFalse(b_int_a <= b_int_b, __LINE__);
    test.IsTrue(b_int_b <= b_int_a, __LINE__);
    test.IsFalse(b_int_a < b_int_b, __LINE__);
    test.IsTrue(b_int_b < b_int_a, __LINE__);

    test.IsTrue(b_int_a != b_int_b, __LINE__);
    test.IsTrue(b_int_a != b_int_b, __LINE__);
    test.IsFalse(b_int_b == b_int_a, __LINE__);
    test.IsFalse(b_int_b == b_int_a, __LINE__);

    b_int_a = 65536U;
    b_int_b = 65535U;

    test.IsTrue(b_int_a >= b_int_b, __LINE__);
    test.IsFalse(b_int_b >= b_int_a, __LINE__);
    test.IsTrue(b_int_a > b_int_b, __LINE__);
    test.IsFalse(b_int_b > b_int_a, __LINE__);

    test.IsFalse(b_int_a <= b_int_b, __LINE__);
    test.IsTrue(b_int_b <= b_int_a, __LINE__);
    test.IsFalse(b_int_a < b_int_b, __LINE__);
    test.IsTrue(b_int_b < b_int_a, __LINE__);

    test.IsTrue(b_int_a != b_int_b, __LINE__);
    test.IsTrue(b_int_a != b_int_b, __LINE__);
    test.IsFalse(b_int_b == b_int_a, __LINE__);
    test.IsFalse(b_int_b == b_int_a, __LINE__);

    b_int_a = 123456789U;

    test.IsTrue(b_int_a >= b_int_a, __LINE__);
    test.IsFalse(b_int_a > b_int_a, __LINE__);

    test.IsTrue(b_int_a <= b_int_a, __LINE__);
    test.IsFalse(b_int_a < b_int_a, __LINE__);

    test.IsTrue(b_int_a == b_int_a, __LINE__);
    test.IsFalse(b_int_a != b_int_a, __LINE__);

    b_int_a = 65536U;
    b_int_b = 65535U;

    b_int_a -= b_int_b; // becomes 1

    test.IsTrue(b_int_a >= b_int_a, __LINE__);
    test.IsFalse(b_int_a >= b_int_b, __LINE__);
    test.IsTrue(b_int_b > b_int_a, __LINE__);
    test.IsFalse(b_int_a > b_int_b, __LINE__);

    test.IsTrue(b_int_a <= b_int_a, __LINE__);
    test.IsTrue(b_int_a <= b_int_b, __LINE__);
    test.IsFalse(b_int_b < b_int_a, __LINE__);
    test.IsTrue(b_int_a < b_int_b, __LINE__);

    test.IsTrue(b_int_a != b_int_b, __LINE__);
    test.IsTrue(b_int_a != b_int_b, __LINE__);
    test.IsFalse(b_int_b == b_int_a, __LINE__);
    test.IsFalse(b_int_b == b_int_a, __LINE__);

    /////////

    b_int_a.Storage()[0] = 0xFF;
    b_int_a.Storage()[1] = 0x00;
    b_int_a.SetIndex(0);

    // Right: FF01
    b_int_b.Storage()[0] = 0x01;
    b_int_b.Storage()[1] = 0xFF;
    b_int_b.SetIndex(1);

    b_int_a.Add(b_int_b);

    // Expected: 010000
    test.IsEqual(b_int_a.Storage()[0], SizeT8{0x00}, __LINE__);
    test.IsEqual(b_int_a.Storage()[1], SizeT8{0x00}, __LINE__);
    test.IsEqual(b_int_a.Storage()[2], SizeT8{0x01}, __LINE__);
    test.IsEqual(b_int_a.Index(), 2U, __LINE__);

    test.IsEqual(SizeT32(b_int_a), 65536U, __LINE__);

    /////////

    b_int_c.Storage()[0] = 0xFF;
    b_int_c.Storage()[1] = 0x00;
    b_int_c.SetIndex(0);

    // Right: FF01
    b_int_b.Storage()[0] = 0x01;
    b_int_b.Storage()[1] = 0xFF;
    b_int_b.SetIndex(1);

    b_int_c.Add(b_int_b);

    // Expected: 010000
    test.IsEqual(b_int_c.Storage()[0], SizeT8{0x00}, __LINE__);
    test.IsEqual(b_int_c.Storage()[1], SizeT8{0x00}, __LINE__);
    test.IsEqual(b_int_c.Storage()[2], SizeT8{0x01}, __LINE__);
    test.IsEqual(b_int_c.Index(), 2U, __LINE__);

    test.IsEqual(SizeT32(b_int_c), 65536U, __LINE__);

    /////////

    b_int_c.Storage()[0] = 0xFF;
    b_int_c.Storage()[1] = 0x00;
    b_int_c.SetIndex(0);

    // Right: FF01
    b_int_b.Storage()[0] = 0x01;
    b_int_b.Storage()[1] = 0xFF;
    b_int_b.SetIndex(1);

    b_int_b.Add(b_int_c);

    // Expected: 010000
    test.IsEqual(b_int_b.Storage()[0], SizeT8{0x00}, __LINE__);
    test.IsEqual(b_int_b.Storage()[1], SizeT8{0x00}, __LINE__);
    test.IsEqual(b_int_b.Storage()[2], SizeT8{0x01}, __LINE__);
    test.IsEqual(b_int_b.Index(), 2U, __LINE__);

    test.IsEqual(SizeT32(b_int_b), 65536U, __LINE__);
}

static void TestBigInt11(QTest &test, StringStream<char> &stream) {
    BigInt_8_64 b_int{};
    BigInt_8_64 divisor{};
    BigInt_8_64 remainder{};

    b_int   = 4293967295U;
    divisor = 63807U;

    b_int.Divide(remainder, divisor);

    BigIntToStream(stream, b_int);
    test.IsEqual(stream, "67296", __LINE__);

    BigIntToStream(stream, remainder);
    test.IsEqual(stream, "11423", __LINE__);

    b_int   = 1251976297U;
    divisor = 16664U;

    b_int.Divide(remainder, divisor);

    BigIntToStream(stream, b_int);
    test.IsEqual(stream, "75130", __LINE__);

    BigIntToStream(stream, remainder);
    test.IsEqual(stream, "9977", __LINE__);

    b_int   = 66048U;
    divisor = 257U;

    b_int.Divide(remainder, divisor);

    BigIntToStream(stream, b_int);
    test.IsEqual(stream, "256", __LINE__);

    BigIntToStream(stream, remainder);
    test.IsEqual(stream, "256", __LINE__);

    b_int   = 256U;
    divisor = 3U;

    b_int.Divide(remainder, divisor);

    test.IsEqual(SizeT32{b_int}, SizeT32{85U}, __LINE__);
    test.IsEqual(SizeT32{remainder}, SizeT32{1U}, __LINE__);

    b_int   = 255U;
    divisor = 3U;

    b_int.Divide(remainder, divisor);

    test.IsEqual(SizeT32{b_int}, SizeT32{85U}, __LINE__);
    test.IsEqual(SizeT32{remainder}, SizeT32{0U}, __LINE__);

    b_int   = 255U;
    divisor = 2U;

    b_int.Divide(remainder, divisor);

    test.IsEqual(SizeT32{b_int}, SizeT32{127U}, __LINE__);
    test.IsEqual(SizeT32{remainder}, SizeT32{1U}, __LINE__);

    b_int   = 256U;
    divisor = 200U;

    b_int.Divide(remainder, divisor);

    test.IsEqual(SizeT32{b_int}, SizeT32{1U}, __LINE__);
    test.IsEqual(SizeT32{remainder}, SizeT32{56U}, __LINE__);

    b_int   = 4293967295U;
    divisor = 4293967295U;

    b_int.Divide(remainder, divisor);

    BigIntToStream(stream, b_int);
    test.IsEqual(stream, "1", __LINE__);

    BigIntToStream(stream, remainder);
    test.IsEqual(stream, "0", __LINE__);

    b_int   = 1U;
    divisor = 1U;

    b_int.Divide(remainder, divisor);

    BigIntToStream(stream, b_int);
    test.IsEqual(stream, "1", __LINE__);

    BigIntToStream(stream, remainder);
    test.IsEqual(stream, "0", __LINE__);

    b_int   = 0U;
    divisor = 1U;

    b_int.Divide(remainder, divisor);

    BigIntToStream(stream, b_int);
    test.IsEqual(stream, "0", __LINE__);

    BigIntToStream(stream, remainder);
    test.IsEqual(stream, "0", __LINE__);

    b_int   = 3U;
    divisor = 10U;

    b_int.Divide(remainder, divisor);

    BigIntToStream(stream, b_int);
    test.IsEqual(stream, "0", __LINE__);

    BigIntToStream(stream, remainder);
    test.IsEqual(stream, "3", __LINE__);

    b_int   = 10U;
    divisor = 3U;

    b_int.Divide(remainder, divisor);

    BigIntToStream(stream, b_int);
    test.IsEqual(stream, "3", __LINE__);

    BigIntToStream(stream, remainder);
    test.IsEqual(stream, "1", __LINE__);

    b_int   = 65536U;
    divisor = 256U;

    b_int.Divide(remainder, divisor);

    BigIntToStream(stream, b_int);
    test.IsEqual(stream, "256", __LINE__);

    BigIntToStream(stream, remainder);
    test.IsEqual(stream, "0", __LINE__);

    b_int   = 65535U;
    divisor = 256U;

    b_int.Divide(remainder, divisor);

    BigIntToStream(stream, b_int);
    test.IsEqual(stream, "255", __LINE__);

    BigIntToStream(stream, remainder);
    test.IsEqual(stream, "255", __LINE__);

    b_int   = 4294967295U;
    divisor = 39835U;

    b_int.Divide(remainder, divisor);

    BigIntToStream(stream, b_int);
    test.IsEqual(stream, "107818", __LINE__);

    BigIntToStream(stream, remainder);
    test.IsEqual(stream, "37265", __LINE__);

    b_int   = 18446744073709551615ULL;
    divisor = 1U;

    b_int.Divide(remainder, divisor);

    BigIntToStream(stream, b_int);
    test.IsEqual(stream, "18446744073709551615", __LINE__);

    BigIntToStream(stream, remainder);
    test.IsEqual(stream, "0", __LINE__);

    b_int   = 18446744073709551615ULL;
    divisor = 2U;

    b_int.Divide(remainder, divisor);

    BigIntToStream(stream, b_int);
    test.IsEqual(stream, "9223372036854775807", __LINE__);

    BigIntToStream(stream, remainder);
    test.IsEqual(stream, "1", __LINE__);

    b_int   = 18446744073709551615ULL;
    divisor = 254U;

    b_int.Divide(remainder, divisor);

    BigIntToStream(stream, b_int);
    test.IsEqual(stream, "72624976668147841", __LINE__);

    BigIntToStream(stream, remainder);
    test.IsEqual(stream, "1", __LINE__);

    b_int   = 62344361146301421U;
    divisor = 254U;

    b_int.Divide(remainder, divisor);

    BigIntToStream(stream, b_int);
    test.IsEqual(stream, "245450240733470", __LINE__);

    BigIntToStream(stream, remainder);
    test.IsEqual(stream, "41", __LINE__);

    b_int   = 18446744073709551615ULL;
    divisor = 255U;

    b_int.Divide(remainder, divisor);

    BigIntToStream(stream, b_int);
    test.IsEqual(stream, "72340172838076673", __LINE__);

    BigIntToStream(stream, remainder);
    test.IsEqual(stream, "0", __LINE__);

    b_int   = 18446744073709551615ULL;
    divisor = 9223372036854775807U;

    b_int.Divide(remainder, divisor);

    BigIntToStream(stream, b_int);
    test.IsEqual(stream, "2", __LINE__);

    BigIntToStream(stream, remainder);
    test.IsEqual(stream, "1", __LINE__);

    b_int   = 18446744073709551615ULL;
    divisor = 4611686018427387903U;

    b_int.Divide(remainder, divisor);

    BigIntToStream(stream, b_int);
    test.IsEqual(stream, "4", __LINE__);

    BigIntToStream(stream, remainder);
    test.IsEqual(stream, "3", __LINE__);

    b_int   = 18446744073709551615ULL;
    divisor = 2305843009213693951U;

    b_int.Divide(remainder, divisor);

    BigIntToStream(stream, b_int);
    test.IsEqual(stream, "8", __LINE__);

    BigIntToStream(stream, remainder);
    test.IsEqual(stream, "7", __LINE__);

    b_int   = 18446744073709551615ULL;
    divisor = 1152921504606846975U;

    b_int.Divide(remainder, divisor);

    BigIntToStream(stream, b_int);
    test.IsEqual(stream, "16", __LINE__);

    BigIntToStream(stream, remainder);
    test.IsEqual(stream, "15", __LINE__);

    b_int   = 18446744073709551615ULL;
    divisor = 72057594037927935U;

    b_int.Divide(remainder, divisor);

    BigIntToStream(stream, b_int);
    test.IsEqual(stream, "256", __LINE__);

    BigIntToStream(stream, remainder);
    test.IsEqual(stream, "255", __LINE__);

    b_int   = 18446744073709551615ULL;
    divisor = 281474976710655U;

    b_int.Divide(remainder, divisor);

    BigIntToStream(stream, b_int);
    test.IsEqual(stream, "65536", __LINE__);

    BigIntToStream(stream, remainder);
    test.IsEqual(stream, "65535", __LINE__);

    b_int   = 18446744073709551615ULL;
    divisor = 65280U;

    b_int.Divide(remainder, divisor);

    BigIntToStream(stream, b_int);
    test.IsEqual(stream, "282578800148737", __LINE__);

    BigIntToStream(stream, remainder);
    test.IsEqual(stream, "255", __LINE__);

    b_int   = 18446744073709551615ULL;
    divisor = 65535U;

    b_int.Divide(remainder, divisor);

    BigIntToStream(stream, b_int);
    test.IsEqual(stream, "281479271743489", __LINE__);

    BigIntToStream(stream, remainder);
    test.IsEqual(stream, "0", __LINE__);

    b_int   = 18446744073709551615ULL;
    divisor = 32767U;

    b_int.Divide(remainder, divisor);

    BigIntToStream(stream, b_int);
    test.IsEqual(stream, "562967133814800", __LINE__);

    BigIntToStream(stream, remainder);
    test.IsEqual(stream, "15", __LINE__);

    b_int   = 18446744073709551615ULL;
    divisor = 16383U;

    b_int.Divide(remainder, divisor);

    BigIntToStream(stream, b_int);
    test.IsEqual(stream, "1125968630513920", __LINE__);

    BigIntToStream(stream, remainder);
    test.IsEqual(stream, "255", __LINE__);

    b_int   = 18446744073709551615ULL;
    divisor = 8191U;

    b_int.Divide(remainder, divisor);

    BigIntToStream(stream, b_int);
    test.IsEqual(stream, "2252074725150720", __LINE__);

    BigIntToStream(stream, remainder);
    test.IsEqual(stream, "4095", __LINE__);

    b_int   = 18446744073709551615ULL;
    divisor = 4095U;

    b_int.Divide(remainder, divisor);

    BigIntToStream(stream, b_int);
    test.IsEqual(stream, "4504699407499280", __LINE__);

    BigIntToStream(stream, remainder);
    test.IsEqual(stream, "15", __LINE__);

    b_int   = 18446744073709551615ULL;
    divisor = 39835U;

    b_int.Divide(remainder, divisor);

    BigIntToStream(stream, b_int);
    test.IsEqual(stream, "463078801900578", __LINE__);

    BigIntToStream(stream, remainder);
    test.IsEqual(stream, "26985", __LINE__);

    b_int   = 18446744073709551615ULL;
    divisor = 19917U;

    b_int.Divide(remainder, divisor);

    BigIntToStream(stream, b_int);
    test.IsEqual(stream, "926180854230534", __LINE__);

    BigIntToStream(stream, remainder);
    test.IsEqual(stream, "5937", __LINE__);

    b_int   = 18446744073709551615ULL;
    divisor = 256U;

    b_int.Divide(remainder, divisor);

    BigIntToStream(stream, b_int);
    test.IsEqual(stream, "72057594037927935", __LINE__);

    BigIntToStream(stream, remainder);
    test.IsEqual(stream, "255", __LINE__);

    b_int   = 9999999800000001U;
    divisor = 99999999U;

    b_int.Divide(remainder, divisor);

    BigIntToStream(stream, b_int);
    test.IsEqual(stream, "99999999", __LINE__);
}

static void TestBigInt12(QTest &test, StringStream<char> &stream) {
    BigInt_8_128         value{};
    BigInt_8_64          modulus{};
    BigInt_8_128         modulus2{};
    BigInt_8_128         mu{};
    BigInt<SizeT8, 256U> mu2{};

    modulus = 17U;

    BigInt_8_64::ComputeBarrettMu(mu, modulus);

    BigIntToStream(stream, mu);
    test.IsEqual(stream, "3855", __LINE__);

    value = 1234U;
    value.ReduceBarrett(modulus, mu);

    BigIntToStream(stream, value);
    test.IsEqual(stream, "10", __LINE__);

    modulus = 251U;

    BigInt_8_64::ComputeBarrettMu(mu, modulus);

    BigIntToStream(stream, mu);
    test.IsEqual(stream, "261", __LINE__);

    value = 62500U;
    value.ReduceBarrett(modulus, mu);

    BigIntToStream(stream, value);
    test.IsEqual(stream, "1", __LINE__);

    // The largest value below B^(2k) for a one-limb modulus (B = 256).
    value = 65535U;
    value.ReduceBarrett(modulus, mu);

    BigIntToStream(stream, value);
    test.IsEqual(stream, "24", __LINE__);

    // This exceeds B^(2k), so ReduceBarrett exercises its chunked path.
    value = 100000U;
    value.ReduceBarrett(modulus, mu);

    BigIntToStream(stream, value);
    test.IsEqual(stream, "102", __LINE__);

    modulus = 33312U;

    BigInt_8_64::ComputeBarrettMu(mu, modulus);

    BigIntToStream(stream, mu);
    test.IsEqual(stream, "128931", __LINE__);

    value = 233307U;
    value.ReduceBarrett(modulus, mu);

    BigIntToStream(stream, value);
    test.IsEqual(stream, "123", __LINE__);

    value = modulus;
    value.ReduceBarrett(modulus, mu);

    BigIntToStream(stream, value);
    test.IsEqual(stream, "0", __LINE__);

    value += 1U;
    value.ReduceBarrett(modulus, mu);

    BigIntToStream(stream, value);
    test.IsEqual(stream, "1", __LINE__);

    value = 123456789U;
    value.ReduceBarrett(modulus, mu);

    BigIntToStream(stream, value);
    test.IsEqual(stream, "2517", __LINE__);

    value = 35651584U;
    value.ReduceBarrett(modulus, mu);

    BigIntToStream(stream, value);
    test.IsEqual(stream, "7744", __LINE__);

    value = 33312U * 33312U;
    value.ReduceBarrett(modulus, mu);

    BigIntToStream(stream, value);
    test.IsEqual(stream, "0", __LINE__);

    value += 80U;
    value.ReduceBarrett(modulus, mu);

    BigIntToStream(stream, value);
    test.IsEqual(stream, "80", __LINE__);

    value = 70000U;
    value.ReduceBarrett(modulus, mu);

    BigIntToStream(stream, value);
    test.IsEqual(stream, "3376", __LINE__);

    value = 7000000U;
    value.ReduceBarrett(modulus, mu);

    BigIntToStream(stream, value);
    test.IsEqual(stream, "4480", __LINE__);

    modulus = 65535U;

    BigInt_8_64::ComputeBarrettMu(mu, modulus);

    BigIntToStream(stream, mu);
    test.IsEqual(stream, "65537", __LINE__);

    value = 123456789U;
    value.ReduceBarrett(modulus, mu);

    BigIntToStream(stream, value);
    test.IsEqual(stream, "54384", __LINE__);

    modulus = 1000000U;

    BigInt_8_64::ComputeBarrettMu(mu, modulus);

    BigIntToStream(stream, mu);
    test.IsEqual(stream, "281474976", __LINE__);

    modulus = 123456789U;

    BigInt_8_64::ComputeBarrettMu(mu, modulus);

    BigIntToStream(stream, mu);
    test.IsEqual(stream, "149418628356", __LINE__);

    modulus = 4294967295U;

    BigInt_8_64::ComputeBarrettMu(mu, modulus);

    BigIntToStream(stream, mu);
    test.IsEqual(stream, "4294967297", __LINE__);

    value = 18446744073709551615ULL;
    value.ReduceBarrett(modulus, mu);

    BigIntToStream(stream, value);
    test.IsEqual(stream, "0", __LINE__);

    modulus = 9876543210U;

    BigInt_8_64::ComputeBarrettMu(mu, modulus);

    BigIntToStream(stream, mu);
    test.IsEqual(stream, "122403739234451", __LINE__);

    modulus = 1099511627776U;

    BigInt_8_64::ComputeBarrettMu(mu, modulus);

    BigIntToStream(stream, mu);
    test.IsEqual(stream, "72057594037927936", __LINE__);

    modulus = 281474976710655ULL;

    BigInt_8_64::ComputeBarrettMu(mu, modulus);

    BigIntToStream(stream, mu);
    test.IsEqual(stream, "281474976710657", __LINE__);

    modulus = 72057594037927935ULL;

    BigInt_8_64::ComputeBarrettMu(mu, modulus);

    BigIntToStream(stream, mu);
    test.IsEqual(stream, "72057594037927937", __LINE__);

    // 1329227995784915872903807060280344575
    modulus2 = 72057594037927935ULL;
    modulus2 <<= 64U;
    modulus2 |= 18446744073709551615ULL;

    BigInt_8_128::ComputeBarrettMu(mu2, modulus2);

    BigIntToStream(stream, mu2);
    test.IsEqual(stream, "1329227995784915872903807060280344577", __LINE__);

    // 1160456797507998090227392912199359392
    modulus2 = 62908489046687131ULL;
    modulus2 <<= 64U;
    modulus2 |= 16104573195951905696ULL;

    BigInt_8_128::ComputeBarrettMu(mu2, modulus2);

    BigIntToStream(stream, mu2);
    test.IsEqual(stream, "1522544457124615086448315513449856110", __LINE__);

    modulus = 333U;

    BigInt_8_64::ComputeBarrettMu(mu, modulus);

    value = 16777217U;
    value.ReduceBarrett(modulus, mu);

    BigIntToStream(stream, value);
    test.IsEqual(stream, "11", __LINE__);

    modulus = 31168ULL;

    BigInt_8_64::ComputeBarrettMu(mu, modulus);

    BigIntToStream(stream, mu);
    test.IsEqual(stream, "137800", __LINE__);

    value = 889214494ULL;
    value.ReduceBarrett(modulus, mu);

    BigIntToStream(stream, value);
    test.IsEqual(stream, "22622", __LINE__);
}

static void TestBigInt13(QTest &test, StringStream<char> &stream) {
    BigInt_8_128         base{};
    BigInt_8_128         exponent{};
    BigInt_8_128         modulus{};
    BigInt<SizeT8, 144U> mu{};

    // Reused multiplication and square destinations must clear newly active
    // limbs even when the previous result was much narrower.
    {
        BigInt_8_128         left{};
        BigInt_8_128         right{};
        BigInt<SizeT8, 256U> product{};

        left  = 1ULL;
        right = 1ULL;
        left.Multiply(product, right);

        left  = 65536ULL;
        right = 132290ULL;
        left.Multiply(product, right);
        BigIntToStream(stream, product);
        test.IsEqual(stream, "8669757440", __LINE__);

        left.Square(product);
        BigIntToStream(stream, product);
        test.IsEqual(stream, "4294967296", __LINE__);

        left = 1ULL;
        left.Square(product);
        BigIntToStream(stream, product);
        test.IsEqual(stream, "1", __LINE__);
    }

    base     = 0U;
    exponent = 123456U;
    modulus  = 12345UL;

    BigIntToStream(stream, base);
    test.IsEqual(stream, "0", __LINE__);

    base     = 0UL;
    exponent = 123456UL;
    base.ModExpBarrett(exponent, modulus);

    BigIntToStream(stream, base);
    test.IsEqual(stream, "0", __LINE__);

    base     = 10UL;
    exponent = 10UL;
    modulus  = 100UL;

    base.ModExp(exponent, modulus);
    BigIntToStream(stream, base);
    test.IsEqual(stream, "0", __LINE__);

    base     = 10UL;
    exponent = 10UL;
    base.ModExpBarrett(exponent, modulus);

    BigIntToStream(stream, base);
    test.IsEqual(stream, "0", __LINE__);

    base     = 10UL;
    exponent = 9UL;
    modulus  = 100UL;

    base.ModExp(exponent, modulus);
    BigIntToStream(stream, base);
    test.IsEqual(stream, "0", __LINE__);

    base     = 10UL;
    exponent = 9UL;
    base.ModExpBarrett(exponent, modulus);

    BigIntToStream(stream, base);
    test.IsEqual(stream, "0", __LINE__);

    base     = 1UL;
    exponent = 10UL;
    modulus  = 100UL;

    BigIntToStream(stream, base);
    test.IsEqual(stream, "1", __LINE__);

    base     = 1UL;
    exponent = 10UL;
    base.ModExpBarrett(exponent, modulus);

    BigIntToStream(stream, base);
    test.IsEqual(stream, "1", __LINE__);

    base     = 11UL - 1UL;
    exponent = 2UL;
    modulus  = 11UL;

    base.ModExp(exponent, modulus);

    BigIntToStream(stream, base);
    test.IsEqual(stream, "1", __LINE__);

    base     = 11UL - 1UL;
    exponent = 2UL;
    base.ModExpBarrett(exponent, modulus);

    BigIntToStream(stream, base);
    test.IsEqual(stream, "1", __LINE__);

    modulus  = 11UL;
    exponent = 65537UL;

    base     = 11UL;
    exponent = 65537UL;
    base.ModExp(exponent, modulus);

    BigIntToStream(stream, base);
    test.IsEqual(stream, "0", __LINE__);

    base = 11UL;
    base.ModExpBarrett(exponent, modulus);

    BigIntToStream(stream, base);
    test.IsEqual(stream, "0", __LINE__);

    exponent = 0UL;
    modulus  = 11UL;

    base     = 123456789UL;
    exponent = 0UL;
    base.ModExp(exponent, modulus);

    BigIntToStream(stream, base);
    test.IsEqual(stream, "1", __LINE__);

    base = 123456789UL;
    base.ModExpBarrett(exponent, modulus);

    BigIntToStream(stream, base);
    test.IsEqual(stream, "1", __LINE__);

    exponent = 13UL;
    modulus  = 11UL;

    base = 7UL;
    base.ModExp(exponent, modulus);

    BigIntToStream(stream, base);
    test.IsEqual(stream, "2", __LINE__);

    base     = 7UL;
    exponent = 13UL;
    base.ModExpBarrett(exponent, modulus);

    BigIntToStream(stream, base);
    test.IsEqual(stream, "2", __LINE__);

    exponent = 560UL;
    modulus  = 561UL;

    base = 7UL;
    base.ModExp(exponent, modulus);

    BigIntToStream(stream, base);
    test.IsEqual(stream, "1", __LINE__);

    base     = 7UL;
    exponent = 560UL;
    base.ModExpBarrett(exponent, modulus);

    BigIntToStream(stream, base);
    test.IsEqual(stream, "1", __LINE__);

    exponent = 1234567UL;
    modulus  = 9876543210987654321ULL;

    base = 1234567890123456789ULL;
    base.ModExp(exponent, modulus);

    BigIntToStream(stream, base);
    test.IsEqual(stream, "5665503960566550396", __LINE__);

    base     = 1234567890123456789ULL;
    exponent = 1234567UL;
    base.ModExpBarrett(exponent, modulus);

    BigIntToStream(stream, base);
    test.IsEqual(stream, "5665503960566550396", __LINE__);

    exponent = 65537UL;
    modulus  = 18446744073709551557ULL;

    base = 18446744073709551615ULL;
    base.ModExp(exponent, modulus);

    BigIntToStream(stream, base);
    test.IsEqual(stream, "11852812834839358633", __LINE__);

    base     = 18446744073709551615ULL;
    exponent = 65537UL;
    base.ModExpBarrett(exponent, modulus);

    BigIntToStream(stream, base);
    test.IsEqual(stream, "11852812834839358633", __LINE__);

    exponent = 123456789UL;
    modulus  = 72057594037927935ULL;

    base = 18446744073709551615ULL;
    base.ModExp(exponent, modulus);

    BigIntToStream(stream, base);
    test.IsEqual(stream, "17588285005349985", __LINE__);

    base     = 18446744073709551615ULL;
    exponent = 123456789UL;
    base.ModExpBarrett(exponent, modulus);

    BigIntToStream(stream, base);
    test.IsEqual(stream, "17588285005349985", __LINE__);

    exponent = 65537UL;

    // 1160456797507998090227392912199359392
    modulus = 62908489046687131UL;
    modulus <<= 64;
    modulus |= 16104573195951905696ULL;

    // 1329227995784915872903807060280344575
    base = 72057594037927935UL;
    base <<= 64;
    base |= 18446744073709551615ULL;
    base.ModExp(exponent, modulus);

    BigIntToStream(stream, base);
    test.IsEqual(stream, "765463067831795765155076543083762527", __LINE__);

    base = 72057594037927935UL;
    base <<= 64;
    base |= 18446744073709551615ULL;
    exponent = 65537UL;
    base.ModExpBarrett(exponent, modulus);

    BigIntToStream(stream, base);
    test.IsEqual(stream, "765463067831795765155076543083762527", __LINE__);

    // The explicit reciprocal overload reuses setup and performs no BigInt division.
    modulus  = 11UL;
    base     = 7UL;
    exponent = 13UL;
    BigInt_8_128::ComputeBarrettMu(mu, modulus);
    base.ModExpBarrett(exponent, modulus, mu);

    BigIntToStream(stream, base);
    test.IsEqual(stream, "2", __LINE__);

    // Arbitrary-width base reduction is also division-free.
    modulus  = 251UL;
    base     = 100000UL;
    exponent = 1UL;
    BigInt_8_128::ComputeBarrettMu(mu, modulus);
    base.ModExpBarrett(exponent, modulus, mu);

    BigIntToStream(stream, base);
    test.IsEqual(stream, "102", __LINE__);
}

static void TestBigInt14(QTest &test, StringStream<char> &stream) {
    BigInt_8_128 value1{};
    BigInt_8_128 value2{};
    BigInt_8_64  modulus{};

    BigInt<SizeT8, 128U + 16U> mu{};

    value1 = 4160217067UL;
    value2 = 780053355UL;

    modulus = 600UL;

    value1.ModMul(value2, modulus);

    BigIntToStream(stream, value1);
    test.IsEqual(stream, "585", __LINE__);

    value1 = 4160217067UL;
    value2 = 780053355UL;

    modulus = 110057349UL;
    BigInt_8_64::ComputeBarrettMu(mu, modulus);

    value1.ModMul(value2, modulus);

    BigIntToStream(stream, value1);
    test.IsEqual(stream, "104262798", __LINE__);

    value1 = 4160217067UL;
    value1.ModMulBarrett(value2, modulus, mu);

    BigIntToStream(stream, value1);
    test.IsEqual(stream, "104262798", __LINE__);

    // The product is wider than B^(2k) for this one-limb modulus.
    value1  = 100000UL;
    value2  = 99999UL;
    modulus = 251UL;
    BigInt_8_64::ComputeBarrettMu(mu, modulus);
    value1.ModMulBarrett(value2, modulus, mu);

    BigIntToStream(stream, value1);
    test.IsEqual(stream, "11", __LINE__);

    value1 = 48UL;
    value2 = 18UL;

    value1.LCM(value2);

    BigIntToStream(stream, value1);
    test.IsEqual(stream, "144", __LINE__);

    value1 = 54U;
    value2 = 24U;

    value1.LCM(value2);

    BigIntToStream(stream, value1);
    test.IsEqual(stream, "216", __LINE__);

    value1 = 270U;
    value2 = 192U;

    value1.LCM(value2);

    BigIntToStream(stream, value1);
    test.IsEqual(stream, "8640", __LINE__);

    value1 = 12345U;
    value2 = 54321U;

    value1.LCM(value2);

    BigIntToStream(stream, value1);
    test.IsEqual(stream, "223530915", __LINE__);

    value1 = 65535U;
    value2 = 255U;

    value1.LCM(value2);

    BigIntToStream(stream, value1);
    test.IsEqual(stream, "65535", __LINE__);

    value1 = 1048576U;
    value2 = 32768U;

    value1.LCM(value2);

    BigIntToStream(stream, value1);
    test.IsEqual(stream, "1048576", __LINE__);

    value1 = 999999U;
    value2 = 777777U;

    value1.GCD(value2);

    BigIntToStream(stream, value1);
    test.IsEqual(stream, "111111", __LINE__);

    value1 = 999999U;
    value2 = 777777U;

    value1.LCM(value2);

    BigIntToStream(stream, value1);
    test.IsEqual(stream, "6999993", __LINE__);

    value1 = 0U;
    value2 = 15U;

    value1.LCM(value2);

    BigIntToStream(stream, value1);
    test.IsEqual(stream, "0", __LINE__);

    value1 = 15U;
    value2 = 0U;

    value1.GCD(value2);

    BigIntToStream(stream, value1);
    test.IsEqual(stream, "15", __LINE__);

    value1 = 15U;
    value2 = 0U;

    value1.LCM(value2);

    BigIntToStream(stream, value1);
    test.IsEqual(stream, "0", __LINE__);

    value1 = 1U;
    value2 = 99999999U;

    value1.LCM(value2);

    BigIntToStream(stream, value1);
    test.IsEqual(stream, "99999999", __LINE__);

    value1 = 99999999U;
    value2 = 1U;

    value1.LCM(value2);

    BigIntToStream(stream, value1);
    test.IsEqual(stream, "99999999", __LINE__);

    value1 = 99999999U;
    value2 = 99999999U;

    value1.GCD(value2);

    BigIntToStream(stream, value1);
    test.IsEqual(stream, "99999999", __LINE__);

    value1 = 99999999U;
    value2 = 99999999U;

    value1.LCM(value2);

    BigIntToStream(stream, value1);
    test.IsEqual(stream, "99999999", __LINE__);

    value1 = 1234567890123456789ULL;
    value2 = 987654321098765432ULL;

    value1.LCM(value2);

    BigIntToStream(stream, value1);
    test.IsEqual(stream, "1219326311370217952114007012098917848", __LINE__);

    value1 = 18446744073709551615ULL;
    value2 = 12297829382473034415ULL;

    value1.GCD(value2);

    BigIntToStream(stream, value1);
    test.IsEqual(stream, "15", __LINE__);

    value1 = 18446744073709551615ULL;
    value2 = 12297829382473034415ULL;

    value1.LCM(value2);

    BigIntToStream(stream, value1);
    test.IsEqual(stream, "15123660752041709491770297770540922015", __LINE__);
}

static void TestBigInt15(QTest &test, StringStream<char> &stream) {
    BigInt_8_64  value1{};
    BigInt_8_64  value2{};
    BigInt_8_128 result{};
    BigInt_8_128 b_result{};

    BigInt_32_63  value_32{};
    BigInt_32_128 b_result_32{};

    BigInt_64_128         value_64{};
    BigInt<SizeT64, 256U> b_result_64{};

    value1 = 18446744073709551615ULL;
    value1 += 1U;
    test.IsEqual(value1.Index(), 0U, __LINE__);

    value1 = 144115188075855871ULL;
    value2 = 256ULL;

    value1.Multiply(result, value2);
    BigIntToStream(stream, result);
    test.IsEqual(stream, "36893488147419102976", __LINE__);

    value1 = 144115188075855871ULL;
    value2 = 144115188075855871ULL;

    value1.Multiply(result, value2);
    BigIntToStream(stream, result);
    test.IsEqual(stream, "20769187434139310225891609165168641", __LINE__);

    value1 = 4294967295ULL;

    value1.Square(result);

    BigIntToStream(stream, result);
    test.IsEqual(stream, "18446744065119617025", __LINE__);

    value1 = 18446744073709551615ULL;

    value1.Square(b_result);

    BigIntToStream(stream, b_result);
    test.IsEqual(stream, "340282366920938463426481119284349108225", __LINE__);

    value_32 = 18446744073709551615ULL;

    value_32.Square(b_result_32);

    BigIntToStream(stream, b_result_32);
    test.IsEqual(stream, "340282366920938463426481119284349108225", __LINE__);

    value_64 = 1ULL;
    value_64 <<= 64U;

    value_64.Square(b_result_64);

    BigIntToStream(stream, b_result_64);
    test.IsEqual(stream, "340282366920938463463374607431768211456", __LINE__);

    value_64 = 4294967297ULL;
    value_64 <<= 64U;
    value_64 |= 4294967297ULL;

    value_64.Square(b_result_64);

    BigIntToStream(stream, b_result_64);
    test.IsEqual(stream, "6277101738309684039518442360694764122037442888675098624001", __LINE__);

    value_64 = 18446744069414584320ULL;

    value_64.Square(b_result_64);

    BigIntToStream(stream, b_result_64);
    test.IsEqual(stream, "340282366762482138453292676318389862400", __LINE__);

    value_64 = 18446744073709551615ULL;
    value_64 <<= 64U;
    value_64 |= 18446744073709551615ULL;

    value_64.Square(b_result_64);

    BigIntToStream(stream, b_result_64);
    test.IsEqual(stream, "115792089237316195423570985008687907852589419931798687112530834793049593217025", __LINE__);

    value1 = 144115188075855871ULL;

    value1.Square(result);
    BigIntToStream(stream, result);
    test.IsEqual(stream, "20769187434139310225891609165168641", __LINE__);

    value1 = 4311744512ULL; // = 2^24 + 2^32  → storage_[3] = 0x01, storage_[4] = 0x01
    value1.Square(result);
    BigIntToStream(stream, result);
    test.IsEqual(stream, "18591140736762118144", __LINE__);

    {
        BigInt<SizeT8, value1.TotalBitWidth() * 2U> tmp{};

        value1 = 269484032ULL;
        value1.Square(tmp);
        BigIntToStream(stream, tmp);
        test.IsEqual(stream, "72621643502977024", __LINE__);

        value1 = 16777216ULL;
        value1.Square(tmp);
        BigIntToStream(stream, tmp);
        test.IsEqual(stream, "281474976710656", __LINE__);
    }

    // SizeT32 a_number{65535};
    // SizeT32 b_number{65535};

    // while (a_number != 0) {
    //     while (b_number != 0) {
    //         value1 = a_number;
    //         value2 = b_number;

    //         SizeT32 q = a_number / b_number;
    //         SizeT32 r = a_number % b_number;

    //         value1.Divide(result, value2);

    //         test.IsEqual(SizeT32{value1}, q, __LINE__);
    //         test.IsEqual(SizeT32{result}, r, __LINE__);

    //         --b_number;
    //     }

    //     --a_number;
    //     b_number = a_number;
    // }
}

template <typename BigInt_T>
static void TestModInverseBulkShifts(QTest &test) {
    using Number_T = typename BigInt_T::NumberType;

    BigInt_T value{};
    BigInt_T modulus{};
    BigInt_T original{};
    BigInt_T product{};
    BigInt_T expected{};

    // The no-inverse path strips different powers of two from both inputs,
    // computes the GCD of the odd parts, then restores the common power.
    value = 21U;
    value.ShiftLeft(75U);
    modulus = 35U;
    modulus.ShiftLeft(74U);

    bool invertible = value.ModInverse(modulus);
    expected        = 7U;
    expected.ShiftLeft(74U);

    test.IsFalse(invertible, __LINE__);
    test.IsTrue(value == expected, __LINE__);

    // A large power of two in the input exercises the bulk shift of *this*.
    value = 3U;
    value.ShiftLeft(70U);
    original.Copy(value);
    modulus = 101U;

    invertible = value.ModInverse(modulus);
    product.Copy(original);
    product.ModMul(value, modulus);

    test.IsTrue(invertible, __LINE__);
    test.IsEqual(Number_T{product}, Number_T{1U}, __LINE__);

    // A large power of two in the modulus exercises the bulk shift of v.
    value = 3U;
    original.Copy(value);
    modulus = 25U;
    modulus.ShiftLeft(70U);

    invertible = value.ModInverse(modulus);
    product.Copy(original);
    product.ModMul(value, modulus);

    test.IsTrue(invertible, __LINE__);
    test.IsEqual(Number_T{product}, Number_T{1U}, __LINE__);
}

static void TestBigInt16(QTest &test) {
    BigInt_8_64 value1{};
    BigInt_8_64 value2{};

    SignedBigInt<BigInt_8_64> x{};
    SignedBigInt<BigInt_8_64> y{};

    bool inv;

    value1 = 30ULL;
    value2 = 21ULL;

    value1.ExtendedGCD(value2, x, y);

    test.IsEqual(SizeT64{value1}, SizeT64{3}, __LINE__);
    test.IsEqual(SizeT64{value2}, SizeT64{0}, __LINE__);
    test.IsEqual(SizeT64{x.Value}, SizeT64{2}, __LINE__);
    test.IsTrue(x.Negative, __LINE__);
    test.IsEqual(SizeT64{y.Value}, SizeT64{3}, __LINE__);
    test.IsFalse(y.Negative, __LINE__);

    value1 = 99ULL;
    value2 = 78ULL;

    value1.ExtendedGCD(value2, x, y);

    test.IsEqual(SizeT64{value1}, SizeT64{3}, __LINE__);
    test.IsEqual(SizeT64{value2}, SizeT64{0}, __LINE__);
    test.IsEqual(SizeT64{x.Value}, SizeT64{11}, __LINE__);
    test.IsTrue(x.Negative, __LINE__);
    test.IsEqual(SizeT64{y.Value}, SizeT64{14}, __LINE__);
    test.IsFalse(y.Negative, __LINE__);

    value1 = 17ULL;
    value2 = 3120ULL;

    value1.ExtendedGCD(value2, x, y);

    test.IsEqual(SizeT64{value1}, SizeT64{1}, __LINE__);
    test.IsEqual(SizeT64{value2}, SizeT64{0}, __LINE__);
    test.IsEqual(SizeT64{x.Value}, SizeT64{367}, __LINE__);
    test.IsTrue(x.Negative, __LINE__);
    test.IsEqual(SizeT64{y.Value}, SizeT64{2}, __LINE__);
    test.IsFalse(y.Negative, __LINE__);

    value1 = 65537U;
    value2 = 3120U;

    value1.ExtendedGCD(value2, x, y);

    test.IsEqual(SizeT64{value1}, SizeT64{1}, __LINE__);
    test.IsEqual(SizeT64{value2}, SizeT64{0}, __LINE__);
    test.IsEqual(SizeT64{x.Value}, SizeT64{367}, __LINE__);
    test.IsTrue(x.Negative, __LINE__);
    test.IsEqual(SizeT64{y.Value}, SizeT64{7709}, __LINE__);
    test.IsFalse(y.Negative, __LINE__);

    value1 = 21U;
    value2 = 7U;

    value1.ExtendedGCD(value2, x, y);

    test.IsEqual(SizeT64{value1}, SizeT64{7}, __LINE__);
    test.IsEqual(SizeT64{value2}, SizeT64{0}, __LINE__);
    test.IsEqual(SizeT64{x.Value}, SizeT64{0}, __LINE__);
    test.IsFalse(x.Negative, __LINE__);
    test.IsEqual(SizeT64{y.Value}, SizeT64{1}, __LINE__);
    test.IsFalse(y.Negative, __LINE__);

    value1 = SizeT8{8};
    value2 = SizeT8{3};

    value1.ExtendedGCD(value2, x, y);

    test.IsEqual(SizeT64{value1}, SizeT64{1}, __LINE__);
    test.IsEqual(SizeT64{value2}, SizeT64{0}, __LINE__);
    test.IsEqual(SizeT64{x.Value}, SizeT64{1}, __LINE__);
    test.IsTrue(x.Negative, __LINE__);
    test.IsEqual(SizeT64{y.Value}, SizeT64{3}, __LINE__);
    test.IsFalse(y.Negative, __LINE__);

    value1 = SizeT32{1000};
    value2 = SizeT8{3};

    value1.ExtendedGCD(value2, x, y);

    test.IsEqual(SizeT64{value1}, SizeT64{1}, __LINE__);
    test.IsEqual(SizeT64{value2}, SizeT64{0}, __LINE__);
    test.IsEqual(SizeT64{x.Value}, SizeT64{1}, __LINE__);
    test.IsFalse(x.Negative, __LINE__);
    test.IsEqual(SizeT64{y.Value}, SizeT64{333}, __LINE__);
    test.IsTrue(y.Negative, __LINE__);

    value1 = SizeT8{17};
    value2 = SizeT16{3120};

    value1.ExtendedGCD(value2, x, y);

    test.IsEqual(SizeT64{value1}, SizeT64{1}, __LINE__);
    test.IsEqual(SizeT64{value2}, SizeT64{0}, __LINE__);
    test.IsEqual(SizeT64{x.Value}, SizeT64{367}, __LINE__);
    test.IsTrue(x.Negative, __LINE__);
    test.IsEqual(SizeT64{y.Value}, SizeT64{2}, __LINE__);
    test.IsFalse(y.Negative, __LINE__);

    value1 = 12200160415121876738ULL;
    value2 = 7540113804746346429ULL;

    value1.ExtendedGCD(value2, x, y);

    test.IsEqual(SizeT64{value1}, SizeT64{1ULL}, __LINE__);
    test.IsEqual(SizeT64{value2}, SizeT64{0}, __LINE__);
    test.IsEqual(SizeT64{x.Value}, SizeT64{2880067194370816120ULL}, __LINE__);
    test.IsTrue(x.Negative, __LINE__);
    test.IsEqual(SizeT64{y.Value}, SizeT64{4660046610375530309ULL}, __LINE__);
    test.IsFalse(y.Negative, __LINE__);

    value1 = 4660046610375530309ULL;
    value2 = 7540113804746346429ULL;

    value1.ExtendedGCD(value2, x, y);

    test.IsEqual(SizeT64{value1}, SizeT64{1}, __LINE__);
    test.IsEqual(SizeT64{value2}, SizeT64{0}, __LINE__);
    test.IsEqual(SizeT64{x.Value}, SizeT64{2880067194370816120}, __LINE__);
    test.IsTrue(x.Negative, __LINE__);
    test.IsEqual(SizeT64{y.Value}, SizeT64{1779979416004714189}, __LINE__);
    test.IsFalse(y.Negative, __LINE__);

    value1 = 7540113804746346429ULL; // F92
    value2 = 4660046610375530309ULL; // F91

    value1.ExtendedGCD(value2, x, y);

    test.IsEqual(SizeT64{value1}, SizeT64{1}, __LINE__);
    test.IsEqual(SizeT64{value2}, SizeT64{0}, __LINE__);
    test.IsEqual(SizeT64{x.Value}, SizeT64{1779979416004714189}, __LINE__);
    test.IsFalse(x.Negative, __LINE__);
    test.IsEqual(SizeT64{y.Value}, SizeT64{2880067194370816120}, __LINE__);
    test.IsTrue(y.Negative, __LINE__);

    value1 = 9223372036854775807ULL; // INT64_MAX
    value2 = 9223372036854775806ULL;

    value1.ExtendedGCD(value2, x, y);

    test.IsEqual(SizeT64{value1}, SizeT64{1}, __LINE__);
    test.IsEqual(SizeT64{value2}, SizeT64{0}, __LINE__);
    test.IsEqual(SizeT64{x.Value}, SizeT64{1}, __LINE__);
    test.IsFalse(x.Negative, __LINE__);
    test.IsEqual(SizeT64{y.Value}, SizeT64{1}, __LINE__);
    test.IsTrue(y.Negative, __LINE__);

    value1 = 9223372036854775807ULL; // INT64_MAX
    value2 = 4660046610375530309ULL; // F91

    value1.ExtendedGCD(value2, x, y);

    test.IsEqual(SizeT64{value1}, SizeT64{1}, __LINE__);
    test.IsEqual(SizeT64{value2}, SizeT64{0}, __LINE__);
    test.IsEqual(SizeT64{x.Value}, SizeT64{801827198034725995}, __LINE__);
    test.IsFalse(x.Negative, __LINE__);
    test.IsEqual(SizeT64{y.Value}, SizeT64{1587012142813553796}, __LINE__);
    test.IsTrue(y.Negative, __LINE__);

    value1 = 12345ULL;
    value2 = 12345ULL;

    value1.ExtendedGCD(value2, x, y);

    test.IsEqual(SizeT64{value1}, SizeT64{12345}, __LINE__);
    test.IsEqual(SizeT64{value2}, SizeT64{0}, __LINE__);
    test.IsEqual(SizeT64{x.Value}, SizeT64{0}, __LINE__);
    test.IsFalse(x.Negative, __LINE__);
    test.IsEqual(SizeT64{y.Value}, SizeT64{1}, __LINE__);
    test.IsFalse(y.Negative, __LINE__);

    value1 = 0ULL;
    value2 = 0ULL;

    value1.ExtendedGCD(value2, x, y);

    test.IsEqual(SizeT64{value1}, SizeT64{0}, __LINE__);
    test.IsEqual(SizeT64{value2}, SizeT64{0}, __LINE__);
    test.IsEqual(SizeT64{x.Value}, SizeT64{1}, __LINE__);
    test.IsFalse(x.Negative, __LINE__);
    test.IsEqual(SizeT64{y.Value}, SizeT64{0}, __LINE__);
    test.IsFalse(y.Negative, __LINE__);

    value1 = 0ULL;
    value2 = 7ULL;

    value1.ExtendedGCD(value2, x, y);

    test.IsEqual(SizeT64{value1}, SizeT64{7}, __LINE__);
    test.IsEqual(SizeT64{value2}, SizeT64{0}, __LINE__);
    test.IsEqual(SizeT64{x.Value}, SizeT64{0}, __LINE__);
    test.IsFalse(x.Negative, __LINE__);
    test.IsEqual(SizeT64{y.Value}, SizeT64{1}, __LINE__);
    test.IsFalse(y.Negative, __LINE__);

    value1 = 7ULL;
    value2 = 0ULL;

    value1.ExtendedGCD(value2, x, y);

    test.IsEqual(SizeT64{value1}, SizeT64{7}, __LINE__);
    test.IsEqual(SizeT64{value2}, SizeT64{0}, __LINE__);
    test.IsEqual(SizeT64{x.Value}, SizeT64{1}, __LINE__);
    test.IsFalse(x.Negative, __LINE__);
    test.IsEqual(SizeT64{y.Value}, SizeT64{0}, __LINE__);
    test.IsFalse(y.Negative, __LINE__);

    value1 = 18446744073709551615ULL;
    value2 = 18446744073709551615ULL;

    value1.ExtendedGCD(value2, x, y);

    test.IsEqual(SizeT64{value1}, SizeT64{18446744073709551615ULL}, __LINE__);
    test.IsEqual(SizeT64{value2}, SizeT64{0}, __LINE__);
    test.IsEqual(SizeT64{x.Value}, SizeT64{0}, __LINE__);
    test.IsFalse(x.Negative, __LINE__);
    test.IsEqual(SizeT64{y.Value}, SizeT64{1}, __LINE__);
    test.IsFalse(y.Negative, __LINE__);

    value1 = 18446744073709551614ULL;
    value2 = 18446744073709551615ULL;

    value1.ExtendedGCD(value2, x, y);

    test.IsEqual(SizeT64{value1}, SizeT64{1}, __LINE__);
    test.IsEqual(SizeT64{value2}, SizeT64{0}, __LINE__);
    test.IsEqual(SizeT64{x.Value}, SizeT64{1}, __LINE__);
    test.IsTrue(x.Negative, __LINE__);
    test.IsEqual(SizeT64{y.Value}, SizeT64{1}, __LINE__);
    test.IsFalse(y.Negative, __LINE__);

    value1 = 18446744073709551615ULL;
    value2 = 18446744073709551614ULL;

    value1.ExtendedGCD(value2, x, y);

    test.IsEqual(SizeT64{value1}, SizeT64{1}, __LINE__);
    test.IsEqual(SizeT64{value2}, SizeT64{0}, __LINE__);
    test.IsEqual(SizeT64{x.Value}, SizeT64{1}, __LINE__);
    test.IsFalse(x.Negative, __LINE__);
    test.IsEqual(SizeT64{y.Value}, SizeT64{1}, __LINE__);
    test.IsTrue(y.Negative, __LINE__);

    // for (SizeT64 a = 1; a < 10000U; ++a) {
    //     for (SizeT64 m = 2; m < 10000U; ++m) {
    //         value1 = a;
    //         value2 = m;

    //         if (value1.ModInverse(value2)) {
    //             test.IsEqual(((a * SizeT64{value1}) % m), 1, __LINE__);
    //         }
    //     }
    // }

    value1 = 1ULL;
    value2 = 2ULL;

    inv = value1.ModInverse(value2);
    test.IsEqual(SizeT64{value1}, SizeT64{1}, __LINE__);
    test.IsTrue(inv, __LINE__);

    value1 = 1ULL;
    value2 = 17ULL;

    inv = value1.ModInverse(value2);
    test.IsEqual(SizeT64{value1}, SizeT64{1}, __LINE__);
    test.IsTrue(inv, __LINE__);

    value1 = 2ULL;
    value2 = 5ULL;

    inv = value1.ModInverse(value2);
    test.IsEqual(SizeT64{value1}, SizeT64{3}, __LINE__);
    test.IsTrue(inv, __LINE__);

    value1 = 3ULL;
    value2 = 11ULL;

    inv = value1.ModInverse(value2);
    test.IsEqual(SizeT64{value1}, SizeT64{4}, __LINE__);
    test.IsTrue(inv, __LINE__);

    value1 = 7ULL;
    value2 = 13ULL;

    inv = value1.ModInverse(value2);
    test.IsEqual(SizeT64{value1}, SizeT64{2}, __LINE__);
    test.IsTrue(inv, __LINE__);

    value1 = 8ULL;
    value2 = 17ULL;

    inv = value1.ModInverse(value2);
    test.IsEqual(SizeT64{value1}, SizeT64{15}, __LINE__);
    test.IsTrue(inv, __LINE__);

    value1 = 17ULL;
    value2 = 3120ULL;

    inv = value1.ModInverse(value2);
    test.IsEqual(SizeT64{value1}, SizeT64{2753}, __LINE__);
    test.IsTrue(inv, __LINE__);

    value1 = 65537ULL;
    value2 = 3120ULL;

    inv = value1.ModInverse(value2);
    test.IsEqual(SizeT64{value1}, SizeT64{2753}, __LINE__);
    test.IsTrue(inv, __LINE__);

    value1 = 3ULL;
    value2 = 1000ULL;

    inv = value1.ModInverse(value2);
    test.IsEqual(SizeT64{value1}, SizeT64{667}, __LINE__);
    test.IsTrue(inv, __LINE__);

    value1 = 999ULL;
    value2 = 1000ULL;

    inv = value1.ModInverse(value2);
    test.IsEqual(SizeT64{value1}, SizeT64{999}, __LINE__);
    test.IsTrue(inv, __LINE__);

    value1 = 1000ULL;
    value2 = 3ULL;

    inv = value1.ModInverse(value2);
    test.IsEqual(SizeT64{value1}, SizeT64{1}, __LINE__);
    test.IsTrue(inv, __LINE__);

    value1 = 2ULL;
    value2 = 4ULL;

    inv = value1.ModInverse(value2);
    test.IsEqual(SizeT64{value1}, SizeT64{2}, __LINE__);
    test.IsFalse(inv, __LINE__);

    value1 = 6ULL;
    value2 = 15ULL;

    inv = value1.ModInverse(value2);
    test.IsEqual(SizeT64{value1}, SizeT64{3}, __LINE__);
    test.IsFalse(inv, __LINE__);

    value1 = 21ULL;
    value2 = 7ULL;

    inv = value1.ModInverse(value2);
    test.IsEqual(SizeT64{value1}, SizeT64{7}, __LINE__);
    test.IsFalse(inv, __LINE__);

    value1 = 99ULL;
    value2 = 78ULL;

    inv = value1.ModInverse(value2);
    test.IsEqual(SizeT64{value1}, SizeT64{3}, __LINE__);
    test.IsFalse(inv, __LINE__);

    value1 = 0ULL;
    value2 = 7ULL;

    inv = value1.ModInverse(value2);
    test.IsEqual(SizeT64{value1}, SizeT64{7}, __LINE__);
    test.IsFalse(inv, __LINE__);

    value1 = 7ULL;
    value2 = 0ULL;

    inv = value1.ModInverse(value2);
    test.IsEqual(SizeT64{value1}, SizeT64{7}, __LINE__);
    test.IsFalse(inv, __LINE__);

    value1 = 0U;
    value2 = 0U;

    inv = value1.ModInverse(value2);
    test.IsEqual(SizeT64{value1}, SizeT64{0}, __LINE__);
    test.IsFalse(inv, __LINE__);

    value1 = 0U;
    value2 = 0U;

    inv = value1.ModInverse(value2);
    test.IsEqual(SizeT64{value1}, SizeT64{0}, __LINE__);
    test.IsFalse(inv, __LINE__);

    value1 = 4660046610375530309ULL;
    value2 = 7540113804746346429ULL;

    inv = value1.ModInverse(value2);
    test.IsEqual(SizeT64{value1}, SizeT64{4660046610375530309}, __LINE__);
    test.IsTrue(inv, __LINE__);

    value1 = 7540113804746346429ULL;
    value2 = 4660046610375530309ULL;

    inv = value1.ModInverse(value2);
    test.IsEqual(SizeT64{value1}, SizeT64{1779979416004714189}, __LINE__);
    test.IsTrue(inv, __LINE__);

    value1 = 9223372036854775806ULL;
    value2 = 9223372036854775807ULL;

    inv = value1.ModInverse(value2);
    test.IsEqual(SizeT64{value1}, SizeT64{9223372036854775806}, __LINE__);
    test.IsTrue(inv, __LINE__);

    value1 = 9223372036854775807ULL;
    value2 = 9223372036854775806ULL;

    inv = value1.ModInverse(value2);
    test.IsEqual(SizeT64{value1}, SizeT64{1}, __LINE__);
    test.IsTrue(inv, __LINE__);

    value1 = 18446744073709551614ULL;
    value2 = 18446744073709551615ULL;

    inv = value1.ModInverse(value2);
    test.IsEqual(SizeT64{value1}, SizeT64{18446744073709551614ULL}, __LINE__);
    test.IsTrue(inv, __LINE__);

    value1 = 18446744073709551615ULL;
    value2 = 18446744073709551614ULL;

    inv = value1.ModInverse(value2);
    test.IsEqual(SizeT64{value1}, SizeT64{1}, __LINE__);
    test.IsTrue(inv, __LINE__);

    // Exhaustively validate division-free inverse results and the documented
    // GCD result on failure for small odd and even moduli.
    for (SizeT64 m = 2U; m < 48U; ++m) {
        for (SizeT64 a = 0U; a < 96U; ++a) {
            SizeT64 left  = a;
            SizeT64 right = m;

            while (right != 0U) {
                const SizeT64 remainder = (left % right);
                left                    = right;
                right                   = remainder;
            }

            value1 = a;
            value2 = m;
            inv    = value1.ModInverse(value2);

            if (left == 1U) {
                test.IsTrue(inv, __LINE__);
                test.IsEqual((a * SizeT64{value1}) % m, 1U, __LINE__);
            } else {
                test.IsFalse(inv, __LINE__);
                test.IsEqual(SizeT64{value1}, left, __LINE__);
            }
        }
    }

    // Exercise bulk trailing-zero removal across multiple 8-bit limbs.
    using WideBigInt = BigInt_8_128;

    WideBigInt wide_value{};
    WideBigInt wide_modulus{};
    WideBigInt original{};
    WideBigInt check{};
    WideBigInt expected{};

    // Both inputs are even, with different powers of two:
    // gcd(21 * 2^75, 35 * 2^74) = 7 * 2^74.
    wide_value = 21U;
    wide_value.ShiftLeft(75U);
    wide_modulus = 35U;
    wide_modulus.ShiftLeft(74U);

    inv      = wide_value.ModInverse(wide_modulus);
    expected = 7U;
    expected.ShiftLeft(74U);

    test.IsFalse(inv, __LINE__);
    test.IsTrue(wide_value == expected, __LINE__);

    // A large power of two in the input exercises bulk shifting of *this*;
    // the odd modulus keeps the inverse valid.
    wide_value = 3U;
    wide_value.ShiftLeft(70U);
    original.Copy(wide_value);
    wide_modulus = 101U;

    inv = wide_value.ModInverse(wide_modulus);
    check.Copy(original);
    check.ModMul(wide_value, wide_modulus);

    test.IsTrue(inv, __LINE__);
    test.IsEqual(SizeT32{check}, 1U, __LINE__);

    // A large power of two in the modulus exercises bulk shifting of v.
    wide_value = 3U;
    original.Copy(wide_value);
    wide_modulus = 25U;
    wide_modulus.ShiftLeft(70U);

    inv = wide_value.ModInverse(wide_modulus);
    check.Copy(original);
    check.ModMul(wide_value, wide_modulus);

    test.IsTrue(inv, __LINE__);
    test.IsEqual(SizeT32{check}, 1U, __LINE__);

    // Exercise FindFirstBit() and variable-distance shifts with every limb
    // width supported by BigInt, including multi-limb values.
    TestModInverseBulkShifts<BigInt_8_128>(test);
    TestModInverseBulkShifts<BigInt_16_128>(test);
    TestModInverseBulkShifts<BigInt_32_128>(test);
    TestModInverseBulkShifts<BigInt_64_128>(test);
}

struct DoubleWidthDivisionVector {
    SizeT64 Divisor;
    SizeT64 High;
    SizeT64 Low;
    SizeT64 Quotient;
    SizeT64 Remainder;
};

static SizeT64 NextDoubleWidthTestValue(SizeT64 &state) noexcept {
    state ^= (state << 13U);
    state ^= (state >> 7U);
    state ^= (state << 17U);

    return state;
}

static bool IsDoubleWidthDivisionConsistent(const SizeT64 high, const SizeT64 low, const SizeT64 divisor,
                                            const SizeT64 quotient, const SizeT64 remainder) noexcept {
    SizeT64 product_low  = quotient;
    SizeT64 product_high = DoubleWidthArithmetic<SizeT64, 64U>::MultiplyFallback(product_low, divisor);

    product_low += remainder;
    product_high += static_cast<SizeT64>(product_low < remainder);

    return ((remainder < divisor) && (product_high == high) && (product_low == low));
}

static void TestBigInt17(QTest &test) {
    using DW64 = DoubleWidthArithmetic<SizeT64, 64U>;
    using DW32 = DoubleWidthArithmetic<SizeT32, 64U>;

    static constexpr DoubleWidthDivisionVector DIVISION_VECTORS[] = {
        {0xFFFFFFFFFFFFFFFFULL, 0xF8FD0016351AC3E1ULL, 0x4FA794552D7C87FAULL, 0xF8FD0016351AC3E2ULL,
         0x48A4946B62974BDCULL},
        {0xFFFFFFFFFFFFFFFFULL, 0x7436A02AB71EE437ULL, 0x992CB64CFDF7B997ULL, 0x7436A02AB71EE438ULL,
         0x0D635677B5169DCFULL},
        {0xFFFFFFFFFFFFFFFFULL, 0x891EA0BF036C86A2ULL, 0xD47C48ECB9FA1F81ULL, 0x891EA0BF036C86A3ULL,
         0x5D9AE9ABBD66A624ULL},
        {0xDFB054C2AAC2F10BULL, 0xDFB054C2AAC2F102ULL, 0xA3C6DA9A44884B35ULL, 0xFFFFFFFFFFFFFFF6ULL,
         0x60AA2A34F025B5A3ULL},
        {0xF9BA600114B40B33ULL, 0xF9BA600114B40B2DULL, 0xDE83B03D5249FA58ULL, 0xFFFFFFFFFFFFFFFAULL,
         0xB8E1F043CE823D8AULL},
        {0xE443A65FDFD0961FULL, 0xE443A65FDFD0961BULL, 0x900093B48E50A9B7ULL, 0xFFFFFFFFFFFFFFFCULL,
         0x210F2D340D930233ULL},
        {0x8000000000000001ULL, 0x8000000000000000ULL, 0xFFFFFFFFFFFFFFFFULL, 0xFFFFFFFFFFFFFFFFULL,
         0x8000000000000000ULL},
        {0xFFFFFFFFFFFFFFFFULL, 0xFFFFFFFFFFFFFFFEULL, 0xFFFFFFFFFFFFFFFFULL, 0xFFFFFFFFFFFFFFFFULL,
         0xFFFFFFFFFFFFFFFEULL},
        {0x8000000000000000ULL, 0x7FFFFFFFFFFFFFFFULL, 0xFFFFFFFFFFFFFFFFULL, 0xFFFFFFFFFFFFFFFFULL,
         0x7FFFFFFFFFFFFFFFULL},
        {0x0000000000000001ULL, 0x0000000000000000ULL, 0xFFFFFFFFFFFFFFFFULL, 0xFFFFFFFFFFFFFFFFULL,
         0x0000000000000000ULL},
    };

    for (const DoubleWidthDivisionVector &vector : DIVISION_VECTORS) {
        const SizeT32 shift = (63U - Platform::FindLastBit(vector.Divisor));

        SizeT64 high = vector.High;
        SizeT64 low  = vector.Low;

        DW64::Divide(high, low, vector.Divisor, shift); // Backend selected for this target.
        test.IsEqual(low, vector.Quotient, __LINE__);
        test.IsEqual(high, vector.Remainder, __LINE__);

        high = vector.High;
        low  = vector.Low;

        DW64::DivideFallback(high, low, vector.Divisor, shift); // Portable algorithm, always compiled.
        test.IsEqual(low, vector.Quotient, __LINE__);
        test.IsEqual(high, vector.Remainder, __LINE__);
    }

    SizeT64 state = 0x9E3779B97F4A7C15ULL;
    SizeT32 index = 0;

    do {
        SizeT64 divisor = NextDoubleWidthTestValue(state);

        // Half of the divisors are above 2^63 (the only range where the partial remainder can wrap) and odd.
        divisor |= static_cast<SizeT64>((index & 1U) == 0U) ? 0x8000000000000001ULL : 1ULL;

        // A quarter of the dividends use the largest high limb.
        const SizeT64 high_limb = ((index & 3U) == 0U) ? (divisor - 1ULL) : (NextDoubleWidthTestValue(state) % divisor);
        const SizeT64 low_limb  = NextDoubleWidthTestValue(state);
        const SizeT32 shift     = (63U - Platform::FindLastBit(divisor));

        SizeT64 high = high_limb;
        SizeT64 low  = low_limb;

        DW64::Divide(high, low, divisor, shift);
        test.IsTrue(IsDoubleWidthDivisionConsistent(high_limb, low_limb, divisor, low, high), __LINE__);

        high = high_limb;
        low  = low_limb;

        DW64::DivideFallback(high, low, divisor, shift);
        test.IsTrue(IsDoubleWidthDivisionConsistent(high_limb, low_limb, divisor, low, high), __LINE__);

        ++index;
    } while (index < 20000U);

    // 32-bit limbs use the same portable algorithm on 32-bit targets; native 64-bit arithmetic is the reference.
    index = 0;

    do {
        const SizeT32 divisor =
            static_cast<SizeT32>(NextDoubleWidthTestValue(state)) | (((index & 1U) == 0U) ? 0x80000001U : 1U);
        const SizeT32 high_limb =
            (((index & 3U) == 0U) ? (divisor - 1U) : static_cast<SizeT32>(NextDoubleWidthTestValue(state) % divisor));
        const SizeT32 low_limb = static_cast<SizeT32>(NextDoubleWidthTestValue(state));
        const SizeT64 dividend = ((static_cast<SizeT64>(high_limb) << 32U) | low_limb);

        SizeT32 high = high_limb;
        SizeT32 low  = low_limb;

        DW32::DivideFallback(high, low, divisor, (31U - Platform::FindLastBit(divisor)));
        test.IsEqual(low, static_cast<SizeT32>(dividend / divisor), __LINE__);
        test.IsEqual(high, static_cast<SizeT32>(dividend % divisor), __LINE__);

        ++index;
    } while (index < 20000U);
}

static void TestBigInt18(QTest &test) {
    using DW64 = DoubleWidthArithmetic<SizeT64, 64U>;

    SizeT64 low  = 0xFFFFFFFFFFFFFFFFULL;
    SizeT64 high = DW64::Multiply(low, 0xFFFFFFFFFFFFFFFFULL);

    test.IsEqual(low, SizeT64{1}, __LINE__);
    test.IsEqual(high, SizeT64{0xFFFFFFFFFFFFFFFEULL}, __LINE__);

    low  = 0xFFFFFFFFFFFFFFFFULL;
    high = DW64::Square(low);

    test.IsEqual(low, SizeT64{1}, __LINE__);
    test.IsEqual(high, SizeT64{0xFFFFFFFFFFFFFFFEULL}, __LINE__);

    low  = 0x100000000ULL;
    high = DW64::Multiply(low, 0x100000000ULL); // 2^32 * 2^32 = 2^64

    test.IsEqual(low, SizeT64{0}, __LINE__);
    test.IsEqual(high, SizeT64{1}, __LINE__);

    SizeT64 state = 0xD1B54A32D192ED03ULL;
    SizeT32 index = 0;

    do {
        SizeT64 left  = NextDoubleWidthTestValue(state);
        SizeT64 right = NextDoubleWidthTestValue(state);

        // Mix in values with long runs of identical bits.
        switch (index & 7U) {
            case 0U:
                left = 0ULL;
                break;
            case 1U:
                left = ~SizeT64{0};
                break;
            case 2U:
                right = (SizeT64{1} << (right & 63ULL)) - 1ULL;
                break;
            case 3U:
                left = (SizeT64{1} << (left & 63ULL));
                break;
            default:
                break;
        }

        SizeT64 expected_low  = left;
        SizeT64 expected_high = DW64::MultiplyFallback(expected_low, right);
        SizeT64 actual_low    = left;
        SizeT64 actual_high   = DW64::Multiply(actual_low, right);

        test.IsEqual(actual_low, expected_low, __LINE__);
        test.IsEqual(actual_high, expected_high, __LINE__);

        expected_low  = left;
        expected_high = DW64::SquareFallback(expected_low);
        actual_low    = left;
        actual_high   = DW64::Square(actual_low);

        test.IsEqual(actual_low, expected_low, __LINE__);
        test.IsEqual(actual_high, expected_high, __LINE__);

        ++index;
    } while (index < 20000U);
}

static void TestBigInt19(QTest &test) {
    BigInt_8_64  b_int_a{};
    BigInt_8_64  b_int_b{};
    BigInt_8_128 b_int_c{};

    // --------------------------------------------------
    // 0x010000 - 0x00FF01 = 0x0000FF
    // Borrow propagates through two limbs.
    // --------------------------------------------------

    b_int_a.Storage()[0] = 0x00;
    b_int_a.Storage()[1] = 0x00;
    b_int_a.Storage()[2] = 0x01;
    b_int_a.SetIndex(2);

    b_int_b.Storage()[0] = 0x01;
    b_int_b.Storage()[1] = 0xFF;
    b_int_b.SetIndex(1);

    b_int_a.Subtract(b_int_b);

    test.IsEqual(b_int_a.Storage()[0], SizeT8{0xFF}, __LINE__);
    test.IsEqual(b_int_a.Storage()[1], SizeT8{0x00}, __LINE__);
    test.IsEqual(b_int_a.Storage()[2], SizeT8{0x00}, __LINE__);
    test.IsEqual(b_int_a.Index(), 0U, __LINE__);
    test.IsEqual(SizeT32(b_int_a), 255U, __LINE__);

    // --------------------------------------------------
    // 0x01000000 - 0x00000001 = 0x00FFFFFF
    // Borrow propagates through three zero limbs.
    // --------------------------------------------------
    b_int_a.Clear();
    b_int_b.Clear();

    b_int_a.Storage()[0] = 0x00;
    b_int_a.Storage()[1] = 0x00;
    b_int_a.Storage()[2] = 0x00;
    b_int_a.Storage()[3] = 0x01;
    b_int_a.SetIndex(3);

    b_int_b.Storage()[0] = 0x01;
    b_int_b.SetIndex(0);

    b_int_a.Subtract(b_int_b);

    test.IsEqual(b_int_a.Storage()[0], SizeT8{0xFF}, __LINE__);
    test.IsEqual(b_int_a.Storage()[1], SizeT8{0xFF}, __LINE__);
    test.IsEqual(b_int_a.Storage()[2], SizeT8{0xFF}, __LINE__);
    test.IsEqual(b_int_a.Storage()[3], SizeT8{0x00}, __LINE__);
    test.IsEqual(b_int_a.Index(), 2U, __LINE__);
    test.IsEqual(SizeT32(b_int_a), 16777215U, __LINE__);

    // --------------------------------------------------
    // 0x0100 - 0x0101 = 0xFFFF (16-bit wraparound)
    // --------------------------------------------------
    b_int_a.Clear();
    b_int_b.Clear();

    b_int_a.Storage()[0] = 0x00;
    b_int_a.Storage()[1] = 0x01;
    b_int_a.Storage()[2] = 0x01;
    b_int_a.SetIndex(2);

    b_int_b.Storage()[0] = 0x01;
    b_int_b.Storage()[1] = 0x01;
    b_int_b.Storage()[2] = 0x00;
    b_int_b.SetIndex(2);

    b_int_a.Subtract(b_int_b);

    test.IsEqual(b_int_a.Storage()[0], SizeT8{0xFF}, __LINE__);
    test.IsEqual(b_int_a.Storage()[1], SizeT8{0xFF}, __LINE__);
    test.IsEqual(b_int_a.Storage()[2], SizeT8{0x00}, __LINE__);
    test.IsEqual(b_int_a.Index(), 1U, __LINE__);
    test.IsEqual(SizeT32(b_int_a), 65535U, __LINE__);

    // --------------------------------------------------
    // 0x123456 - 0x001234 = 0x122222
    // --------------------------------------------------
    b_int_a.Clear();
    b_int_b.Clear();

    b_int_a.Storage()[0] = 0x56;
    b_int_a.Storage()[1] = 0x34;
    b_int_a.Storage()[2] = 0x12;
    b_int_a.SetIndex(2);

    b_int_b.Storage()[0] = 0x34;
    b_int_b.Storage()[1] = 0x12;
    b_int_b.SetIndex(1);

    b_int_a.Subtract(b_int_b);

    test.IsEqual(b_int_a.Storage()[0], SizeT8{0x22}, __LINE__);
    test.IsEqual(b_int_a.Storage()[1], SizeT8{0x22}, __LINE__);
    test.IsEqual(b_int_a.Storage()[2], SizeT8{0x12}, __LINE__);
    test.IsEqual(b_int_a.Index(), 2U, __LINE__);
    test.IsEqual(SizeT32(b_int_a), 0x122222U, __LINE__);

    // --------------------------------------------------
    // BigInt_8_128: 0x01000000 - 1 = 0xFFFFFF
    // --------------------------------------------------
    b_int_c.Clear();
    b_int_b.Clear();

    b_int_c.Storage()[0] = 0x00;
    b_int_c.Storage()[1] = 0x00;
    b_int_c.Storage()[2] = 0x00;
    b_int_c.Storage()[3] = 0x01;
    b_int_c.SetIndex(3);

    b_int_b.Storage()[0] = 0x01;
    b_int_b.SetIndex(0);

    b_int_c.Subtract(b_int_b);

    test.IsEqual(b_int_c.Storage()[0], SizeT8{0xFF}, __LINE__);
    test.IsEqual(b_int_c.Storage()[1], SizeT8{0xFF}, __LINE__);
    test.IsEqual(b_int_c.Storage()[2], SizeT8{0xFF}, __LINE__);
    test.IsEqual(b_int_c.Storage()[3], SizeT8{0x00}, __LINE__);
    test.IsEqual(b_int_c.Index(), 2U, __LINE__);
    test.IsEqual(SizeT32(b_int_c), 16777215U, __LINE__);

    // --------------------------------------------------
    // Reverse capacities:
    // BigInt_8_64: 0x01000000 - 1 = 0xFFFFFF
    // --------------------------------------------------
    b_int_c.Clear();
    b_int_b.Clear();

    b_int_b.Storage()[0] = 0x00;
    b_int_b.Storage()[1] = 0x00;
    b_int_b.Storage()[2] = 0x00;
    b_int_b.Storage()[3] = 0x01;
    b_int_b.SetIndex(3);

    b_int_c.Storage()[0] = 0x01;
    b_int_c.SetIndex(0);

    b_int_b.Subtract(b_int_c);

    test.IsEqual(b_int_b.Storage()[0], SizeT8{0xFF}, __LINE__);
    test.IsEqual(b_int_b.Storage()[1], SizeT8{0xFF}, __LINE__);
    test.IsEqual(b_int_b.Storage()[2], SizeT8{0xFF}, __LINE__);
    test.IsEqual(b_int_b.Storage()[3], SizeT8{0x00}, __LINE__);
    test.IsEqual(b_int_b.Index(), 2U, __LINE__);
    test.IsEqual(SizeT32(b_int_b), 16777215U, __LINE__);

    // --------------------------------------------------
    // 1 - 2 = 0xFFFFFFFFFFFFFFFF
    // BigInt_8_64 has 8-bit limbs and 64-bit capacity.
    // --------------------------------------------------
    b_int_a.Clear();
    b_int_b.Clear();

    for (SizeT32 i = 0; i <= b_int_a.MaxIndex(); ++i) {
        b_int_a.Storage()[i] = 0;
    }

    b_int_a.Storage()[0] = 0x01;
    b_int_a.SetIndex(0);

    b_int_b.Storage()[0] = 0x02;
    b_int_b.SetIndex(0);

    b_int_a.Subtract(b_int_b);

    for (SizeT32 i = 0; i <= b_int_a.MaxIndex(); ++i) {
        test.IsEqual(b_int_a.Storage()[i], SizeT8{0xFF}, __LINE__);
    }

    test.IsEqual(b_int_a.Index(), b_int_a.MaxIndex(), __LINE__);
    test.IsEqual(SizeT32(b_int_a), 0xFFFFFFFFU, __LINE__);

    // --------------------------------------------------
    // 0x12345678 - 0x12345678 = 0
    // --------------------------------------------------
    b_int_a.Clear();

    b_int_a.Storage()[0] = 0x78;
    b_int_a.Storage()[1] = 0x56;
    b_int_a.Storage()[2] = 0x34;
    b_int_a.Storage()[3] = 0x12;
    b_int_a.SetIndex(3);

    b_int_a.Subtract(b_int_a);

    test.IsEqual(b_int_a.Storage()[0], SizeT8{0x00}, __LINE__);
    test.IsEqual(b_int_a.Index(), 0U, __LINE__);
    test.IsEqual(SizeT32(b_int_a), 0U, __LINE__);
}

static void TestBigInt20(QTest &test) {
    BigInt_8_64  b_int_a{};
    BigInt_8_64  b_int_b{};
    BigInt_8_128 b_int_r{};
    BigInt_8_128 b_int_r2{};

    b_int_r.SetIndex(BigInt_8_128::MaxIndex());

    b_int_a = 33686018U;
    b_int_b = 33686018U;

    b_int_a.MultiplyFS(b_int_r, b_int_b);

    test.IsEqual(SizeT64(b_int_r), SizeT64{1134747808696324}, __LINE__);

    b_int_a = 0xFFFFFFFFFFFFFFFFULL;
    b_int_b = 0xFFFFFFFFFFFFFFFFULL;

    b_int_a.MultiplyFS(b_int_r, b_int_b);

    test.IsEqual(b_int_r.Storage()[0], SizeT8{0x01}, __LINE__);
    test.IsEqual(b_int_r.Storage()[1], SizeT8{0x00}, __LINE__);
    test.IsEqual(b_int_r.Storage()[7], SizeT8{0x00}, __LINE__);
    test.IsEqual(b_int_r.Storage()[8], SizeT8{0xFE}, __LINE__);
    test.IsEqual(b_int_r.Storage()[9], SizeT8{0xFF}, __LINE__);
    test.IsEqual(b_int_r.Storage()[15], SizeT8{0xFF}, __LINE__);

    b_int_a = 0xFEDCBA9876543210ULL;
    b_int_b = 0x0123456789ABCDEFULL;

    b_int_a.MultiplyFS(b_int_r, b_int_b);

    test.IsEqual(b_int_r.Storage()[0], SizeT8{0xF0}, __LINE__);
    test.IsEqual(b_int_r.Storage()[1], SizeT8{0x8C}, __LINE__);
    test.IsEqual(b_int_r.Storage()[2], SizeT8{0x61}, __LINE__);
    test.IsEqual(b_int_r.Storage()[3], SizeT8{0xE5}, __LINE__);
    test.IsEqual(b_int_r.Storage()[4], SizeT8{0x8F}, __LINE__);
    test.IsEqual(b_int_r.Storage()[5], SizeT8{0xD8}, __LINE__);
    test.IsEqual(b_int_r.Storage()[6], SizeT8{0x36}, __LINE__);
    test.IsEqual(b_int_r.Storage()[7], SizeT8{0x22}, __LINE__);
    test.IsEqual(b_int_r.Storage()[8], SizeT8{0x42}, __LINE__);
    test.IsEqual(b_int_r.Storage()[9], SizeT8{0xD7}, __LINE__);
    test.IsEqual(b_int_r.Storage()[10], SizeT8{0x77}, __LINE__);
    test.IsEqual(b_int_r.Storage()[11], SizeT8{0xAD}, __LINE__);
    test.IsEqual(b_int_r.Storage()[12], SizeT8{0x00}, __LINE__);
    test.IsEqual(b_int_r.Storage()[13], SizeT8{0xFA}, __LINE__);
    test.IsEqual(b_int_r.Storage()[14], SizeT8{0x21}, __LINE__);
    test.IsEqual(b_int_r.Storage()[15], SizeT8{0x01}, __LINE__);

    b_int_a = 0xFF00000000000000ULL;
    b_int_b = 0xFF00000000000000ULL;

    b_int_a.MultiplyFS(b_int_r, b_int_b);

    test.IsEqual(b_int_r.Storage()[14], SizeT8{0x01}, __LINE__);
    test.IsEqual(b_int_r.Storage()[15], SizeT8{0xFE}, __LINE__);

    b_int_a = 0x8000000000000001ULL;
    b_int_b = 0xFFFFFFFFFFFFFFFEULL;

    b_int_a.MultiplyFS(b_int_r, b_int_b);

    test.IsEqual(b_int_r.Storage()[0], SizeT8{0xFE}, __LINE__);
    test.IsEqual(b_int_r.Storage()[1], SizeT8{0xFF}, __LINE__);
    test.IsEqual(b_int_r.Storage()[7], SizeT8{0xFF}, __LINE__);
    test.IsEqual(b_int_r.Storage()[8], SizeT8{0xFF}, __LINE__);
    test.IsEqual(b_int_r.Storage()[14], SizeT8{0xFF}, __LINE__);
    test.IsEqual(b_int_r.Storage()[15], SizeT8{0x7F}, __LINE__);

    b_int_a = 0U;
    b_int_b = 0xFFFFFFFFFFFFFFFFULL;

    b_int_a.MultiplyFS(b_int_r, b_int_b);

    test.IsEqual(SizeT64(b_int_r), SizeT64{0}, __LINE__);
    test.IsEqual(b_int_r.Storage()[8], SizeT8{0}, __LINE__);
    test.IsEqual(b_int_r.Storage()[15], SizeT8{0}, __LINE__);

    b_int_a = 0xFFFFFFFFFFFFFFFFULL;
    b_int_b = 1U;

    b_int_a.MultiplyFS(b_int_r, b_int_b);

    test.IsEqual(SizeT64(b_int_r), SizeT64{0xFFFFFFFFFFFFFFFFULL}, __LINE__);
    test.IsEqual(b_int_r.Storage()[8], SizeT8{0}, __LINE__);
    test.IsEqual(b_int_r.Storage()[15], SizeT8{0}, __LINE__);

    /////////////////////////////////////////////
    b_int_a = 33686018U;

    b_int_a.SquareFS(b_int_r);

    test.IsEqual(SizeT64(b_int_r), SizeT64{1134747808696324}, __LINE__);
    test.IsEqual(b_int_r.Storage()[8], SizeT8{0x00}, __LINE__);

    b_int_a = 0xFFFFFFFFFFFFFFFFULL;

    b_int_a.SquareFS(b_int_r);

    test.IsEqual(b_int_r.Storage()[0], SizeT8{0x01}, __LINE__);
    test.IsEqual(b_int_r.Storage()[1], SizeT8{0x00}, __LINE__);
    test.IsEqual(b_int_r.Storage()[2], SizeT8{0x00}, __LINE__);
    test.IsEqual(b_int_r.Storage()[3], SizeT8{0x00}, __LINE__);
    test.IsEqual(b_int_r.Storage()[4], SizeT8{0x00}, __LINE__);
    test.IsEqual(b_int_r.Storage()[5], SizeT8{0x00}, __LINE__);
    test.IsEqual(b_int_r.Storage()[6], SizeT8{0x00}, __LINE__);
    test.IsEqual(b_int_r.Storage()[7], SizeT8{0x00}, __LINE__);
    test.IsEqual(b_int_r.Storage()[8], SizeT8{0xFE}, __LINE__);
    test.IsEqual(b_int_r.Storage()[9], SizeT8{0xFF}, __LINE__);
    test.IsEqual(b_int_r.Storage()[10], SizeT8{0xFF}, __LINE__);
    test.IsEqual(b_int_r.Storage()[11], SizeT8{0xFF}, __LINE__);
    test.IsEqual(b_int_r.Storage()[12], SizeT8{0xFF}, __LINE__);
    test.IsEqual(b_int_r.Storage()[13], SizeT8{0xFF}, __LINE__);
    test.IsEqual(b_int_r.Storage()[14], SizeT8{0xFF}, __LINE__);
    test.IsEqual(b_int_r.Storage()[15], SizeT8{0xFF}, __LINE__);

    b_int_a = 0xAAAAAAAA55555555ULL;

    b_int_a.SquareFS(b_int_r);

    test.IsEqual(b_int_r.Storage()[0], SizeT8{0x39}, __LINE__);
    test.IsEqual(b_int_r.Storage()[1], SizeT8{0x8E}, __LINE__);
    test.IsEqual(b_int_r.Storage()[2], SizeT8{0xE3}, __LINE__);
    test.IsEqual(b_int_r.Storage()[3], SizeT8{0x38}, __LINE__);
    test.IsEqual(b_int_r.Storage()[4], SizeT8{0x00}, __LINE__);
    test.IsEqual(b_int_r.Storage()[5], SizeT8{0x00}, __LINE__);
    test.IsEqual(b_int_r.Storage()[6], SizeT8{0x00}, __LINE__);
    test.IsEqual(b_int_r.Storage()[7], SizeT8{0x00}, __LINE__);
    test.IsEqual(b_int_r.Storage()[8], SizeT8{0x55}, __LINE__);
    test.IsEqual(b_int_r.Storage()[9], SizeT8{0x55}, __LINE__);
    test.IsEqual(b_int_r.Storage()[10], SizeT8{0x55}, __LINE__);
    test.IsEqual(b_int_r.Storage()[11], SizeT8{0x55}, __LINE__);
    test.IsEqual(b_int_r.Storage()[12], SizeT8{0x71}, __LINE__);
    test.IsEqual(b_int_r.Storage()[13], SizeT8{0x1C}, __LINE__);
    test.IsEqual(b_int_r.Storage()[14], SizeT8{0xC7}, __LINE__);
    test.IsEqual(b_int_r.Storage()[15], SizeT8{0x71}, __LINE__);

    b_int_a = 0xFFFFFFFF00000001ULL;

    b_int_a.SquareFS(b_int_r);

    test.IsEqual(b_int_r.Storage()[0], SizeT8{0x01}, __LINE__);
    test.IsEqual(b_int_r.Storage()[1], SizeT8{0x00}, __LINE__);
    test.IsEqual(b_int_r.Storage()[2], SizeT8{0x00}, __LINE__);
    test.IsEqual(b_int_r.Storage()[3], SizeT8{0x00}, __LINE__);
    test.IsEqual(b_int_r.Storage()[4], SizeT8{0xFE}, __LINE__);
    test.IsEqual(b_int_r.Storage()[5], SizeT8{0xFF}, __LINE__);
    test.IsEqual(b_int_r.Storage()[6], SizeT8{0xFF}, __LINE__);
    test.IsEqual(b_int_r.Storage()[7], SizeT8{0xFF}, __LINE__);
    test.IsEqual(b_int_r.Storage()[8], SizeT8{0x02}, __LINE__);
    test.IsEqual(b_int_r.Storage()[9], SizeT8{0x00}, __LINE__);
    test.IsEqual(b_int_r.Storage()[10], SizeT8{0x00}, __LINE__);
    test.IsEqual(b_int_r.Storage()[11], SizeT8{0x00}, __LINE__);
    test.IsEqual(b_int_r.Storage()[12], SizeT8{0xFE}, __LINE__);
    test.IsEqual(b_int_r.Storage()[13], SizeT8{0xFF}, __LINE__);
    test.IsEqual(b_int_r.Storage()[14], SizeT8{0xFF}, __LINE__);
    test.IsEqual(b_int_r.Storage()[15], SizeT8{0xFF}, __LINE__);

    b_int_a = 0x8000000000000000ULL;

    b_int_a.SquareFS(b_int_r);

    test.IsEqual(SizeT64(b_int_r), SizeT64{0}, __LINE__);
    test.IsEqual(b_int_r.Storage()[14], SizeT8{0x00}, __LINE__);
    test.IsEqual(b_int_r.Storage()[15], SizeT8{0x40}, __LINE__);

    b_int_a = 0U;

    b_int_a.SquareFS(b_int_r);

    test.IsEqual(SizeT64(b_int_r), SizeT64{0}, __LINE__);
    test.IsEqual(b_int_r.Storage()[8], SizeT8{0x00}, __LINE__);
    test.IsEqual(b_int_r.Storage()[15], SizeT8{0x00}, __LINE__);

    b_int_a = 1U;

    b_int_a.SquareFS(b_int_r);

    test.IsEqual(SizeT64(b_int_r), SizeT64{1}, __LINE__);
    test.IsEqual(b_int_r.Storage()[8], SizeT8{0x00}, __LINE__);
    test.IsEqual(b_int_r.Storage()[15], SizeT8{0x00}, __LINE__);

    b_int_a = 0xFEDCBA9876543210ULL;

    b_int_a.SquareFS(b_int_r);
    b_int_a.MultiplyFS(b_int_r2, b_int_a);

    SizeT32 index = 0;

    do {
        test.IsEqual(b_int_r.Storage()[index], b_int_r2.Storage()[index], __LINE__);
        ++index;
    } while (index <= b_int_r.MaxIndex());
}

static void TestBigInt21(QTest &test) {
    BigInt_8_64 b_int_a{};
    BigInt_8_64 b_int_b{};
    BigInt_8_64 b_int_c{};

    b_int_b = 17U;

    // -0 mod 17 = 0
    b_int_a = 0U;
    b_int_c = b_int_a;
    b_int_c.SetIndex(b_int_c.MaxIndex());
    b_int_a.Negate(b_int_b);
    b_int_c.NegateFS(b_int_b);

    test.IsEqual(SizeT64(b_int_a), SizeT64{0}, __LINE__);
    test.IsEqual(SizeT64(b_int_c), SizeT64{0}, __LINE__);

    // -1 mod 17 = 16
    b_int_a = 1U;
    b_int_c = b_int_a;
    b_int_c.SetIndex(b_int_c.MaxIndex());

    b_int_a.Negate(b_int_b);
    b_int_c.NegateFS(b_int_b);
    test.IsEqual(SizeT64(b_int_a), SizeT64{16}, __LINE__);
    test.IsEqual(SizeT64(b_int_c), SizeT64{16}, __LINE__);

    // -5 mod 17 = 12
    b_int_a = 5U;
    b_int_c = b_int_a;
    b_int_c.SetIndex(b_int_c.MaxIndex());

    b_int_a.Negate(b_int_b);
    b_int_c.NegateFS(b_int_b);
    test.IsEqual(SizeT64(b_int_a), SizeT64{12}, __LINE__);
    test.IsEqual(SizeT64(b_int_c), SizeT64{12}, __LINE__);

    // -12 mod 17 = 5
    b_int_a = 12U;
    b_int_c = b_int_a;
    b_int_c.SetIndex(b_int_c.MaxIndex());

    b_int_a.Negate(b_int_b);
    b_int_c.NegateFS(b_int_b);
    test.IsEqual(SizeT64(b_int_a), SizeT64{5}, __LINE__);
    test.IsEqual(SizeT64(b_int_c), SizeT64{5}, __LINE__);

    // -(p-1) mod p = 1
    b_int_a = 16U;
    b_int_c = b_int_a;
    b_int_c.SetIndex(b_int_c.MaxIndex());

    b_int_a.Negate(b_int_b);
    b_int_c.NegateFS(b_int_b);
    test.IsEqual(SizeT64(b_int_a), SizeT64{1}, __LINE__);
    test.IsEqual(SizeT64(b_int_c), SizeT64{1}, __LINE__);

    b_int_b = 0x0100000000000000ULL;
    b_int_a = 1U;
    b_int_c = b_int_a;
    b_int_c.SetIndex(b_int_c.MaxIndex());

    b_int_a.Negate(b_int_b);
    b_int_c.NegateFS(b_int_b);

    test.IsEqual(SizeT64(b_int_a), SizeT64{0x00FFFFFFFFFFFFFFULL}, __LINE__);
    test.IsEqual(SizeT64(b_int_c), SizeT64{0x00FFFFFFFFFFFFFFULL}, __LINE__);

    b_int_b = 0x0100000000000001ULL;
    b_int_a = 2U;
    b_int_c = b_int_a;
    b_int_c.SetIndex(b_int_c.MaxIndex());

    b_int_a.Negate(b_int_b);
    b_int_c.NegateFS(b_int_b);

    test.IsEqual(SizeT64(b_int_a), SizeT64{0x00FFFFFFFFFFFFFFULL}, __LINE__);
    test.IsEqual(SizeT64(b_int_c), SizeT64{0x00FFFFFFFFFFFFFFULL}, __LINE__);

    b_int_b = 0xFFFFFFFFFFFFFFFFULL;
    b_int_a = 0x8000000000000000ULL;
    b_int_c = b_int_a;
    b_int_c.SetIndex(b_int_c.MaxIndex());

    b_int_a.Negate(b_int_b);
    b_int_c.NegateFS(b_int_b);

    test.IsEqual(SizeT64(b_int_a), SizeT64{0x7FFFFFFFFFFFFFFFULL}, __LINE__);
    test.IsEqual(SizeT64(b_int_c), SizeT64{0x7FFFFFFFFFFFFFFFULL}, __LINE__);

    b_int_b = 0xFFFFFFFFFFFFFFFFULL;
    b_int_a = 0xFFFFFFFFFFFFFFFEULL;
    b_int_c = b_int_a;
    b_int_c.SetIndex(b_int_c.MaxIndex());

    b_int_a.Negate(b_int_b);
    b_int_c.NegateFS(b_int_b);

    test.IsEqual(SizeT64(b_int_a), SizeT64{1}, __LINE__);
    test.IsEqual(SizeT64(b_int_c), SizeT64{1}, __LINE__);

    b_int_b = 17U;

    // Condition false: preserve 5.
    b_int_a = 5U;
    b_int_a.NegateConditionalFS(b_int_b, 0);
    test.IsEqual(SizeT64(b_int_a), SizeT64{5}, __LINE__);

    // Condition true: -5 mod 17 = 12.
    b_int_a = 5U;
    b_int_a.NegateConditionalFS(b_int_b, 1U);
    test.IsEqual(SizeT64(b_int_a), SizeT64{12}, __LINE__);

    // Condition true, zero remains zero.
    b_int_a = 0U;
    b_int_a.NegateConditionalFS(b_int_b, 1U);
    test.IsEqual(SizeT64(b_int_a), SizeT64{0}, __LINE__);

    // Condition false, maximum field element remains unchanged.
    b_int_a = 16U;
    b_int_a.NegateConditionalFS(b_int_b, 0);
    test.IsEqual(SizeT64(b_int_a), SizeT64{16}, __LINE__);

    // Condition true: -16 mod 17 = 1.
    b_int_a = 16U;
    b_int_a.NegateConditionalFS(b_int_b, 1U);
    test.IsEqual(SizeT64(b_int_a), SizeT64{1}, __LINE__);
}

static void TestBigInt22(QTest &test) {
    BigInt_8_64 b_int_a{};
    BigInt_8_64 b_int_b{};

    b_int_b = 17U;

    // HalfMod(0, 17) = 0
    b_int_a = 0U;
    b_int_a.HalfMod(b_int_b);
    test.IsEqual(SizeT64(b_int_a), SizeT64{0}, __LINE__);

    b_int_a = 0U;
    b_int_a.HalfModFS(b_int_b);
    test.IsEqual(SizeT64(b_int_a), SizeT64{0}, __LINE__);

    // HalfMod(1, 17) = 9
    b_int_a = 1U;
    b_int_a.HalfMod(b_int_b);
    test.IsEqual(SizeT64(b_int_a), SizeT64{9}, __LINE__);

    b_int_a = 1U;
    b_int_a.HalfModFS(b_int_b);
    test.IsEqual(SizeT64(b_int_a), SizeT64{9}, __LINE__);

    // HalfMod(2, 17) = 1
    b_int_a = 2U;
    b_int_a.HalfMod(b_int_b);
    test.IsEqual(SizeT64(b_int_a), SizeT64{1}, __LINE__);

    b_int_a = 2U;
    b_int_a.HalfModFS(b_int_b);
    test.IsEqual(SizeT64(b_int_a), SizeT64{1}, __LINE__);

    // HalfMod(5, 17) = 11
    b_int_a = 5U;
    b_int_a.HalfMod(b_int_b);
    test.IsEqual(SizeT64(b_int_a), SizeT64{11}, __LINE__);

    b_int_a = 5U;
    b_int_a.HalfModFS(b_int_b);
    test.IsEqual(SizeT64(b_int_a), SizeT64{11}, __LINE__);

    // HalfMod(12, 17) = 6
    b_int_a = 12U;
    b_int_a.HalfMod(b_int_b);
    test.IsEqual(SizeT64(b_int_a), SizeT64{6}, __LINE__);

    b_int_a = 12U;
    b_int_a.HalfModFS(b_int_b);
    test.IsEqual(SizeT64(b_int_a), SizeT64{6}, __LINE__);

    // HalfMod(16, 17) = 8
    b_int_a = 16U;
    b_int_a.HalfMod(b_int_b);
    test.IsEqual(SizeT64(b_int_a), SizeT64{8}, __LINE__);

    b_int_a = 16U;
    b_int_a.HalfModFS(b_int_b);
    test.IsEqual(SizeT64(b_int_a), SizeT64{8}, __LINE__);

    b_int_b = 0xFFFFFFFFFFFFFFFFULL;
    b_int_a = 0xFFFFFFFFFFFFFFFDULL;

    b_int_a.HalfModFS(b_int_b);

    test.IsEqual(SizeT64(b_int_a), SizeT64{0xFFFFFFFFFFFFFFFEULL}, __LINE__);

    b_int_b = 0xFFFFFFFFFFFFFFFFULL;
    b_int_a = 0xFFFFFFFFFFFFFFFDULL;

    b_int_a.HalfMod(b_int_b);

    test.IsEqual(SizeT64(b_int_a), SizeT64{0xFFFFFFFFFFFFFFFEULL}, __LINE__);
}

static void TestBigInt23(QTest &test) {
    SignedBigInt<BigInt_8_64> signed_a{};
    SignedBigInt<BigInt_8_64> signed_b{};

    // +5 + +3 = +8
    signed_a.Value    = 5U;
    signed_a.Negative = false;
    signed_b.Value    = 3U;
    signed_b.Negative = false;

    signed_a.Add(signed_b);

    test.IsEqual(SizeT64(signed_a.Value), SizeT64{8}, __LINE__);
    test.IsEqual(signed_a.Negative, false, __LINE__);

    // -5 + -3 = -8
    signed_a.Value    = 5U;
    signed_a.Negative = true;
    signed_b.Value    = 3U;
    signed_b.Negative = true;

    signed_a.Add(signed_b);

    test.IsEqual(SizeT64(signed_a.Value), SizeT64{8}, __LINE__);
    test.IsEqual(signed_a.Negative, true, __LINE__);

    // +5 + -3 = +2
    signed_a.Value    = 5U;
    signed_a.Negative = false;
    signed_b.Value    = 3U;
    signed_b.Negative = true;

    signed_a.Add(signed_b);

    test.IsEqual(SizeT64(signed_a.Value), SizeT64{2}, __LINE__);
    test.IsEqual(signed_a.Negative, false, __LINE__);

    // +3 + -5 = -2
    signed_a.Value    = 3U;
    signed_a.Negative = false;
    signed_b.Value    = 5U;
    signed_b.Negative = true;

    signed_a.Add(signed_b);

    test.IsEqual(SizeT64(signed_a.Value), SizeT64{2}, __LINE__);
    test.IsEqual(signed_a.Negative, true, __LINE__);

    // +5 + -5 = 0
    signed_a.Value    = 5U;
    signed_a.Negative = false;
    signed_b.Value    = 5U;
    signed_b.Negative = true;

    signed_a.Add(signed_b);

    test.IsEqual(SizeT64(signed_a.Value), SizeT64{0}, __LINE__);
    test.IsEqual(signed_a.Negative, false, __LINE__);

    // -0 + -5 = -5
    signed_a.Value    = 0U;
    signed_a.Negative = true;
    signed_b.Value    = 5U;
    signed_b.Negative = true;

    signed_a.Add(signed_b);

    test.IsEqual(SizeT64(signed_a.Value), SizeT64{5}, __LINE__);
    test.IsEqual(signed_a.Negative, true, __LINE__);

    // +5 - +3 = +2
    signed_a.Value    = 5U;
    signed_a.Negative = false;
    signed_b.Value    = 3U;
    signed_b.Negative = false;

    signed_a.Subtract(signed_b);

    test.IsEqual(SizeT64(signed_a.Value), SizeT64{2}, __LINE__);
    test.IsEqual(signed_a.Negative, false, __LINE__);

    // +3 - +5 = -2
    signed_a.Value    = 3U;
    signed_a.Negative = false;
    signed_b.Value    = 5U;
    signed_b.Negative = false;

    signed_a.Subtract(signed_b);

    test.IsEqual(SizeT64(signed_a.Value), SizeT64{2}, __LINE__);
    test.IsEqual(signed_a.Negative, true, __LINE__);

    // -5 - +3 = -8
    signed_a.Value    = 5U;
    signed_a.Negative = true;
    signed_b.Value    = 3U;
    signed_b.Negative = false;

    signed_a.Subtract(signed_b);

    test.IsEqual(SizeT64(signed_a.Value), SizeT64{8}, __LINE__);
    test.IsEqual(signed_a.Negative, true, __LINE__);

    // +5 - -3 = +8
    signed_a.Value    = 5U;
    signed_a.Negative = false;
    signed_b.Value    = 3U;
    signed_b.Negative = true;

    signed_a.Subtract(signed_b);

    test.IsEqual(SizeT64(signed_a.Value), SizeT64{8}, __LINE__);
    test.IsEqual(signed_a.Negative, false, __LINE__);

    // -5 - -3 = -2
    signed_a.Value    = 5U;
    signed_a.Negative = true;
    signed_b.Value    = 3U;
    signed_b.Negative = true;

    signed_a.Subtract(signed_b);

    test.IsEqual(SizeT64(signed_a.Value), SizeT64{2}, __LINE__);
    test.IsEqual(signed_a.Negative, true, __LINE__);

    // -5 - -5 = 0
    signed_a.Value    = 5U;
    signed_a.Negative = true;
    signed_b.Value    = 5U;
    signed_b.Negative = true;

    signed_a.Subtract(signed_b);

    test.IsEqual(SizeT64(signed_a.Value), SizeT64{0}, __LINE__);
    test.IsEqual(signed_a.Negative, false, __LINE__);

    SignedBigInt<BigInt_8_128> signed_wide{};
    SignedBigInt<BigInt_8_64>  signed_small{};

    // +1000 + -300 = +700
    signed_wide.Value    = 1000U;
    signed_wide.Negative = false;

    signed_small.Value    = 300U;
    signed_small.Negative = true;

    signed_wide.Add(signed_small);

    test.IsEqual(SizeT64(signed_wide.Value), SizeT64{700}, __LINE__);
    test.IsEqual(signed_wide.Negative, false, __LINE__);

    // +300 - +1000 = -700
    signed_wide.Value    = 300U;
    signed_wide.Negative = false;

    signed_small.Value    = 1000U;
    signed_small.Negative = false;

    signed_wide.Subtract(signed_small);

    test.IsEqual(SizeT64(signed_wide.Value), SizeT64{700}, __LINE__);
    test.IsEqual(signed_wide.Negative, true, __LINE__);

    // Exercise carry across the original 64-bit boundary.
    signed_wide.Value    = 0xFFFFFFFFFFFFFFFFULL;
    signed_wide.Negative = false;

    signed_small.Value    = 1U;
    signed_small.Negative = false;

    signed_wide.Add(signed_small);

    test.IsEqual(signed_wide.Value.Storage()[0], SizeT8{0}, __LINE__);
    test.IsEqual(signed_wide.Value.Storage()[7], SizeT8{0}, __LINE__);
    test.IsEqual(signed_wide.Value.Storage()[8], SizeT8{1}, __LINE__);
    test.IsEqual(signed_wide.Negative, false, __LINE__);

    // +5 -> -5
    signed_a.Value    = 5U;
    signed_a.Negative = false;

    signed_a.Negate();

    test.IsEqual(signed_a.Negative, true, __LINE__);

    // -5 -> +5
    signed_a.Negate();

    test.IsEqual(signed_a.Negative, false, __LINE__);

    // -0 -> +0
    signed_a.Value    = 0U;
    signed_a.Negative = true;

    signed_a.Negate();

    test.IsEqual(signed_a.Negative, false, __LINE__);

    // +0 -> +0
    signed_a.Negate();

    test.IsEqual(signed_a.Negative, false, __LINE__);

    signed_a.Value    = 5U;
    signed_a.Negative = false;

    signed_a.Add(signed_a);

    test.IsEqual(signed_a.Negative, false, __LINE__);
    test.IsEqual(SizeT32(signed_a.Value), SizeT32{10}, __LINE__);
}

static void TestBigInt24(QTest &test, StringStream<char> &stream) {
    using Number = BigInt_8_128::NumberType;

    BigInt_8_128 value{};
    BigInt_8_128 right{};
    BigInt_8_128 modulus{};

    // --------------------------------------------------------
    // AddModFS: no modular reduction required.
    // 3 + 5 = 8
    // --------------------------------------------------------

    value   = 3U;
    right   = 5U;
    modulus = 17U;

    value.AddModFS(right, modulus);

    BigIntToStream(stream, value);
    test.IsEqual(stream, "8", __LINE__);

    // --------------------------------------------------------
    // AddModFS: subtraction of modulus required.
    // (13 + 11) % 17 = 7
    // --------------------------------------------------------

    value   = 13U;
    right   = 11U;
    modulus = 17U;

    value.AddModFS(right, modulus);

    BigIntToStream(stream, value);
    test.IsEqual(stream, "7", __LINE__);

    // --------------------------------------------------------
    // AddModFS: carry between 8-bit limbs.
    // (180 + 190) % 200 = 170
    // --------------------------------------------------------

    value   = 180U;
    right   = 190U;
    modulus = 200U;

    value.AddModFS(right, modulus);

    BigIntToStream(stream, value);
    test.IsEqual(stream, "170", __LINE__);

    // --------------------------------------------------------
    // AddModFS: carry beyond the entire storage width.
    // modulus = 2^128 - 1
    // value   = right = modulus - 1
    //
    // (value + right) % modulus = modulus - 2
    // --------------------------------------------------------

    const SizeT32 max_index = BigInt_8_128::MaxIndex();

    modulus.SetIndex(max_index);

    for (SizeT32 index = 0; index <= max_index; ++index) {
        modulus.Storage()[index] = static_cast<Number>(~Number{0});
    }

    value.Copy(modulus);
    value.Subtract(Number{1});

    right.Copy(value);

    value.AddModFS(right, modulus);

    BigIntToStream(stream, value);
    test.IsEqual(stream, "340282366920938463463374607431768211453", __LINE__);

    // --------------------------------------------------------
    // SubtractModFS: no underflow.
    // (13 - 11) % 17 = 2
    // --------------------------------------------------------

    value   = 13U;
    right   = 11U;
    modulus = 17U;

    value.SubtractModFS(right, modulus);

    BigIntToStream(stream, value);
    test.IsEqual(stream, "2", __LINE__);

    // --------------------------------------------------------
    // SubtractModFS: underflow and modular correction.
    // (3 - 9) % 17 = 11
    // --------------------------------------------------------

    value   = 3U;
    right   = 9U;
    modulus = 17U;

    value.SubtractModFS(right, modulus);

    BigIntToStream(stream, value);
    test.IsEqual(stream, "11", __LINE__);

    // --------------------------------------------------------
    // SubtractModFS: borrow across multiple 8-bit limbs.
    // (1 - 256) % 257 = 2
    // --------------------------------------------------------

    value   = 1U;
    right   = 256U;
    modulus = 257U;

    value.SubtractModFS(right, modulus);

    BigIntToStream(stream, value);
    test.IsEqual(stream, "2", __LINE__);

    // --------------------------------------------------------
    // SubtractModFS: borrow across the entire storage width.
    // modulus = 2^128 - 1
    // value   = 0
    // right   = modulus - 1
    //
    // (0 - right) % modulus = 1
    // --------------------------------------------------------

    value.Clear();

    right.Copy(modulus);
    right.Subtract(Number{1});

    value.SubtractModFS(right, modulus);

    BigIntToStream(stream, value);
    test.IsEqual(stream, "1", __LINE__);
}

static void TestBigInt25(QTest &test) {
    {
        BigInt_8_128 value{};
        BigInt_8_128 modulus{17U};

        auto Check = [&](BigInt_8_128::NumberType initial, BigInt_8_128::NumberType condition,
                         BigInt_8_128::NumberType odd, SizeT32 expected) noexcept {
            value = initial;

            value.NegateConditionalMaskFS(modulus, condition, odd);

            test.IsEqual(SizeT32(value), expected, __LINE__);
        };

        Check(5, 0, 0, 0U);
        Check(5, 0, 1, 5U);
        Check(5, 1, 0, 0U);
        Check(5, 1, 1, 12U);

        Check(0, 1, 1, 0U);
        Check(1, 1, 1, 16U);
        Check(16, 1, 1, 1U);
    }

    {
        DivstepTestBigInt modulus{};
        DivstepTestBigInt v{};
        DivstepTestBigInt r{};
        DivstepTestState  f{};
        DivstepTestState  g{};
        DivstepTestBigInt scratch{};

        SizeT64I delta = 0;

        auto Initialize = [&](SizeT64I initial_delta, SizeT64I initial_f, SizeT64I initial_g) noexcept {
            SetUnsigned32(modulus, 17U);

            SetTwosComplement(f, initial_f);
            SetTwosComplement(g, initial_g);

            SetUnsigned32(v, 0U);
            SetUnsigned32(r, 1U);

            delta = initial_delta;
        };

        auto Check = [&](SizeT64I expected_delta, SizeT64I expected_f, SizeT64I expected_g, SizeT32 expected_v,
                         SizeT32 expected_r, SizeT32 line) noexcept {
            test.IsEqual(delta, expected_delta, line);

            test.IsEqual(IsTwosComplement(f, expected_f), true, line);

            test.IsEqual(IsTwosComplement(g, expected_g), true, line);

            test.IsEqual(GetUnsigned32(v), expected_v, line);
            test.IsEqual(GetUnsigned32(r), expected_r, line);
        };

        // --------------------------------------------------------
        // Case 1: delta > 0 and g is odd.
        //
        // (1, 17, 5) -> (0, 5, -6)
        // v = 1
        // r = (1 - 0) / 2 mod 17 = 9
        // --------------------------------------------------------

        Initialize(1, 17, 5);

        DivstepTestBigInt::DivstepFS(delta, f, g, v, r, modulus, scratch);

        Check(0, 5, -6, 1, 9, __LINE__);

        // --------------------------------------------------------
        // Case 2: delta <= 0 and g is odd.
        //
        // (0, 17, 5) -> (1, 17, 11)
        // v = 0
        // r = (1 + 0) / 2 mod 17 = 9
        // --------------------------------------------------------

        Initialize(0, 17, 5);

        DivstepTestBigInt::DivstepFS(delta, f, g, v, r, modulus, scratch);

        Check(1, 17, 11, 0, 9, __LINE__);

        // --------------------------------------------------------
        // Case 3: g is even.
        //
        // (1, 17, 4) -> (2, 17, 2)
        // v = 0
        // r = 1 / 2 mod 17 = 9
        // --------------------------------------------------------

        Initialize(1, 17, 4);

        DivstepTestBigInt::DivstepFS(delta, f, g, v, r, modulus, scratch);

        Check(2, 17, 2, 0, 9, __LINE__);

        // --------------------------------------------------------
        // Case 4: Exercise coefficient addition and subtraction
        // with nonzero coefficients over successive steps.
        //
        // Initial: (1, 17, 7), v=0, r=1
        //
        // Step 1: (0, 7, -5), v=1, r=9
        // Step 2: (1, 7,  1), v=1, r=5
        // Step 3: (0, 1, -3), v=5, r=2
        // Step 4: (1, 1, -1), v=5, r=12
        // --------------------------------------------------------

        Initialize(1, 17, 7);

        DivstepTestBigInt::DivstepFS(delta, f, g, v, r, modulus, scratch);

        Check(0, 7, -5, 1, 9, __LINE__);

        DivstepTestBigInt::DivstepFS(delta, f, g, v, r, modulus, scratch);

        Check(1, 7, 1, 1, 5, __LINE__);

        DivstepTestBigInt::DivstepFS(delta, f, g, v, r, modulus, scratch);

        Check(0, 1, -3, 5, 2, __LINE__);

        DivstepTestBigInt::DivstepFS(delta, f, g, v, r, modulus, scratch);

        Check(1, 1, -1, 5, 12, __LINE__);
    }
    /////////////////////////////////
    {
        using TestBigInt  = DivstepTestBigInt;
        using StateBigInt = DivstepTestState;
        DivstepTestBigInt scratch{};

        constexpr SizeT32 BITS = TestBigInt::TotalBitWidth();

        constexpr SizeT32 DIVSTEP_COUNT = (BITS < 46U) ? ((49U * BITS + 80U) / 17U) : ((49U * BITS + 57U) / 17U);

        static_assert(DIVSTEP_COUNT == 50U);

        auto TestCase = [&](SizeT32 modulus_value, SizeT32 input_value, SizeT32 line) noexcept {
            TestBigInt modulus{};
            TestBigInt v{};
            TestBigInt r{};

            StateBigInt f{};
            StateBigInt g{};

            SetUnsigned32(modulus, modulus_value);

            SetTwosComplement(f, modulus_value);
            SetTwosComplement(g, input_value);

            SetUnsigned32(v, 0U);
            SetUnsigned32(r, 1U);

            SizeT64I delta = 1;

            // Fixed iteration count, independent of the input.
            for (SizeT32 index = 0; index < DIVSTEP_COUNT; ++index) {
                TestBigInt::DivstepFS(delta, f, g, v, r, modulus, scratch);
            }

            const SizeT32 gcd = TestGCD(modulus_value, input_value);

            const bool f_positive = IsTwosComplement(f, static_cast<SizeT64I>(gcd));

            const bool f_negative = IsTwosComplement(f, -static_cast<SizeT64I>(gcd));

            const bool g_zero = IsFixedZero(g);

            test.IsEqual(f_positive | f_negative, true, line);
            test.IsEqual(g_zero, true, line);

            // Verify the coefficient invariants:
            //
            // f = v * original_input (mod modulus)
            // g = r * original_input (mod modulus)

            const SizeT32 v_value = GetUnsigned32(v);
            const SizeT32 r_value = GetUnsigned32(r);

            const SizeT64I signed_f = f_negative ? -static_cast<SizeT64I>(gcd) : static_cast<SizeT64I>(gcd);

            const SizeT32 f_mod = static_cast<SizeT32>((signed_f % modulus_value + modulus_value) % modulus_value);

            const SizeT32 f_coefficient =
                static_cast<SizeT32>((static_cast<SizeT64>(v_value) * input_value) % modulus_value);

            const SizeT32 g_coefficient =
                static_cast<SizeT32>((static_cast<SizeT64>(r_value) * input_value) % modulus_value);

            test.IsEqual(v_value < modulus_value, true, line);
            test.IsEqual(r_value < modulus_value, true, line);

            test.IsEqual(f_mod, f_coefficient, line);
            test.IsEqual(g_coefficient, SizeT32{0}, line);

            // Verify invertibility and the final inverse.
            const bool invertible = (gcd == 1U);

            const bool f_is_one = IsTwosComplement(f, 1) || IsTwosComplement(f, -1);

            test.IsEqual(f_is_one, invertible, line);

            if (invertible) {
                // Find an independent reference inverse by enumeration.
                SizeT32 expected_inverse = 0;
                bool    found            = false;

                for (SizeT32 candidate = 1U; (candidate < modulus_value) && !found; ++candidate) {
                    if (((static_cast<SizeT64>(input_value) * candidate) % modulus_value) == 1U) {
                        expected_inverse = candidate;
                        found            = true;
                    }
                }

                // If f = -1, the inverse is -v modulo modulus.
                const SizeT32 actual_inverse = f_negative ? ((modulus_value - v_value) % modulus_value) : v_value;

                test.IsEqual(found, true, line);
                test.IsEqual(actual_inverse, expected_inverse, line);
            }
        };

        // Exhaustively test all inputs for every odd 8-bit modulus.
        for (SizeT32 modulus = 3U; modulus <= 255U; modulus += 2U) {
            for (SizeT32 input = 0U; input < modulus; ++input) {
                TestCase(modulus, input, __LINE__);
            }
        }

        // Exercise the upper byte and maximum 16-bit modulus capacity.
        TestCase(257U, 0U, __LINE__);
        TestCase(257U, 1U, __LINE__);
        TestCase(257U, 128U, __LINE__);
        TestCase(257U, 256U, __LINE__);

        TestCase(65521U, 0U, __LINE__);
        TestCase(65521U, 1U, __LINE__);
        TestCase(65521U, 32760U, __LINE__);
        TestCase(65521U, 65520U, __LINE__);

        TestCase(65535U, 0U, __LINE__);
        TestCase(65535U, 1U, __LINE__);
        TestCase(65535U, 15U, __LINE__);
        TestCase(65535U, 32768U, __LINE__);
        TestCase(65535U, 65534U, __LINE__);
    }
}

static void TestBigInt26(QTest &test) {
    BigInt_8_128 value{};
    BigInt_8_128 modulus{};

    // 7^-1 mod 17 = 5.
    value   = 7U;
    modulus = 17U;

    value.ModInverseFS(modulus);

    test.IsEqual(SizeT32(value), 5U, __LINE__);

    // 3^-1 mod 17 = 6.
    value   = 3U;
    modulus = 17U;

    value.ModInverseFS(modulus);
    test.IsEqual(SizeT32(value), 6U, __LINE__);

    // 6 has no inverse modulo 15.
    // DivstepFS supports odd composite moduli, not only primes.
    value   = 6U;
    modulus = 15U;

    value.ModInverseFS(modulus);
    test.IsEqual(SizeT32(value), SizeT8{0U}, __LINE__);

    // Zero has no inverse.
    value   = 0U;
    modulus = 17U;

    value.ModInverseFS(modulus);
    test.IsEqual(SizeT32(value), SizeT8{0U}, __LINE__);

    // Input can be greater than modulus.
    // 24^-1 mod 17 = 5.
    value   = 24U;
    modulus = 17U;

    value.ModInverseFS(modulus);
    test.IsEqual(SizeT32(value), 5U, __LINE__);
}

static void TestBigInt27(QTest &test) {
    using BigInt8_16 = BigInt<SizeT8, 16U>;
    using BigInt8_24 = BigInt<SizeT8, 24U>;
    using BigInt8_32 = BigInt<SizeT8, 32U>;

    // Copying a wider value that has no retained nonzero limbs must produce zero.
    {
        BigInt8_24 source{0x010000U};
        BigInt8_16 destination{0xABCDU};

        destination.Copy(source);

        test.IsEqual(destination.Index(), 0U, __LINE__);
        test.IsEqual(destination.Storage()[0], SizeT8{0}, __LINE__);
        test.IsEqual(destination.Storage()[1], SizeT8{0}, __LINE__);
        test.IsTrue(destination.IsZero(), __LINE__);
    }

    // Copying a wider value must preserve every destination limb that fits.
    {
        BigInt8_24 source{0x01ABCDU};
        BigInt8_16 destination{0x1234U};

        destination.Copy(source);

        test.IsEqual(destination.Storage()[0], SizeT8{0xCD}, __LINE__);
        test.IsEqual(destination.Storage()[1], SizeT8{0xAB}, __LINE__);
        test.IsEqual(destination.Index(), 1U, __LINE__);
        test.IsEqual(SizeT16{destination}, SizeT16{0xABCDU}, __LINE__);
    }

    // CopyRange supports an overlapping self-copy toward lower limb indices.
    {
        BigInt8_32 value{0x44332211U};

        value.CopyRange(value, 1U, 3U);

        test.IsEqual(SizeT32{value}, SizeT32{0x00443322U}, __LINE__);
        test.IsEqual(value.Index(), 2U, __LINE__);
    }

    // OR preserves destination limbs above the source's active range.
    {
        BigInt8_32 destination{0x123456U};
        BigInt8_16 source{0xFFU};

        destination.Or(source);

        test.IsEqual(SizeT32{destination}, SizeT32{0x1234FFU}, __LINE__);
        test.IsEqual(destination.Index(), 2U, __LINE__);
        test.IsEqual(destination.Storage()[1], SizeT8{0x34}, __LINE__);
        test.IsEqual(destination.Storage()[2], SizeT8{0x12}, __LINE__);
    }

    // OR does not extend the destination when the source has more active limbs.
    {
        BigInt8_16 destination{0xABCDU};
        BigInt8_24 source{0x123456U};

        destination.Or(source);

        test.IsEqual(SizeT16{destination}, SizeT16{0xBFDFU}, __LINE__);
        test.IsEqual(destination.Index(), 1U, __LINE__);
    }

    // Comparisons support different capacities when the limb widths match.
    {
        BigInt8_16 smaller{0x00FFU};
        BigInt8_24 larger{0x0100U};
        BigInt8_32 equal_value{0x0100U};

        test.IsTrue(BigInt8_16::IsLess(smaller, larger), __LINE__);
        test.IsTrue(BigInt8_24::IsEqual(larger, equal_value), __LINE__);
        test.IsTrue(BigInt8_32::IsGreater(equal_value, smaller), __LINE__);
    }

    // Divide supports the divisor aliasing the original dividend.
    {
        BigInt8_32 dividend{0xABCDU};
        BigInt8_32 remainder{};

        dividend.Divide(remainder, dividend);

        test.IsEqual(dividend.Storage()[0], SizeT8{1U}, __LINE__);
        test.IsEqual(dividend.Index(), 0U, __LINE__);
        test.IsTrue(remainder.IsZero(), __LINE__);
    }

    // Modular exponentiation supports the base and modulus being the same object.
    {
        BigInt8_32 base_and_modulus{7U};
        BigInt8_32 exponent{3U};

        base_and_modulus.ModExp(exponent, base_and_modulus);

        test.IsTrue(base_and_modulus.IsZero(), __LINE__);
        test.IsEqual(exponent.Storage()[0], SizeT8{1U}, __LINE__);
    }

    // A zero exponent must preserve the original modulus during the alias check.
    {
        BigInt8_32 base_and_modulus{7U};
        BigInt8_32 exponent{};

        base_and_modulus.ModExp(exponent, base_and_modulus);

        test.IsEqual(SizeT32{base_and_modulus}, SizeT32{1U}, __LINE__);
        test.IsTrue(exponent.IsZero(), __LINE__);
    }

    // The precomputed-Barrett overload must support the same zero-exponent alias.
    {
        BigInt8_32          base_and_modulus{7U};
        BigInt8_32          exponent{};
        BigInt<SizeT8, 48U> mu{};

        BigInt8_32::ComputeBarrettMu(mu, base_and_modulus);
        base_and_modulus.ModExpBarrett(exponent, base_and_modulus, mu);

        test.IsEqual(SizeT32{base_and_modulus}, SizeT32{1U}, __LINE__);
    }

    // Modulus one still produces zero when base and modulus alias.
    {
        BigInt8_32 base_and_modulus{1U};
        BigInt8_32 exponent{};

        base_and_modulus.ModExp(exponent, base_and_modulus);

        test.IsTrue(base_and_modulus.IsZero(), __LINE__);
    }

    // ModInverseFS reads all modulus limbs before overwriting the current value,
    // so the modulus may alias the input.
    {
        BigInt8_32 value{7U};

        value.ModInverseFS(value);

        test.IsTrue(value.IsZero(), __LINE__);
    }

    // Modular multiplication supports the right operand aliasing the base.
    {
        BigInt8_32 value{5U};
        BigInt8_32 modulus{13U};

        value.ModMul(value, modulus);

        test.IsEqual(SizeT32{value}, SizeT32{12U}, __LINE__);
    }
}

template <typename Number_T, SizeT32 Width_T>
struct BigIntMultiplyAddTestAccess : BigInt<Number_T, Width_T> {
    using Base = BigInt<Number_T, Width_T>;

    static Number_T Test(Number_T a, Number_T b, Number_T c, Number_T d, Number_T accumulator, Number_T carry,
                         Number_T carry_high, Number_T &low, Number_T &upper) noexcept {
        return Base::multiplyAdd(a, b, c, d, accumulator, carry, carry_high, low, upper);
    }
};

template <typename Number_T>
static bool AddMultiplyAddReferenceLimb(Number_T (&result)[3], SizeT32 index, Number_T value) noexcept {
    while (value != 0) {
        if (index >= 3U) {
            return true;
        }

        const Number_T previous = result[index];
        result[index]           = static_cast<Number_T>(previous + value);
        value                   = static_cast<Number_T>(result[index] < previous);
        ++index;
    }

    return false;
}

template <typename Number_T, SizeT32 Width_T>
static bool AddMultiplyAddReferenceProduct(Number_T (&result)[3], Number_T a, Number_T b) noexcept {
    Number_T multiplicand_low  = a;
    Number_T multiplicand_high = 0;
    bool     overflow          = false;

    // Build the product with shift-and-add, independently of the limb backend.
    for (SizeT32 bit = 0; bit < Width_T; ++bit) {
        if ((b & Number_T{1}) != 0) {
            overflow |= AddMultiplyAddReferenceLimb(result, 0U, multiplicand_low);
            overflow |= AddMultiplyAddReferenceLimb(result, 1U, multiplicand_high);
        }

        b >>= 1U;
        multiplicand_high = static_cast<Number_T>((multiplicand_high << 1U) | (multiplicand_low >> (Width_T - 1U)));
        multiplicand_low <<= 1U;
    }

    return overflow;
}

template <typename Number_T, SizeT32 Width_T>
static void TestMultiplyAddCase(QTest &test, Number_T a, Number_T b, Number_T c, Number_T d, Number_T accumulator,
                                Number_T carry, Number_T carry_high) {
    Number_T expected[3]{};
    bool     overflow = false;

    // Build the reference result from two independently calculated products,
    // then add each input limb independently.
    overflow |= AddMultiplyAddReferenceProduct<Number_T, Width_T>(expected, a, b);
    overflow |= AddMultiplyAddReferenceProduct<Number_T, Width_T>(expected, c, d);

    overflow |= AddMultiplyAddReferenceLimb(expected, 0U, accumulator);
    overflow |= AddMultiplyAddReferenceLimb(expected, 0U, carry);
    overflow |= AddMultiplyAddReferenceLimb(expected, 1U, carry_high);

    Number_T       low   = 0;
    Number_T       upper = 0;
    const Number_T middle =
        BigIntMultiplyAddTestAccess<Number_T, Width_T>::Test(a, b, c, d, accumulator, carry, carry_high, low, upper);

    test.IsTrue(!overflow, __LINE__);
    test.IsEqual(low, expected[0], __LINE__);
    test.IsEqual(middle, expected[1], __LINE__);
    test.IsEqual(upper, expected[2], __LINE__);
}

template <typename Number_T, SizeT32 Width_T>
static void TestMultiplyAddWidth(QTest &test) {
    const Number_T max = static_cast<Number_T>(~Number_T{0});

    // All maximum inputs exercise low-limb carry, multiple middle-limb
    // carries, and the highest output limb.
    TestMultiplyAddCase<Number_T, Width_T>(test, max, max, max, max, max, max, max);
    TestMultiplyAddCase<Number_T, Width_T>(test, 0, max, max, 0, max, max, max);
    TestMultiplyAddCase<Number_T, Width_T>(test, max, 1, max, 1, max, max, 0);
    TestMultiplyAddCase<Number_T, Width_T>(test, 1, 1, 1, 1, 0, 0, max);
    TestMultiplyAddCase<Number_T, Width_T>(test, 0, 0, 0, 0, 0, 0, 0);

    // Deterministic varied inputs exercise the carry combinations without
    // relying on a platform-specific wider integer type.
    SizeT64 state = 0x9E3779B97F4A7C15ULL;

    auto next = [&state]() noexcept -> Number_T {
        state ^= (state >> 12U);
        state ^= (state << 25U);
        state ^= (state >> 27U);
        state *= 0x2545F4914F6CDD1DULL;
        return static_cast<Number_T>(state);
    };

    for (SizeT32 index = 0; index < 128U; ++index) {
        TestMultiplyAddCase<Number_T, Width_T>(test, next(), next(), next(), next(), next(), next(), next());
    }
}

static void TestBigInt28(QTest &test) {
    TestMultiplyAddWidth<SizeT8, 8U>(test);
    TestMultiplyAddWidth<SizeT16, 16U>(test);
    TestMultiplyAddWidth<SizeT32, 32U>(test);
    TestMultiplyAddWidth<SizeT64, 64U>(test);
}

static void TestBigInt29(QTest &test) {
    using BigInt8_16 = BigInt<SizeT8, 16U>;
    using BigInt8_32 = BigInt<SizeT8, 32U>;

    // A shorter low product must clear limbs left by a previous wider result.
    {
        BigInt8_16 left{0xFFU};
        BigInt8_16 right{0xFFU};
        BigInt8_32 result{0x12345678U};

        left.MultiplyLow(result, right, 1U);

        test.IsEqual(SizeT32{result}, SizeT32{1U}, __LINE__);
        test.IsEqual(result.Index(), 0U, __LINE__);
        test.IsEqual(result.Storage()[1], SizeT8{0}, __LINE__);
        test.IsEqual(result.Storage()[2], SizeT8{0}, __LINE__);
        test.IsEqual(result.Storage()[3], SizeT8{0}, __LINE__);
    }

    // Requesting zero product limbs clears the previous result.
    {
        BigInt8_16 left{0x1234U};
        BigInt8_16 right{0x5678U};
        BigInt8_32 result{0x12345678U};

        left.MultiplyLow(result, right, 0U);

        test.IsTrue(result.IsZero(), __LINE__);
        test.IsEqual(result.Index(), 0U, __LINE__);
        test.IsEqual(result.Storage()[1], SizeT8{0}, __LINE__);
        test.IsEqual(result.Storage()[2], SizeT8{0}, __LINE__);
        test.IsEqual(result.Storage()[3], SizeT8{0}, __LINE__);
    }

    // Squaring a smaller active value must clear all limbs from a prior result.
    {
        BigInt8_16 source{3U};
        BigInt8_32 result{0x12345678U};

        source.Square(result);

        test.IsEqual(SizeT32{result}, SizeT32{9U}, __LINE__);
        test.IsEqual(result.Index(), 0U, __LINE__);
        test.IsEqual(result.Storage()[1], SizeT8{0}, __LINE__);
        test.IsEqual(result.Storage()[2], SizeT8{0}, __LINE__);
        test.IsEqual(result.Storage()[3], SizeT8{0}, __LINE__);
    }
}

static int RunBigIntTests() {
    StringStream<char> stream{};
    QTest              test{"BigInt.hpp", __FILE__};

    test.PrintGroupName();

    test.Test("BigInt Test 1", TestBigInt1);
    test.Test("BigInt Test 2", TestBigInt2);
    test.Test("BigInt Test 3", TestBigInt3);
    test.Test("BigInt Test 4", TestBigInt4);
    test.Test("BigInt Test 5", TestBigInt5);
    test.Test("BigInt Test 6", TestBigInt6, false, stream);
    test.Test("BigInt Test 7", TestBigInt7, false, stream);
    test.Test("BigInt Test 8", TestBigInt8, false, stream);
    test.Test("BigInt Test 9", TestBigInt9, false, stream);
    test.Test("BigInt Test 10", TestBigInt10, false, stream);
    test.Test("BigInt Test 11", TestBigInt11, false, stream);
    test.Test("BigInt Test 12", TestBigInt12, false, stream);
    test.Test("BigInt Test 13", TestBigInt13, false, stream);
    test.Test("BigInt Test 14", TestBigInt14, false, stream);
    test.Test("BigInt Test 15", TestBigInt15, false, stream);

    test.Test("BigInt Test 16", TestBigInt16, false);
    test.Test("BigInt Test 17", TestBigInt17, false);
    test.Test("BigInt Test 18", TestBigInt18, false);
    test.Test("BigInt Test 19", TestBigInt19, false);
    test.Test("BigInt Test 20", TestBigInt20, false);
    test.Test("BigInt Test 21", TestBigInt21, false);
    test.Test("BigInt Test 22", TestBigInt22, false);
    test.Test("BigInt Test 23", TestBigInt23, false);
    test.Test("BigInt Test 24", TestBigInt24, false, stream);
    test.Test("BigInt Test 25", TestBigInt25, false);
    test.Test("BigInt Test 26", TestBigInt26, false);
    test.Test("BigInt Test 27", TestBigInt27, false);
    test.Test("BigInt Test 28", TestBigInt28, false);
    test.Test("BigInt Test 29", TestBigInt29, false);

    stream.Reset();

    return test.EndTests();
}

} // namespace Test
} // namespace Qentem

#endif
