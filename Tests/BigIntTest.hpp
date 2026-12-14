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
static void BigIntToStream(StringStream<char> &stream, BigInt_T b_int) {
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
    BigInt_8_64 b_int_1{SizeT64{18446460386757245432ULL}};
    BigInt_8_64 b_int_2{SizeT32{4294901244U}};
    BigInt_8_64 b_int_3{SizeT16{65534U}};
    BigInt_8_64 b_int_4{SizeT8{205U}};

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

    test.IsEqual(b_int_2.Index(), 0U, __LINE__);
    test.IsEqual(b_int_4.Index(), 0U, __LINE__);
    test.IsEqual(SizeT64{b_int_2}, SizeT64{0}, __LINE__);
    test.IsEqual(SizeT64{b_int_4}, SizeT64{0}, __LINE__);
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

    b_int_4 = 0;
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

    b_int.Add(10U);
    test.IsEqual(b_int.Number(), SizeT32{10}, __LINE__);

    b_int.Add(10U, 1U);
    test.IsEqual(b_int.Index(), 1U, __LINE__);
    test.IsEqual(SizeT64(b_int), SizeT64{2570ULL}, __LINE__);

    b_int.Add(1U, 7U);
    test.IsEqual(b_int.Index(), 7U, __LINE__);
    test.IsEqual(SizeT64(b_int), SizeT64{72057594037930506ULL}, __LINE__);

    b_int.Subtract(1U);
    test.IsEqual(b_int.Index(), 7U, __LINE__);
    test.IsEqual(SizeT64(b_int), SizeT64{72057594037930505ULL}, __LINE__);

    b_int.Subtract(9U);
    test.IsEqual(b_int.Index(), 7U, __LINE__);
    test.IsEqual(SizeT64(b_int), SizeT64{72057594037930496ULL}, __LINE__);

    b_int.Subtract(1U, 7U);
    test.IsEqual(b_int.Index(), 1U, __LINE__);
    test.IsEqual(SizeT64(b_int), SizeT64{2560ULL}, __LINE__);

    b_int.Subtract(8U, 1U);
    test.IsEqual(b_int.Index(), 1U, __LINE__);
    test.IsEqual(SizeT64(b_int), SizeT64{512ULL}, __LINE__);

    b_int.Add(1U, 0U);
    test.IsEqual(b_int.Index(), 1U, __LINE__);
    test.IsEqual(SizeT64(b_int), SizeT64{513ULL}, __LINE__);

    b_int.Subtract(2U, 1U);
    test.IsEqual(b_int.Index(), 0U, __LINE__);
    test.IsEqual(SizeT64(b_int), SizeT64{1ULL}, __LINE__);

    b_int = 9223372036854775808ULL;
    test.IsEqual(SizeT64(b_int), SizeT64{9223372036854775808ULL}, __LINE__);
    b_int -= 1;
    test.IsEqual(SizeT64(b_int), SizeT64{9223372036854775807ULL}, __LINE__);
    b_int -= 255;
    test.IsEqual(SizeT64(b_int), SizeT64{9223372036854775552ULL}, __LINE__);

    b_int -= 65280;
    test.IsEqual(SizeT64(b_int), SizeT64{9223372036854710272}, __LINE__);

    b_int -= 4611686018427355136;
    test.IsEqual(SizeT64(b_int), SizeT64{4611686018427355136}, __LINE__);

    b_int -= 4611686018427355136;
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
    BigInt_8_128   b_int_a{};
    BigInt_8_128   b_int_b{};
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

    b_int_a = 144115188075855871;
    b_int_b = 256;

    b_int_b.Multiply(b_int_c, b_int_a);
    BigIntToStream(stream, b_int_c);

    test.IsEqual(stream, "36893488147419102976", __LINE__);

    b_int_a = 18446744073709551615ULL;

    b_int_b = 255;
    b_int_b <<= 8U;
    b_int_b |= 255;
    b_int_b <<= 8U;
    b_int_b |= 255;
    b_int_b <<= 8U;
    b_int_b |= 255;
    b_int_b <<= 8U;
    b_int_b |= 255;
    b_int_b <<= 8U;
    b_int_b |= 255;
    b_int_b <<= 8U;
    b_int_b |= 255;
    b_int_b <<= 8U;
    b_int_b |= 255;

    test.IsEqual(b_int_a.Index(), 7U, __LINE__);
    test.IsEqual(b_int_b.MaxIndex(), 15U, __LINE__);
    test.IsEqual(b_int_b.Index(), 7U, __LINE__);
    test.IsEqual(b_int_b.MaxIndex(), 15U, __LINE__);

    BigIntToStream(stream, b_int_b);
    test.IsEqual(stream, "18446744073709551615", __LINE__);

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

    b_int_b = 127;
    b_int_b <<= 8U;
    b_int_b |= 191;
    b_int_b <<= 8U;
    b_int_b |= 223;
    b_int_b <<= 8U;
    b_int_b |= 239;
    b_int_b <<= 8U;
    b_int_b |= 231;
    b_int_b <<= 8U;
    b_int_b |= 123;
    b_int_b <<= 8U;
    b_int_b |= 47;
    b_int_b <<= 8U;
    b_int_b |= 88;

    b_int_b.Multiply(b_int_c, b_int_a);
    BigIntToStream(stream, b_int_c);

    test.IsEqual(stream, "84737960211428776666119659056051974480", __LINE__);

    b_int_b = 127;

    b_int_b.Multiply(b_int_c, b_int_a);
    BigIntToStream(stream, b_int_c);

    test.IsEqual(stream, "1169075942910144479490", __LINE__);

    b_int_b <<= 8U;
    b_int_b |= 191;

    b_int_b.Multiply(b_int_c, b_int_a);
    BigIntToStream(stream, b_int_c);

    test.IsEqual(stream, "301041657960554763092610", __LINE__);

    b_int_b <<= 8U;
    b_int_b |= 223;

    b_int_a.Multiply(b_int_c, b_int_b);
    BigIntToStream(stream, b_int_c);

    test.IsEqual(stream, "77068717224793900943983170", __LINE__);

    b_int_b <<= 8U;
    b_int_b |= 239;

    b_int_a.Multiply(b_int_c, b_int_b);
    BigIntToStream(stream, b_int_c);

    test.IsEqual(stream, "19729593809619288685159932450", __LINE__);

    b_int_b <<= 8U;
    b_int_b |= 231;

    b_int_b.Multiply(b_int_c, b_int_a);
    BigIntToStream(stream, b_int_c);

    test.IsEqual(stream, "5050776017388967374363488965170", __LINE__);

    b_int_b <<= 8U;
    b_int_b |= 123;

    b_int_b.Multiply(b_int_c, b_int_a);
    BigIntToStream(stream, b_int_c);

    test.IsEqual(stream, "1292998660452707902490422842571530", __LINE__);

    b_int_b <<= 8U;
    b_int_b |= 47;

    b_int_b.Multiply(b_int_c, b_int_a);
    BigIntToStream(stream, b_int_c);

    test.IsEqual(stream, "331007657075893655687700348302961570", __LINE__);
    ////////////////////////////////////////////////
    b_int_a = 4;
    b_int_a.Square(b_int_c);

    BigIntToStream(stream, b_int_c);

    test.IsEqual(stream, "16", __LINE__);

    b_int_a = 16;
    b_int_a.Square(b_int_c);

    BigIntToStream(stream, b_int_c);

    test.IsEqual(stream, "256", __LINE__);

    b_int_a = 4294967295;
    b_int_a.Square(b_int_c);
    b_int_c += 4294967295;
    b_int_c += 4294967295;

    BigIntToStream(stream, b_int_c);

    test.IsEqual(stream, "18446744073709551615", __LINE__);

    b_int_a = 0;
    b_int_a.Square(b_int_c);

    BigIntToStream(stream, b_int_c);

    test.IsEqual(stream, "0", __LINE__);

    b_int_a = 1;
    b_int_a.Square(b_int_c);

    BigIntToStream(stream, b_int_c);

    test.IsEqual(stream, "1", __LINE__);
    ////////////////////////////////////////////////
    b_int_a = 255;

    b_int_a.Square(b_int_c);

    BigIntToStream(stream, b_int_c);

    test.IsEqual(stream, "65025", __LINE__);

    b_int_a <<= 8U;
    b_int_a |= 254;

    b_int_a.Square(b_int_c);

    BigIntToStream(stream, b_int_c);

    test.IsEqual(stream, "4294705156", __LINE__);

    b_int_a <<= 8U;
    b_int_a |= 53;

    b_int_a.Square(b_int_c);

    BigIntToStream(stream, b_int_c);

    test.IsEqual(stream, "281459575437049", __LINE__);

    b_int_a <<= 8U;
    b_int_a |= 252;

    b_int_a.Square(b_int_c);

    BigIntToStream(stream, b_int_c);

    test.IsEqual(stream, "18445736900446801936", __LINE__);

    b_int_a <<= 8U;
    b_int_a |= 251;

    b_int_a.Square(b_int_c);

    BigIntToStream(stream, b_int_c);

    test.IsEqual(stream, "1208859814059621380595225", __LINE__);

    b_int_a <<= 8U;
    b_int_a |= 250;

    b_int_a.Square(b_int_c);

    BigIntToStream(stream, b_int_c);

    test.IsEqual(stream, "79223836774352080444962648100", __LINE__);

    b_int_a <<= 8U;
    b_int_a |= 205;

    b_int_a.Square(b_int_c);

    BigIntToStream(stream, b_int_c);

    test.IsEqual(stream, "5192013366843967486848097953450025", __LINE__);

    b_int_a <<= 8U;
    b_int_a |= 155;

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
        b_int_a += 155;
    }

    for (unsigned x = 0; x <= 1000; ++x) {
        b_int_a -= 155;
    }

    test.IsFalse(b_int_a.IsMultiLimb(), __LINE__);
    test.IsTrue(b_int_a.IsZero(), __LINE__);

    for (unsigned x = 0; x <= 1000; ++x) {
        b_int_a += 1;
    }

    for (unsigned x = 0; x <= 1000; ++x) {
        b_int_a -= 1;
    }

    b_int_a = 18446744073709551615ULL;

    b_int_b = 1;
    b_int_a += b_int_b; // Overflow

    test.IsFalse(b_int_a.IsMultiLimb(), __LINE__);
    test.IsTrue(b_int_a.IsZero(), __LINE__);

    b_int_a -= b_int_b;

    test.IsEqual(b_int_a.Index(), b_int_a.MaxIndex(), __LINE__);
    test.IsFalse(b_int_a.IsZero(), __LINE__);

    BigIntToStream(stream, b_int_a);
    test.IsEqual(stream, "18446744073709551615", __LINE__);

    b_int_a = 16777216ULL; // [0,0,0,1]
    b_int_b = 1;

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
    b_int_b = 1;

    b_int_a -= b_int_b;

    BigIntToStream(stream, b_int_a);
    test.IsEqual(stream, "4294967295", __LINE__);

    b_int_a = 255;
    b_int_b = 256;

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

    b_int_a = 0;
    b_int_b = 0;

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

    b_int_a = 123456;
    b_int_b = 123456;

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

    b_int_a = 65536;  // [0,0,1]
    b_int_b = 131072; // [0,0,2]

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

    b_int_a = 65792; // [0,1,1]
    b_int_b = 65536; // [0,0,1]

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

    b_int_a = 257; // [1,1]
    b_int_b = 256; // [0,1]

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

    b_int_a = 65536;
    b_int_b = 65535;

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

    b_int_a = 123456789;

    test.IsTrue(b_int_a >= b_int_a, __LINE__);
    test.IsFalse(b_int_a > b_int_a, __LINE__);

    test.IsTrue(b_int_a <= b_int_a, __LINE__);
    test.IsFalse(b_int_a < b_int_a, __LINE__);

    test.IsTrue(b_int_a == b_int_a, __LINE__);
    test.IsFalse(b_int_a != b_int_a, __LINE__);

    b_int_a = 65536;
    b_int_b = 65535;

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

    b_int_c.AddBigInt(b_int_b);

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

    b_int_b.AddBigInt(b_int_c);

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

    b_int   = 4293967295;
    divisor = 63807;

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

    b_int   = 4293967295;
    divisor = 4293967295;

    b_int.Divide(remainder, divisor);

    BigIntToStream(stream, b_int);
    test.IsEqual(stream, "1", __LINE__);

    BigIntToStream(stream, remainder);
    test.IsEqual(stream, "0", __LINE__);

    b_int   = 1;
    divisor = 1;

    b_int.Divide(remainder, divisor);

    BigIntToStream(stream, b_int);
    test.IsEqual(stream, "1", __LINE__);

    BigIntToStream(stream, remainder);
    test.IsEqual(stream, "0", __LINE__);

    b_int   = 0;
    divisor = 1;

    b_int.Divide(remainder, divisor);

    BigIntToStream(stream, b_int);
    test.IsEqual(stream, "0", __LINE__);

    BigIntToStream(stream, remainder);
    test.IsEqual(stream, "0", __LINE__);

    b_int   = 3;
    divisor = 10;

    b_int.Divide(remainder, divisor);

    BigIntToStream(stream, b_int);
    test.IsEqual(stream, "0", __LINE__);

    BigIntToStream(stream, remainder);
    test.IsEqual(stream, "3", __LINE__);

    b_int   = 10;
    divisor = 3;

    b_int.Divide(remainder, divisor);

    BigIntToStream(stream, b_int);
    test.IsEqual(stream, "3", __LINE__);

    BigIntToStream(stream, remainder);
    test.IsEqual(stream, "1", __LINE__);

    b_int   = 65536;
    divisor = 256;

    b_int.Divide(remainder, divisor);

    BigIntToStream(stream, b_int);
    test.IsEqual(stream, "256", __LINE__);

    BigIntToStream(stream, remainder);
    test.IsEqual(stream, "0", __LINE__);

    b_int   = 65535;
    divisor = 256;

    b_int.Divide(remainder, divisor);

    BigIntToStream(stream, b_int);
    test.IsEqual(stream, "255", __LINE__);

    BigIntToStream(stream, remainder);
    test.IsEqual(stream, "255", __LINE__);

    b_int   = 4294967295;
    divisor = 39835;

    b_int.Divide(remainder, divisor);

    BigIntToStream(stream, b_int);
    test.IsEqual(stream, "107818", __LINE__);

    BigIntToStream(stream, remainder);
    test.IsEqual(stream, "37265", __LINE__);

    b_int   = 18446744073709551615ULL;
    divisor = 1;

    b_int.Divide(remainder, divisor);

    BigIntToStream(stream, b_int);
    test.IsEqual(stream, "18446744073709551615", __LINE__);

    BigIntToStream(stream, remainder);
    test.IsEqual(stream, "0", __LINE__);

    b_int   = 18446744073709551615ULL;
    divisor = 2;

    b_int.Divide(remainder, divisor);

    BigIntToStream(stream, b_int);
    test.IsEqual(stream, "9223372036854775807", __LINE__);

    BigIntToStream(stream, remainder);
    test.IsEqual(stream, "1", __LINE__);

    b_int   = 18446744073709551615ULL;
    divisor = 254;

    b_int.Divide(remainder, divisor);

    BigIntToStream(stream, b_int);
    test.IsEqual(stream, "72624976668147841", __LINE__);

    BigIntToStream(stream, remainder);
    test.IsEqual(stream, "1", __LINE__);

    b_int   = 62344361146301421;
    divisor = 254;

    b_int.Divide(remainder, divisor);

    BigIntToStream(stream, b_int);
    test.IsEqual(stream, "245450240733470", __LINE__);

    BigIntToStream(stream, remainder);
    test.IsEqual(stream, "41", __LINE__);

    b_int   = 18446744073709551615ULL;
    divisor = 255;

    b_int.Divide(remainder, divisor);

    BigIntToStream(stream, b_int);
    test.IsEqual(stream, "72340172838076673", __LINE__);

    BigIntToStream(stream, remainder);
    test.IsEqual(stream, "0", __LINE__);

    b_int   = 18446744073709551615ULL;
    divisor = 9223372036854775807;

    b_int.Divide(remainder, divisor);

    BigIntToStream(stream, b_int);
    test.IsEqual(stream, "2", __LINE__);

    BigIntToStream(stream, remainder);
    test.IsEqual(stream, "1", __LINE__);

    b_int   = 18446744073709551615ULL;
    divisor = 4611686018427387903;

    b_int.Divide(remainder, divisor);

    BigIntToStream(stream, b_int);
    test.IsEqual(stream, "4", __LINE__);

    BigIntToStream(stream, remainder);
    test.IsEqual(stream, "3", __LINE__);

    b_int   = 18446744073709551615ULL;
    divisor = 2305843009213693951;

    b_int.Divide(remainder, divisor);

    BigIntToStream(stream, b_int);
    test.IsEqual(stream, "8", __LINE__);

    BigIntToStream(stream, remainder);
    test.IsEqual(stream, "7", __LINE__);

    b_int   = 18446744073709551615ULL;
    divisor = 1152921504606846975;

    b_int.Divide(remainder, divisor);

    BigIntToStream(stream, b_int);
    test.IsEqual(stream, "16", __LINE__);

    BigIntToStream(stream, remainder);
    test.IsEqual(stream, "15", __LINE__);

    b_int   = 18446744073709551615ULL;
    divisor = 72057594037927935;

    b_int.Divide(remainder, divisor);

    BigIntToStream(stream, b_int);
    test.IsEqual(stream, "256", __LINE__);

    BigIntToStream(stream, remainder);
    test.IsEqual(stream, "255", __LINE__);

    b_int   = 18446744073709551615ULL;
    divisor = 281474976710655;

    b_int.Divide(remainder, divisor);

    BigIntToStream(stream, b_int);
    test.IsEqual(stream, "65536", __LINE__);

    BigIntToStream(stream, remainder);
    test.IsEqual(stream, "65535", __LINE__);

    b_int   = 18446744073709551615ULL;
    divisor = 65280;

    b_int.Divide(remainder, divisor);

    BigIntToStream(stream, b_int);
    test.IsEqual(stream, "282578800148737", __LINE__);

    BigIntToStream(stream, remainder);
    test.IsEqual(stream, "255", __LINE__);

    b_int   = 18446744073709551615ULL;
    divisor = 65535;

    b_int.Divide(remainder, divisor);

    BigIntToStream(stream, b_int);
    test.IsEqual(stream, "281479271743489", __LINE__);

    BigIntToStream(stream, remainder);
    test.IsEqual(stream, "0", __LINE__);

    b_int   = 18446744073709551615ULL;
    divisor = 32767;

    b_int.Divide(remainder, divisor);

    BigIntToStream(stream, b_int);
    test.IsEqual(stream, "562967133814800", __LINE__);

    BigIntToStream(stream, remainder);
    test.IsEqual(stream, "15", __LINE__);

    b_int   = 18446744073709551615ULL;
    divisor = 16383;

    b_int.Divide(remainder, divisor);

    BigIntToStream(stream, b_int);
    test.IsEqual(stream, "1125968630513920", __LINE__);

    BigIntToStream(stream, remainder);
    test.IsEqual(stream, "255", __LINE__);

    b_int   = 18446744073709551615ULL;
    divisor = 8191;

    b_int.Divide(remainder, divisor);

    BigIntToStream(stream, b_int);
    test.IsEqual(stream, "2252074725150720", __LINE__);

    BigIntToStream(stream, remainder);
    test.IsEqual(stream, "4095", __LINE__);

    b_int   = 18446744073709551615ULL;
    divisor = 4095;

    b_int.Divide(remainder, divisor);

    BigIntToStream(stream, b_int);
    test.IsEqual(stream, "4504699407499280", __LINE__);

    BigIntToStream(stream, remainder);
    test.IsEqual(stream, "15", __LINE__);

    b_int   = 18446744073709551615ULL;
    divisor = 39835;

    b_int.Divide(remainder, divisor);

    BigIntToStream(stream, b_int);
    test.IsEqual(stream, "463078801900578", __LINE__);

    BigIntToStream(stream, remainder);
    test.IsEqual(stream, "26985", __LINE__);

    b_int   = 18446744073709551615ULL;
    divisor = 19917;

    b_int.Divide(remainder, divisor);

    BigIntToStream(stream, b_int);
    test.IsEqual(stream, "926180854230534", __LINE__);

    BigIntToStream(stream, remainder);
    test.IsEqual(stream, "5937", __LINE__);

    b_int   = 18446744073709551615ULL;
    divisor = 256;

    b_int.Divide(remainder, divisor);

    BigIntToStream(stream, b_int);
    test.IsEqual(stream, "72057594037927935", __LINE__);

    BigIntToStream(stream, remainder);
    test.IsEqual(stream, "255", __LINE__);

    b_int   = 9999999800000001;
    divisor = 99999999;

    b_int.Divide(remainder, divisor);

    BigIntToStream(stream, b_int);
    test.IsEqual(stream, "99999999", __LINE__);
}

static void TestBigInt12(QTest &test, StringStream<char> &stream) {
    BigInt_8_128 value{};
    BigInt_8_128 modulus{};
    BigInt_8_128 mu{};

    modulus = 17;

    BigInt_8_128::ComputeBarrettMu(mu, modulus);

    BigIntToStream(stream, mu);
    test.IsEqual(stream, "3855", __LINE__);

    value = 1234;
    value.ReduceBarrett(modulus, mu);

    BigIntToStream(stream, value);
    test.IsEqual(stream, "10", __LINE__);

    modulus = 251;

    BigInt_8_128::ComputeBarrettMu(mu, modulus);

    BigIntToStream(stream, mu);
    test.IsEqual(stream, "261", __LINE__);

    value = 100000;
    value.ReduceBarrett(modulus, mu);

    BigIntToStream(stream, value);
    test.IsEqual(stream, "102", __LINE__);

    modulus = 33312;

    BigInt_8_128::ComputeBarrettMu(mu, modulus);

    BigIntToStream(stream, mu);
    test.IsEqual(stream, "128931", __LINE__);

    value = 233307;
    value.ReduceBarrett(modulus, mu);

    BigIntToStream(stream, value);
    test.IsEqual(stream, "123", __LINE__);

    value = modulus;
    value.ReduceBarrett(modulus, mu);

    BigIntToStream(stream, value);
    test.IsEqual(stream, "0", __LINE__);

    value += 1;
    value.ReduceBarrett(modulus, mu);

    BigIntToStream(stream, value);
    test.IsEqual(stream, "1", __LINE__);

    value = 123456789;
    value.ReduceBarrett(modulus, mu);

    BigIntToStream(stream, value);
    test.IsEqual(stream, "2517", __LINE__);

    value = 35651584;
    value.ReduceBarrett(modulus, mu);

    BigIntToStream(stream, value);
    test.IsEqual(stream, "7744", __LINE__);

    value = 33312 * 33312;
    value.ReduceBarrett(modulus, mu);

    BigIntToStream(stream, value);
    test.IsEqual(stream, "0", __LINE__);

    value += 80;
    value.ReduceBarrett(modulus, mu);

    BigIntToStream(stream, value);
    test.IsEqual(stream, "80", __LINE__);

    value = 70000;
    value.ReduceBarrett(modulus, mu);

    BigIntToStream(stream, value);
    test.IsEqual(stream, "3376", __LINE__);

    value = 7000000;
    value.ReduceBarrett(modulus, mu);

    BigIntToStream(stream, value);
    test.IsEqual(stream, "4480", __LINE__);

    modulus = 65535;

    BigInt_8_128::ComputeBarrettMu(mu, modulus);

    BigIntToStream(stream, mu);
    test.IsEqual(stream, "65537", __LINE__);

    value = 123456789;
    value.ReduceBarrett(modulus, mu);

    BigIntToStream(stream, value);
    test.IsEqual(stream, "54384", __LINE__);

    modulus = 1000000;

    BigInt_8_128::ComputeBarrettMu(mu, modulus);

    BigIntToStream(stream, mu);
    test.IsEqual(stream, "281474976", __LINE__);

    modulus = 123456789;

    BigInt_8_128::ComputeBarrettMu(mu, modulus);

    BigIntToStream(stream, mu);
    test.IsEqual(stream, "149418628356", __LINE__);

    modulus = 4294967295;

    BigInt_8_128::ComputeBarrettMu(mu, modulus);

    BigIntToStream(stream, mu);
    test.IsEqual(stream, "4294967297", __LINE__);

    value = 18446744073709551615ULL;
    value.ReduceBarrett(modulus, mu);

    BigIntToStream(stream, value);
    test.IsEqual(stream, "0", __LINE__);

    modulus = 9876543210;

    BigInt_8_128::ComputeBarrettMu(mu, modulus);

    BigIntToStream(stream, mu);
    test.IsEqual(stream, "122403739234451", __LINE__);

    modulus = 1099511627776;

    BigInt_8_128::ComputeBarrettMu(mu, modulus);

    BigIntToStream(stream, mu);
    test.IsEqual(stream, "72057594037927936", __LINE__);

    modulus = 281474976710655;

    BigInt_8_128::ComputeBarrettMu(mu, modulus);

    BigIntToStream(stream, mu);
    test.IsEqual(stream, "281474976710657", __LINE__);

    modulus = 72057594037927935;

    BigInt_8_128::ComputeBarrettMu(mu, modulus);

    BigIntToStream(stream, mu);
    test.IsEqual(stream, "72057594037927937", __LINE__);

    // 1329227995784915872903807060280344575
    modulus = 72057594037927935;
    modulus <<= 64U;
    modulus |= 18446744073709551615ULL;

    BigInt_8_128::ComputeBarrettMu(mu, modulus);

    BigIntToStream(stream, mu);
    test.IsEqual(stream, "1329227995784915872903807060280344577", __LINE__);

    // 1160456797507998090227392912199359392
    modulus = 62908489046687131;
    modulus <<= 64U;
    modulus |= 16104573195951905696ULL;

    BigInt_8_128::ComputeBarrettMu(mu, modulus);

    BigIntToStream(stream, mu);
    test.IsEqual(stream, "1522544457124615086448315513449856110", __LINE__);

    modulus = 333U;

    BigInt_8_128::ComputeBarrettMu(mu, modulus);

    value = 16777217U;
    value.ReduceBarrett(modulus, mu);

    BigIntToStream(stream, value);
    test.IsEqual(stream, "11", __LINE__);
}

static void TestBigInt13(QTest &test, StringStream<char> &stream) {
    BigInt_8_128 base{};
    BigInt_8_128 exponent{};
    BigInt_8_128 modulus{};

    base     = 0;
    exponent = 123456;
    modulus  = 12345;

    BigIntToStream(stream, base);
    test.IsEqual(stream, "0", __LINE__);

    base     = 0;
    exponent = 123456;
    base.ModExpBarrett(exponent, modulus);

    BigIntToStream(stream, base);
    test.IsEqual(stream, "0", __LINE__);

    base     = 10;
    exponent = 10;
    modulus  = 100;

    base.ModExp(exponent, modulus);
    BigIntToStream(stream, base);
    test.IsEqual(stream, "0", __LINE__);

    base     = 10;
    exponent = 10;
    base.ModExpBarrett(exponent, modulus);

    BigIntToStream(stream, base);
    test.IsEqual(stream, "0", __LINE__);

    base     = 10;
    exponent = 9;
    modulus  = 100;

    base.ModExp(exponent, modulus);
    BigIntToStream(stream, base);
    test.IsEqual(stream, "0", __LINE__);

    base     = 10;
    exponent = 9;
    base.ModExpBarrett(exponent, modulus);

    BigIntToStream(stream, base);
    test.IsEqual(stream, "0", __LINE__);

    base     = 1;
    exponent = 10;
    modulus  = 100;

    BigIntToStream(stream, base);
    test.IsEqual(stream, "1", __LINE__);

    base     = 1;
    exponent = 10;
    base.ModExpBarrett(exponent, modulus);

    BigIntToStream(stream, base);
    test.IsEqual(stream, "1", __LINE__);

    base     = 11 - 1;
    exponent = 2;
    modulus  = 11;

    base.ModExp(exponent, modulus);

    BigIntToStream(stream, base);
    test.IsEqual(stream, "1", __LINE__);

    base     = 11 - 1;
    exponent = 2;
    base.ModExpBarrett(exponent, modulus);

    BigIntToStream(stream, base);
    test.IsEqual(stream, "1", __LINE__);

    modulus  = 11;
    exponent = 65537;

    base     = 11;
    exponent = 65537;
    base.ModExp(exponent, modulus);

    BigIntToStream(stream, base);
    test.IsEqual(stream, "0", __LINE__);

    base = 11;
    base.ModExpBarrett(exponent, modulus);

    BigIntToStream(stream, base);
    test.IsEqual(stream, "0", __LINE__);

    exponent = 0;
    modulus  = 11;

    base     = 123456789;
    exponent = 0;
    base.ModExp(exponent, modulus);

    BigIntToStream(stream, base);
    test.IsEqual(stream, "1", __LINE__);

    base = 123456789;
    base.ModExpBarrett(exponent, modulus);

    BigIntToStream(stream, base);
    test.IsEqual(stream, "1", __LINE__);

    exponent = 13;
    modulus  = 11;

    base = 7;
    base.ModExp(exponent, modulus);

    BigIntToStream(stream, base);
    test.IsEqual(stream, "2", __LINE__);

    base     = 7;
    exponent = 13;
    base.ModExpBarrett(exponent, modulus);

    BigIntToStream(stream, base);
    test.IsEqual(stream, "2", __LINE__);

    exponent = 560;
    modulus  = 561;

    base = 7;
    base.ModExp(exponent, modulus);

    BigIntToStream(stream, base);
    test.IsEqual(stream, "1", __LINE__);

    base     = 7;
    exponent = 560;
    base.ModExpBarrett(exponent, modulus);

    BigIntToStream(stream, base);
    test.IsEqual(stream, "1", __LINE__);

    exponent = 1234567;
    modulus  = 9876543210987654321ULL;

    base = 1234567890123456789ULL;
    base.ModExp(exponent, modulus);

    BigIntToStream(stream, base);
    test.IsEqual(stream, "5665503960566550396", __LINE__);

    base     = 1234567890123456789ULL;
    exponent = 1234567;
    base.ModExpBarrett(exponent, modulus);

    BigIntToStream(stream, base);
    test.IsEqual(stream, "5665503960566550396", __LINE__);

    exponent = 65537;
    modulus  = 18446744073709551557ULL;

    base = 18446744073709551615ULL;
    base.ModExp(exponent, modulus);

    BigIntToStream(stream, base);
    test.IsEqual(stream, "11852812834839358633", __LINE__);

    base     = 18446744073709551615ULL;
    exponent = 65537;
    base.ModExpBarrett(exponent, modulus);

    BigIntToStream(stream, base);
    test.IsEqual(stream, "11852812834839358633", __LINE__);

    exponent = 123456789;
    modulus  = 72057594037927935ULL;

    base = 18446744073709551615ULL;
    base.ModExp(exponent, modulus);

    BigIntToStream(stream, base);
    test.IsEqual(stream, "17588285005349985", __LINE__);

    base     = 18446744073709551615ULL;
    exponent = 123456789;
    base.ModExpBarrett(exponent, modulus);

    BigIntToStream(stream, base);
    test.IsEqual(stream, "17588285005349985", __LINE__);

    exponent = 65537;

    // 1160456797507998090227392912199359392
    modulus = 62908489046687131;
    modulus <<= 64;
    modulus |= 16104573195951905696ULL;

    // 1329227995784915872903807060280344575
    base = 72057594037927935;
    base <<= 64;
    base |= 18446744073709551615ULL;
    base.ModExp(exponent, modulus);

    BigIntToStream(stream, base);
    test.IsEqual(stream, "765463067831795765155076543083762527", __LINE__);

    base = 72057594037927935;
    base <<= 64;
    base |= 18446744073709551615ULL;
    exponent = 65537;
    base.ModExpBarrett(exponent, modulus);

    BigIntToStream(stream, base);
    test.IsEqual(stream, "765463067831795765155076543083762527", __LINE__);
}

static void TestBigInt14(QTest &test, StringStream<char> &stream) {
    BigInt_8_128 value1{};
    BigInt_8_128 value2{};
    BigInt_8_128 modulus{};
    BigInt_8_128 mu{};

    value1 = 4160217067;
    value2 = 780053355;

    modulus = 600;

    value1.ModMul(value2, modulus);

    BigIntToStream(stream, value1);
    test.IsEqual(stream, "585", __LINE__);

    value1 = 4160217067;
    value2 = 780053355;

    modulus = 110057349;
    BigInt_8_128::ComputeBarrettMu(mu, modulus);

    value1.ModMul(value2, modulus);

    BigIntToStream(stream, value1);
    test.IsEqual(stream, "104262798", __LINE__);

    value1 = 4160217067;
    value1.ModMulBarrett(value2, modulus, mu);

    BigIntToStream(stream, value1);
    test.IsEqual(stream, "104262798", __LINE__);

    value1 = 48;
    value2 = 18;

    value1.LCM(value2);

    BigIntToStream(stream, value1);
    test.IsEqual(stream, "144", __LINE__);

    value1 = 54;
    value2 = 24;

    value1.LCM(value2);

    BigIntToStream(stream, value1);
    test.IsEqual(stream, "216", __LINE__);

    value1 = 270;
    value2 = 192;

    value1.LCM(value2);

    BigIntToStream(stream, value1);
    test.IsEqual(stream, "8640", __LINE__);

    value1 = 12345;
    value2 = 54321;

    value1.LCM(value2);

    BigIntToStream(stream, value1);
    test.IsEqual(stream, "223530915", __LINE__);

    value1 = 65535;
    value2 = 255;

    value1.LCM(value2);

    BigIntToStream(stream, value1);
    test.IsEqual(stream, "65535", __LINE__);

    value1 = 1048576;
    value2 = 32768;

    value1.LCM(value2);

    BigIntToStream(stream, value1);
    test.IsEqual(stream, "1048576", __LINE__);

    value1 = 999999;
    value2 = 777777;

    value1.GCD(value2);

    BigIntToStream(stream, value1);
    test.IsEqual(stream, "111111", __LINE__);

    value1 = 999999;
    value2 = 777777;

    value1.LCM(value2);

    BigIntToStream(stream, value1);
    test.IsEqual(stream, "6999993", __LINE__);

    value1 = 0;
    value2 = 15;

    value1.LCM(value2);

    BigIntToStream(stream, value1);
    test.IsEqual(stream, "0", __LINE__);

    value1 = 15;
    value2 = 0;

    value1.GCD(value2);

    BigIntToStream(stream, value1);
    test.IsEqual(stream, "15", __LINE__);

    value1 = 15;
    value2 = 0;

    value1.LCM(value2);

    BigIntToStream(stream, value1);
    test.IsEqual(stream, "0", __LINE__);

    value1 = 1;
    value2 = 99999999;

    value1.LCM(value2);

    BigIntToStream(stream, value1);
    test.IsEqual(stream, "99999999", __LINE__);

    value1 = 99999999;
    value2 = 1;

    value1.LCM(value2);

    BigIntToStream(stream, value1);
    test.IsEqual(stream, "99999999", __LINE__);

    value1 = 99999999;
    value2 = 99999999;

    value1.GCD(value2);

    BigIntToStream(stream, value1);
    test.IsEqual(stream, "99999999", __LINE__);

    value1 = 99999999;
    value2 = 99999999;

    value1.LCM(value2);

    BigIntToStream(stream, value1);
    test.IsEqual(stream, "99999999", __LINE__);

    value1 = 1234567890123456789;
    value2 = 987654321098765432;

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
    BigInt_8_64  result{};
    BigInt_8_128 b_result{};

    BigInt_32_63  value_32{};
    BigInt_32_128 b_result_32{};

    BigInt_64_128         value_64{};
    BigInt<SizeT64, 256U> b_result_64{};

    value1 = 18446744073709551615ULL;
    value1 += 1;
    test.IsEqual(value1.Index(), 0U, __LINE__);

    value1 = 144115188075855871;
    value2 = 256;

    value1.Multiply(result, value2);
    BigIntToStream(stream, result);
    // Expected low 64 bits of:
    // 36893488147419102976
    test.IsEqual(stream, "18446744073709551360", __LINE__);

    value1 = 144115188075855871;
    value2 = 144115188075855871;

    value1.Multiply(result, value2);
    BigIntToStream(stream, result);
    // Expected low 64 bits of:
    // 20769187434139310225891609165168641
    test.IsEqual(stream, "18158513697557839873", __LINE__);

    value1 = 4294967295;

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

    value_64 = 1;
    value_64 <<= 64U;

    value_64.Square(b_result_64);

    BigIntToStream(stream, b_result_64);
    test.IsEqual(stream, "340282366920938463463374607431768211456", __LINE__);

    value_64 = 4294967297;
    value_64 <<= 64U;
    value_64 |= 4294967297;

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

    value1 = 144115188075855871;

    value1.Square(result);
    BigIntToStream(stream, result);
    // Expected low 64 bits of:
    // 20769187434139310225891609165168641
    test.IsEqual(stream, "18158513697557839873", __LINE__);

    value1 = 4311744512; // = 2^24 + 2^32  → storage_[3] = 0x01, storage_[4] = 0x01
    value1.Square(result);
    BigIntToStream(stream, result);
    // Full square = 2^48 + 2^57 + 2^64; the 2^64 term is truncated away.
    test.IsEqual(stream, "144396663052566528", __LINE__);

    {
        BigInt<SizeT8, 56U> tmp{};

        value1 = 269484032;
        value1.Square(tmp);
        BigIntToStream(stream, tmp);
        test.IsEqual(stream, "564049465049088", __LINE__);

        value1 = 16777216;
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

static void TestBigInt16(QTest &test) {
    BigInt_8_64 value1{};
    BigInt_8_64 value2{};

    SignedBigInt<BigInt_8_64> x{};
    SignedBigInt<BigInt_8_64> y{};

    bool inv;

    value1 = 30;
    value2 = 21;

    value1.ExtendedGCD(value2, x, y);

    test.IsEqual(SizeT64{value1}, SizeT64{3}, __LINE__);
    test.IsEqual(SizeT64{value2}, SizeT64{0}, __LINE__);
    test.IsEqual(SizeT64{x.Value}, SizeT64{2}, __LINE__);
    test.IsTrue(x.Negative, __LINE__);
    test.IsEqual(SizeT64{y.Value}, SizeT64{3}, __LINE__);
    test.IsFalse(y.Negative, __LINE__);

    value1 = 99;
    value2 = 78;

    value1.ExtendedGCD(value2, x, y);

    test.IsEqual(SizeT64{value1}, SizeT64{3}, __LINE__);
    test.IsEqual(SizeT64{value2}, SizeT64{0}, __LINE__);
    test.IsEqual(SizeT64{x.Value}, SizeT64{11}, __LINE__);
    test.IsTrue(x.Negative, __LINE__);
    test.IsEqual(SizeT64{y.Value}, SizeT64{14}, __LINE__);
    test.IsFalse(y.Negative, __LINE__);

    value1 = 17;
    value2 = 3120;

    value1.ExtendedGCD(value2, x, y);

    test.IsEqual(SizeT64{value1}, SizeT64{1}, __LINE__);
    test.IsEqual(SizeT64{value2}, SizeT64{0}, __LINE__);
    test.IsEqual(SizeT64{x.Value}, SizeT64{367}, __LINE__);
    test.IsTrue(x.Negative, __LINE__);
    test.IsEqual(SizeT64{y.Value}, SizeT64{2}, __LINE__);
    test.IsFalse(y.Negative, __LINE__);

    value1 = 65537;
    value2 = 3120;

    value1.ExtendedGCD(value2, x, y);

    test.IsEqual(SizeT64{value1}, SizeT64{1}, __LINE__);
    test.IsEqual(SizeT64{value2}, SizeT64{0}, __LINE__);
    test.IsEqual(SizeT64{x.Value}, SizeT64{367}, __LINE__);
    test.IsTrue(x.Negative, __LINE__);
    test.IsEqual(SizeT64{y.Value}, SizeT64{7709}, __LINE__);
    test.IsFalse(y.Negative, __LINE__);

    value1 = 21;
    value2 = 7;

    value1.ExtendedGCD(value2, x, y);

    test.IsEqual(SizeT64{value1}, SizeT64{7}, __LINE__);
    test.IsEqual(SizeT64{value2}, SizeT64{0}, __LINE__);
    test.IsEqual(SizeT64{x.Value}, SizeT64{0}, __LINE__);
    test.IsFalse(x.Negative, __LINE__);
    test.IsEqual(SizeT64{y.Value}, SizeT64{1}, __LINE__);
    test.IsFalse(y.Negative, __LINE__);

    value1 = 8;
    value2 = 3;

    value1.ExtendedGCD(value2, x, y);

    test.IsEqual(SizeT64{value1}, SizeT64{1}, __LINE__);
    test.IsEqual(SizeT64{value2}, SizeT64{0}, __LINE__);
    test.IsEqual(SizeT64{x.Value}, SizeT64{1}, __LINE__);
    test.IsTrue(x.Negative, __LINE__);
    test.IsEqual(SizeT64{y.Value}, SizeT64{3}, __LINE__);
    test.IsFalse(y.Negative, __LINE__);

    value1 = 1000;
    value2 = 3;

    value1.ExtendedGCD(value2, x, y);

    test.IsEqual(SizeT64{value1}, SizeT64{1}, __LINE__);
    test.IsEqual(SizeT64{value2}, SizeT64{0}, __LINE__);
    test.IsEqual(SizeT64{x.Value}, SizeT64{1}, __LINE__);
    test.IsFalse(x.Negative, __LINE__);
    test.IsEqual(SizeT64{y.Value}, SizeT64{333}, __LINE__);
    test.IsTrue(y.Negative, __LINE__);

    value1 = 17;
    value2 = 3120;

    value1.ExtendedGCD(value2, x, y);

    test.IsEqual(SizeT64{value1}, SizeT64{1}, __LINE__);
    test.IsEqual(SizeT64{value2}, SizeT64{0}, __LINE__);
    test.IsEqual(SizeT64{x.Value}, SizeT64{367}, __LINE__);
    test.IsTrue(x.Negative, __LINE__);
    test.IsEqual(SizeT64{y.Value}, SizeT64{2}, __LINE__);
    test.IsFalse(y.Negative, __LINE__);

    value1 = 12200160415121876738ULL;
    value2 = 7540113804746346429;

    value1.ExtendedGCD(value2, x, y);

    test.IsEqual(SizeT64{value1}, SizeT64{1ULL}, __LINE__);
    test.IsEqual(SizeT64{value2}, SizeT64{0}, __LINE__);
    test.IsEqual(SizeT64{x.Value}, SizeT64{2880067194370816120ULL}, __LINE__);
    test.IsTrue(x.Negative, __LINE__);
    test.IsEqual(SizeT64{y.Value}, SizeT64{4660046610375530309ULL}, __LINE__);
    test.IsFalse(y.Negative, __LINE__);

    value1 = 4660046610375530309;
    value2 = 7540113804746346429;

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

    value1 = 9223372036854775807; // INT64_MAX
    value2 = 9223372036854775806;

    value1.ExtendedGCD(value2, x, y);

    test.IsEqual(SizeT64{value1}, SizeT64{1}, __LINE__);
    test.IsEqual(SizeT64{value2}, SizeT64{0}, __LINE__);
    test.IsEqual(SizeT64{x.Value}, SizeT64{1}, __LINE__);
    test.IsFalse(x.Negative, __LINE__);
    test.IsEqual(SizeT64{y.Value}, SizeT64{1}, __LINE__);
    test.IsTrue(y.Negative, __LINE__);

    value1 = 9223372036854775807; // INT64_MAX
    value2 = 4660046610375530309; // F91

    value1.ExtendedGCD(value2, x, y);

    test.IsEqual(SizeT64{value1}, SizeT64{1}, __LINE__);
    test.IsEqual(SizeT64{value2}, SizeT64{0}, __LINE__);
    test.IsEqual(SizeT64{x.Value}, SizeT64{801827198034725995}, __LINE__);
    test.IsFalse(x.Negative, __LINE__);
    test.IsEqual(SizeT64{y.Value}, SizeT64{1587012142813553796}, __LINE__);
    test.IsTrue(y.Negative, __LINE__);

    value1 = 12345;
    value2 = 12345;

    value1.ExtendedGCD(value2, x, y);

    test.IsEqual(SizeT64{value1}, SizeT64{12345}, __LINE__);
    test.IsEqual(SizeT64{value2}, SizeT64{0}, __LINE__);
    test.IsEqual(SizeT64{x.Value}, SizeT64{0}, __LINE__);
    test.IsFalse(x.Negative, __LINE__);
    test.IsEqual(SizeT64{y.Value}, SizeT64{1}, __LINE__);
    test.IsFalse(y.Negative, __LINE__);

    value1 = 0;
    value2 = 0;

    value1.ExtendedGCD(value2, x, y);

    test.IsEqual(SizeT64{value1}, SizeT64{0}, __LINE__);
    test.IsEqual(SizeT64{value2}, SizeT64{0}, __LINE__);
    test.IsEqual(SizeT64{x.Value}, SizeT64{1}, __LINE__);
    test.IsFalse(x.Negative, __LINE__);
    test.IsEqual(SizeT64{y.Value}, SizeT64{0}, __LINE__);
    test.IsFalse(y.Negative, __LINE__);

    value1 = 0;
    value2 = 7;

    value1.ExtendedGCD(value2, x, y);

    test.IsEqual(SizeT64{value1}, SizeT64{7}, __LINE__);
    test.IsEqual(SizeT64{value2}, SizeT64{0}, __LINE__);
    test.IsEqual(SizeT64{x.Value}, SizeT64{0}, __LINE__);
    test.IsFalse(x.Negative, __LINE__);
    test.IsEqual(SizeT64{y.Value}, SizeT64{1}, __LINE__);
    test.IsFalse(y.Negative, __LINE__);

    value1 = 7;
    value2 = 0;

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

    value1 = 1;
    value2 = 2;

    inv = value1.ModInverse(value2);
    test.IsEqual(SizeT64{value1}, SizeT64{1}, __LINE__);
    test.IsTrue(inv, __LINE__);

    value1 = 1;
    value2 = 17;

    inv = value1.ModInverse(value2);
    test.IsEqual(SizeT64{value1}, SizeT64{1}, __LINE__);
    test.IsTrue(inv, __LINE__);

    value1 = 2;
    value2 = 5;

    inv = value1.ModInverse(value2);
    test.IsEqual(SizeT64{value1}, SizeT64{3}, __LINE__);
    test.IsTrue(inv, __LINE__);

    value1 = 3;
    value2 = 11;

    inv = value1.ModInverse(value2);
    test.IsEqual(SizeT64{value1}, SizeT64{4}, __LINE__);
    test.IsTrue(inv, __LINE__);

    value1 = 7;
    value2 = 13;

    inv = value1.ModInverse(value2);
    test.IsEqual(SizeT64{value1}, SizeT64{2}, __LINE__);
    test.IsTrue(inv, __LINE__);

    value1 = 8;
    value2 = 17;

    inv = value1.ModInverse(value2);
    test.IsEqual(SizeT64{value1}, SizeT64{15}, __LINE__);
    test.IsTrue(inv, __LINE__);

    value1 = 17;
    value2 = 3120;

    inv = value1.ModInverse(value2);
    test.IsEqual(SizeT64{value1}, SizeT64{2753}, __LINE__);
    test.IsTrue(inv, __LINE__);

    value1 = 65537;
    value2 = 3120;

    inv = value1.ModInverse(value2);
    test.IsEqual(SizeT64{value1}, SizeT64{2753}, __LINE__);
    test.IsTrue(inv, __LINE__);

    value1 = 3;
    value2 = 1000;

    inv = value1.ModInverse(value2);
    test.IsEqual(SizeT64{value1}, SizeT64{667}, __LINE__);
    test.IsTrue(inv, __LINE__);

    value1 = 999;
    value2 = 1000;

    inv = value1.ModInverse(value2);
    test.IsEqual(SizeT64{value1}, SizeT64{999}, __LINE__);
    test.IsTrue(inv, __LINE__);

    value1 = 1000;
    value2 = 3;

    inv = value1.ModInverse(value2);
    test.IsEqual(SizeT64{value1}, SizeT64{1}, __LINE__);
    test.IsTrue(inv, __LINE__);

    value1 = 2;
    value2 = 4;

    inv = value1.ModInverse(value2);
    test.IsEqual(SizeT64{value1}, SizeT64{2}, __LINE__);
    test.IsFalse(inv, __LINE__);

    value1 = 6;
    value2 = 15;

    inv = value1.ModInverse(value2);
    test.IsEqual(SizeT64{value1}, SizeT64{3}, __LINE__);
    test.IsFalse(inv, __LINE__);

    value1 = 21;
    value2 = 7;

    inv = value1.ModInverse(value2);
    test.IsEqual(SizeT64{value1}, SizeT64{7}, __LINE__);
    test.IsFalse(inv, __LINE__);

    value1 = 99;
    value2 = 78;

    inv = value1.ModInverse(value2);
    test.IsEqual(SizeT64{value1}, SizeT64{3}, __LINE__);
    test.IsFalse(inv, __LINE__);

    value1 = 0;
    value2 = 7;

    inv = value1.ModInverse(value2);
    test.IsEqual(SizeT64{value1}, SizeT64{7}, __LINE__);
    test.IsFalse(inv, __LINE__);

    value1 = 7;
    value2 = 0;

    inv = value1.ModInverse(value2);
    test.IsEqual(SizeT64{value1}, SizeT64{7}, __LINE__);
    test.IsFalse(inv, __LINE__);

    value1 = 0;
    value2 = 0;

    inv = value1.ModInverse(value2);
    test.IsEqual(SizeT64{value1}, SizeT64{0}, __LINE__);
    test.IsFalse(inv, __LINE__);

    value1 = 0;
    value2 = 0;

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

    b_int_c.SubtractBigInt(b_int_b);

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

    b_int_b.SubtractBigInt(b_int_c);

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

    stream.Reset();

    test.Test("BigInt Test 16", TestBigInt16);
    test.Test("BigInt Test 17", TestBigInt17);
    test.Test("BigInt Test 18", TestBigInt18);
    test.Test("BigInt Test 19", TestBigInt19);

    return test.EndTests();
}

} // namespace Test
} // namespace Qentem

#endif
