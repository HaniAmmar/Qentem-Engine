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

#ifndef QENTEM_UNICODE_TESTS_H
#define QENTEM_UNICODE_TESTS_H

#include "Qentem/QTest.hpp"
#include "Qentem/StringStream.hpp"
#include "Qentem/Unicode.hpp"

namespace Qentem {
namespace Test {

static void TestToUTF8(QTest &test) {
    /*
     * HEX         UNICODE      BINARY
     * 0x0000      0            00000000
     * 0x003D      61           00111101
     * 0x007F      127          01111111
     *
     * 0x0080      128          11000010-10000000
     * 0x00A1      161          11000010-10100001
     * 0x07FF      2047         11011111-10111111
     *
     * 0x0800      2048         11100000-10100000-10000000
     * 0x08A7      2215         11100000-10100010-10100111
     * 0xFFFF      65535        11101111-10111111-10111111
     *
     * 0x10000     65536        11110000-10010000-10000000-10000000
     * 0x10A7B     68219        11110000-10010000-10101001-10111011
     * 0xE01EF     917999       11110011-10100000-10000111-10101111
     */

    using QChar = unsigned char;

    StringStream<QChar> stream;

    Unicode::ToUTF<QChar>(stream, 0x0000);
    test.IsEqual(stream.Length(), SizeT{1}, __LINE__);
    test.IsTrue(*(stream.First()) == QChar{'\0'}, __LINE__);
    stream.Clear();

    Unicode::ToUTF<QChar>(stream, 0x003D);
    test.IsEqual(stream.Length(), SizeT{1}, __LINE__);
    test.IsTrue(*(stream.First()) == QChar{'='}, __LINE__);
    stream.Clear();

    Unicode::ToUTF<QChar>(stream, 0x007F);
    test.IsEqual(stream.Length(), SizeT{1}, __LINE__);
    test.IsTrue(*(stream.First()) == QChar{127}, __LINE__);
    stream.Clear();

    Unicode::ToUTF<QChar>(stream, 0x0080);
    test.IsEqual(stream.Length(), SizeT{2}, __LINE__);
    test.IsTrue(*(stream.First()) == QChar{194}, __LINE__);
    test.IsTrue(*(stream.First() + 1U) == QChar{128}, __LINE__);
    stream.Clear();

    Unicode::ToUTF<QChar>(stream, 0x00A1);
    test.IsEqual(stream.Length(), SizeT{2}, __LINE__);
    test.IsTrue(*(stream.First()) == QChar{194}, __LINE__);
    test.IsTrue(*(stream.First() + 1U) == QChar{161}, __LINE__);
    const QChar v00A1[] = "¡";
    test.IsEqual(stream, &(v00A1[0]), __LINE__);
    stream.Clear();

    Unicode::ToUTF<QChar>(stream, 0x07FF);
    test.IsEqual(stream.Length(), SizeT{2}, __LINE__);
    test.IsTrue(*(stream.First()) == QChar{223}, __LINE__);
    test.IsTrue(*(stream.First() + 1U) == QChar{191}, __LINE__);
    stream.Clear();

    Unicode::ToUTF<QChar>(stream, 0x0800);
    test.IsEqual(stream.Length(), SizeT{3}, __LINE__);
    test.IsTrue(*(stream.First()) == QChar{224}, __LINE__);
    test.IsTrue(*(stream.First() + 1U) == QChar{160}, __LINE__);
    test.IsTrue(*(stream.First() + 2U) == QChar{128}, __LINE__);
    stream.Clear();

    Unicode::ToUTF<QChar>(stream, 0x08A7);
    test.IsEqual(stream.Length(), SizeT{3}, __LINE__);
    test.IsTrue(*(stream.First()) == QChar{224}, __LINE__);
    test.IsTrue(*(stream.First() + 1U) == QChar{162}, __LINE__);
    test.IsTrue(*(stream.First() + 2U) == QChar{167}, __LINE__);
    const QChar v08A7[] = "ࢧ";
    test.IsEqual(stream, &(v08A7[0]), __LINE__);
    stream.Clear();

    Unicode::ToUTF<QChar>(stream, 0xFFFF);
    test.IsEqual(stream.Length(), SizeT{3}, __LINE__);
    test.IsTrue(*(stream.First()) == QChar{239}, __LINE__);
    test.IsTrue(*(stream.First() + 1U) == QChar{191}, __LINE__);
    test.IsTrue(*(stream.First() + 2U) == QChar{191}, __LINE__);
    stream.Clear();

    Unicode::ToUTF<QChar>(stream, 0x10000);
    test.IsEqual(stream.Length(), SizeT{4}, __LINE__);
    test.IsTrue(*(stream.First()) == QChar{240}, __LINE__);
    test.IsTrue(*(stream.First() + 1U) == QChar{144}, __LINE__);
    test.IsTrue(*(stream.First() + 2U) == QChar{128}, __LINE__);
    test.IsTrue(*(stream.First() + 3U) == QChar{128}, __LINE__);
    const QChar v10000[] = "𐀀";
    test.IsEqual(stream, &(v10000[0]), __LINE__);
    stream.Clear();

    Unicode::ToUTF<QChar>(stream, 0x10A7B);
    test.IsEqual(stream.Length(), SizeT{4}, __LINE__);
    test.IsTrue(*(stream.First()) == QChar{240}, __LINE__);
    test.IsTrue(*(stream.First() + 1U) == QChar{144}, __LINE__);
    test.IsTrue(*(stream.First() + 2U) == QChar{169}, __LINE__);
    test.IsTrue(*(stream.First() + 3U) == QChar{187}, __LINE__);
    stream.Clear();

    Unicode::ToUTF<QChar>(stream, 0xE01EF);
    test.IsEqual(stream.Length(), SizeT{4}, __LINE__);
    test.IsTrue(*(stream.First()) == QChar{243}, __LINE__);
    test.IsTrue(*(stream.First() + 1U) == QChar{160}, __LINE__);
    test.IsTrue(*(stream.First() + 2U) == QChar{135}, __LINE__);
    test.IsTrue(*(stream.First() + 3U) == QChar{175}, __LINE__);
    stream.Clear();
}

static void TestToUTF16(QTest &test) {
    using QChar = char16_t;

    StringStream<QChar> stream;

    Unicode::ToUTF<QChar>(stream, 0x0000);
    test.IsEqual(stream.Length(), SizeT{1}, __LINE__);
    test.IsTrue(*(stream.First()) == QChar{u'\0'}, __LINE__);
    stream.Clear();

    Unicode::ToUTF<QChar>(stream, 0x003D);
    test.IsEqual(stream.Length(), SizeT{1}, __LINE__);
    test.IsTrue(*(stream.First()) == QChar{u'='}, __LINE__);
    stream.Clear();

    Unicode::ToUTF<QChar>(stream, 0x007F);
    test.IsEqual(stream.Length(), SizeT{1}, __LINE__);
    test.IsTrue(*(stream.First()) == QChar{127}, __LINE__);
    stream.Clear();

    Unicode::ToUTF<QChar>(stream, 0x0080);
    test.IsEqual(stream.Length(), SizeT{1}, __LINE__);
    test.IsTrue(*(stream.First()) == QChar{128}, __LINE__);
    stream.Clear();

    Unicode::ToUTF<QChar>(stream, 0x00A1);
    test.IsEqual(stream.Length(), SizeT{1}, __LINE__);
    test.IsTrue(*(stream.First()) == QChar{161}, __LINE__);
    stream.Clear();

    Unicode::ToUTF<QChar>(stream, 0x07FF);
    test.IsEqual(stream.Length(), SizeT{1}, __LINE__);
    test.IsTrue(*(stream.First()) == QChar{2047}, __LINE__);
    stream.Clear();

    Unicode::ToUTF<QChar>(stream, 0x0800);
    test.IsEqual(stream.Length(), SizeT{1}, __LINE__);
    test.IsTrue(*(stream.First()) == QChar{2048}, __LINE__);
    stream.Clear();

    Unicode::ToUTF<QChar>(stream, 0x08A7);
    test.IsEqual(stream.Length(), SizeT{1}, __LINE__);
    test.IsTrue(*(stream.First()) == QChar{2215}, __LINE__);
    stream.Clear();

    Unicode::ToUTF<QChar>(stream, 0xFFFF);
    test.IsEqual(stream.Length(), SizeT{1}, __LINE__);
    test.IsTrue(*(stream.First()) == QChar{65535}, __LINE__);
    stream.Clear();

    Unicode::ToUTF<QChar>(stream, 0x10000);
    test.IsEqual(stream.Length(), SizeT{2}, __LINE__);
    test.IsTrue(*(stream.First()) == QChar{55296}, __LINE__);
    test.IsTrue(*(stream.First() + 1U) == QChar{56320}, __LINE__);
    stream.Clear();

    Unicode::ToUTF<QChar>(stream, 0x10A7B);
    test.IsEqual(stream.Length(), SizeT{2}, __LINE__);
    test.IsTrue(*(stream.First()) == QChar{55298}, __LINE__);
    test.IsTrue(*(stream.First() + 1U) == QChar{56955}, __LINE__);
    stream.Clear();

    Unicode::ToUTF<QChar>(stream, 0xE01EF);
    test.IsEqual(stream.Length(), SizeT{2}, __LINE__);
    test.IsTrue(*(stream.First()) == QChar{56128}, __LINE__);
    test.IsTrue(*(stream.First() + 1U) == QChar{56815}, __LINE__);
    stream.Clear();
}

static void TestToUTF32(QTest &test) {
    using QChar = char32_t;

    StringStream<char32_t> stream;

    Unicode::ToUTF<QChar>(stream, 0x0000);
    test.IsEqual(stream.Length(), SizeT{1}, __LINE__);
    test.IsTrue(*(stream.First()) == QChar{U'\0'}, __LINE__);
    stream.Clear();

    Unicode::ToUTF<QChar>(stream, 0x003D);
    test.IsEqual(stream.Length(), SizeT{1}, __LINE__);
    test.IsTrue(*(stream.First()) == QChar{U'='}, __LINE__);
    stream.Clear();

    Unicode::ToUTF<QChar>(stream, 0x007F);
    test.IsEqual(stream.Length(), SizeT{1}, __LINE__);
    test.IsTrue(*(stream.First()) == QChar{127}, __LINE__);
    stream.Clear();

    Unicode::ToUTF<QChar>(stream, 0x0080);
    test.IsEqual(stream.Length(), SizeT{1}, __LINE__);
    test.IsTrue(*(stream.First()) == QChar{128}, __LINE__);
    stream.Clear();

    Unicode::ToUTF<QChar>(stream, 0x00A1);
    test.IsEqual(stream.Length(), SizeT{1}, __LINE__);
    test.IsTrue(*(stream.First()) == QChar{161}, __LINE__);
    stream.Clear();

    Unicode::ToUTF<QChar>(stream, 0x07FF);
    test.IsEqual(stream.Length(), SizeT{1}, __LINE__);
    test.IsTrue(*(stream.First()) == QChar{2047}, __LINE__);
    stream.Clear();

    Unicode::ToUTF<QChar>(stream, 0x0800);
    test.IsEqual(stream.Length(), SizeT{1}, __LINE__);
    test.IsTrue(*(stream.First()) == QChar{2048}, __LINE__);
    stream.Clear();

    Unicode::ToUTF<QChar>(stream, 0x08A7);
    test.IsEqual(stream.Length(), SizeT{1}, __LINE__);
    test.IsTrue(*(stream.First()) == QChar{2215}, __LINE__);
    stream.Clear();

    Unicode::ToUTF<QChar>(stream, 0xFFFF);
    test.IsEqual(stream.Length(), SizeT{1}, __LINE__);
    test.IsTrue(*(stream.First()) == QChar{65535}, __LINE__);
    stream.Clear();

    Unicode::ToUTF<QChar>(stream, 0x10000);
    test.IsEqual(stream.Length(), SizeT{1}, __LINE__);
    test.IsTrue(*(stream.First()) == QChar{65536}, __LINE__);
    stream.Clear();

    Unicode::ToUTF<QChar>(stream, 0x10A7B);
    test.IsEqual(stream.Length(), SizeT{1}, __LINE__);
    test.IsTrue(*(stream.First()) == QChar{68219}, __LINE__);
    stream.Clear();

    Unicode::ToUTF<QChar>(stream, 0xE01EF);
    test.IsEqual(stream.Length(), SizeT{1}, __LINE__);
    test.IsTrue(*(stream.First()) == QChar{917999}, __LINE__);
    stream.Clear();
}

// static String<char> decToHex(SizeT code) {
//     StringStream<char> stream;
//     SizeT              hex = 0;

//     while (code != 0) {
//         hex  = code % 16U;
//         code = code / 16;
//         stream += char(hex + ((hex < 10) ? 48U : 55U));
//     }

//     String<char> str = stream.GetString();
//     char *       val = str.Storage();

//     if (str.Length() > 1) {
//         SizeT x = 0;
//         SizeT y = (str.Length() - 1);

//         // Reverse
//         do {
//             char tmp = val[x];
//             val[x]   = val[y];
//             val[y]   = tmp;
//             ++x;
//             --y;
//         } while (x < y);
//     }

//     return str;
// }

// static void convertTo4Hex(SizeT code) {
//     if (code < 0x10000U) {
//         TestOutput::Print("\\u", decToHex(code), '\n');
//     } else {
//         code -= 0x10000U;
//         TestOutput::Print("\n\\u", decToHex(0xD800U | (code >> 10U)).First(), "\\u",
//                           decToHex(0xDC00U | (code & 0x3FFU)).First(), '\n');
//     }
// }

// A code point that is not a Unicode scalar value is written as U+FFFD, in every encoding, so the output is always
// well-formed.
static void TestToUTFInvalidCodePoints(QTest &test) {
    StringStream<char>     utf8_ss;
    StringStream<char16_t> utf16_ss;
    StringStream<char32_t> utf32_ss;

    const SizeT32 invalid[] = {0xD800U,   0xD83DU,   0xDBFFU,   0xDC00U,     0xDE00U,     0xDFFFU,
                               0x110000U, 0x1FFFFFU, 0x200000U, 0x7FFFFFFFU, 0x80000000U, 0xFFFFFFFFU};

    for (SizeT32 code : invalid) {
        Unicode::ToUTF<char>(utf8_ss, code);
        test.IsEqual(utf8_ss, "\xEF\xBF\xBD", __LINE__);
        utf8_ss.Clear();

        Unicode::ToUTF<char16_t>(utf16_ss, code);
        test.IsEqual(utf16_ss, u"\uFFFD", __LINE__);
        utf16_ss.Clear();

        Unicode::ToUTF<char32_t>(utf32_ss, code);
        test.IsEqual(utf32_ss, U"\uFFFD", __LINE__);
        utf32_ss.Clear();
    }

    // The code points on either side of the surrogate block, and the last one, are valid.
    Unicode::ToUTF<char>(utf8_ss, 0xD7FFU);
    test.IsEqual(utf8_ss, "\xED\x9F\xBF", __LINE__);
    utf8_ss.Clear();

    Unicode::ToUTF<char>(utf8_ss, 0xE000U);
    test.IsEqual(utf8_ss, "\xEE\x80\x80", __LINE__);
    utf8_ss.Clear();

    Unicode::ToUTF<char>(utf8_ss, 0x10FFFFU);
    test.IsEqual(utf8_ss, "\xF4\x8F\xBF\xBF", __LINE__);
    utf8_ss.Clear();

    Unicode::ToUTF<char16_t>(utf16_ss, 0xD7FFU);
    test.IsEqual(utf16_ss, u"\uD7FF", __LINE__);
    utf16_ss.Clear();

    Unicode::ToUTF<char16_t>(utf16_ss, 0xE000U);
    test.IsEqual(utf16_ss, u"\uE000", __LINE__);
    utf16_ss.Clear();

    Unicode::ToUTF<char16_t>(utf16_ss, 0x10FFFFU);
    test.IsEqual(utf16_ss.Length(), SizeT{2}, __LINE__);
    test.IsTrue((utf16_ss.First()[0] == char16_t{0xDBFF}) && (utf16_ss.First()[1] == char16_t{0xDFFF}), __LINE__);
    utf16_ss.Clear();

    Unicode::ToUTF<char32_t>(utf32_ss, 0x10FFFFU);
    test.IsEqual(utf32_ss, U"\U0010FFFF", __LINE__);
    utf32_ss.Clear();
}

static void TestUnicodeSurrogateHelpers(QTest &test) {
    test.IsFalse(Unicode::IsHighSurrogate(0xD7FFU), __LINE__);
    test.IsTrue(Unicode::IsHighSurrogate(0xD800U), __LINE__);
    test.IsTrue(Unicode::IsHighSurrogate(0xDBFFU), __LINE__);
    test.IsFalse(Unicode::IsHighSurrogate(0xDC00U), __LINE__);

    test.IsFalse(Unicode::IsLowSurrogate(0xDBFFU), __LINE__);
    test.IsTrue(Unicode::IsLowSurrogate(0xDC00U), __LINE__);
    test.IsTrue(Unicode::IsLowSurrogate(0xDFFFU), __LINE__);
    test.IsFalse(Unicode::IsLowSurrogate(0xE000U), __LINE__);

    test.IsFalse(Unicode::IsSurrogate(0xD7FFU), __LINE__);
    test.IsTrue(Unicode::IsSurrogate(0xD800U), __LINE__);
    test.IsTrue(Unicode::IsSurrogate(0xDFFFU), __LINE__);
    test.IsFalse(Unicode::IsSurrogate(0xE000U), __LINE__);

    test.IsTrue(Unicode::IsValid(0U), __LINE__);
    test.IsTrue(Unicode::IsValid(0xD7FFU), __LINE__);
    test.IsFalse(Unicode::IsValid(0xD800U), __LINE__);
    test.IsFalse(Unicode::IsValid(0xDFFFU), __LINE__);
    test.IsTrue(Unicode::IsValid(0xE000U), __LINE__);
    test.IsTrue(Unicode::IsValid(0x10FFFFU), __LINE__);
    test.IsFalse(Unicode::IsValid(0x110000U), __LINE__);
    test.IsFalse(Unicode::IsValid(0xFFFFFFFFU), __LINE__);

    test.IsEqual(Unicode::CombineSurrogates(0xD800U, 0xDC00U), SizeT32{0x10000U}, __LINE__);
    test.IsEqual(Unicode::CombineSurrogates(0xD83DU, 0xDE00U), SizeT32{0x1F600U}, __LINE__);
    test.IsEqual(Unicode::CombineSurrogates(0xDBFFU, 0xDFFFU), SizeT32{0x10FFFFU}, __LINE__);
}

static void TestToUTFFromUTF8(QTest &test) {
    StringStream<char>     utf8_ss;
    StringStream<char16_t> utf16_ss;
    StringStream<char32_t> utf32_ss;

    // ASCII, and the minimum and maximum values of each UTF-8 sequence length.
    const char valid[] = "A\x7F"
                         "\xC2\x80"
                         "\xDF\xBF"
                         "\xE0\xA0\x80"
                         "\xE2\x82\xAC"
                         "\xEE\x80\x80"
                         "\xEF\xBF\xBF"
                         "\xF0\x90\x80\x80"
                         "\xF0\x9F\x98\x80"
                         "\xF4\x8F\xBF\xBF";

    const SizeT valid_size = (sizeof(valid) - 1U);

    Unicode::ToUTF<char>(utf8_ss, valid, valid + valid_size);
    test.IsEqual(utf8_ss,
                 "A\x7F"
                 "\xC2\x80"
                 "\xDF\xBF"
                 "\xE0\xA0\x80"
                 "\xE2\x82\xAC"
                 "\xEE\x80\x80"
                 "\xEF\xBF\xBF"
                 "\xF0\x90\x80\x80"
                 "\xF0\x9F\x98\x80"
                 "\xF4\x8F\xBF\xBF",
                 __LINE__);

    // The same text converted into UTF-16 and UTF-32.
    Unicode::ToUTF<char16_t>(utf16_ss, valid, valid + valid_size);
    test.IsEqual(utf16_ss,
                 u"A\x7F\x80\u07FF\u0800\u20AC\uE000\uFFFF"
                 u"\U00010000\U0001F600\U0010FFFF",
                 __LINE__);

    Unicode::ToUTF<char32_t>(utf32_ss, valid, valid + valid_size);
    test.IsEqual(utf32_ss,
                 U"A\x7F\x80\u07FF\u0800\u20AC\uE000\uFFFF"
                 U"\U00010000\U0001F600\U0010FFFF",
                 __LINE__);

    utf8_ss.Clear();
    utf16_ss.Clear();
    utf32_ss.Clear();

    // Signed char input must preserve the original byte values.
    const char signed_input[] = "\xC2\xA9";
    Unicode::ToUTF<char32_t>(utf32_ss, signed_input, signed_input + 2);
    test.IsEqual(utf32_ss, U"\u00A9", __LINE__);
    utf32_ss.Clear();

    // Invalid standalone continuation bytes.
    const SizeT8 invalid_continuations[] = {0x80U, 0xBFU};
    Unicode::ToUTF<char>(utf8_ss, invalid_continuations, invalid_continuations + 2);
    test.IsEqual(utf8_ss, "\xEF\xBF\xBD\xEF\xBF\xBD", __LINE__);
    utf8_ss.Clear();

    // Invalid leading bytes.
    const SizeT8 invalid_leads[] = {0xC0U, 0xC1U, 0xF5U, 0xFFU};
    Unicode::ToUTF<char>(utf8_ss, invalid_leads, invalid_leads + 4);
    test.IsEqual(utf8_ss,
                 "\xEF\xBF\xBD\xEF\xBF\xBD"
                 "\xEF\xBF\xBD\xEF\xBF\xBD",
                 __LINE__);
    utf8_ss.Clear();

    // Overlong two-byte encoding.
    const SizeT8 overlong_two[] = {0xC0U, 0xAFU};
    Unicode::ToUTF<char>(utf8_ss, overlong_two, overlong_two + 2);
    test.IsEqual(utf8_ss, "\xEF\xBF\xBD\xEF\xBF\xBD", __LINE__);
    utf8_ss.Clear();

    // Overlong three-byte encoding.
    const SizeT8 overlong_three[] = {0xE0U, 0x80U, 0x80U};
    Unicode::ToUTF<char>(utf8_ss, overlong_three, overlong_three + 3);
    test.IsEqual(utf8_ss, "\xEF\xBF\xBD\xEF\xBF\xBD\xEF\xBF\xBD", __LINE__);
    utf8_ss.Clear();

    // Encoded surrogate value (U+D800).
    const SizeT8 surrogate[] = {0xEDU, 0xA0U, 0x80U};
    Unicode::ToUTF<char>(utf8_ss, surrogate, surrogate + 3);
    test.IsEqual(utf8_ss, "\xEF\xBF\xBD\xEF\xBF\xBD\xEF\xBF\xBD", __LINE__);
    utf8_ss.Clear();

    // Value above U+10FFFF.
    const SizeT8 out_of_range[] = {0xF4U, 0x90U, 0x80U, 0x80U};
    Unicode::ToUTF<char>(utf8_ss, out_of_range, out_of_range + 4);
    test.IsEqual(utf8_ss, "\xEF\xBF\xBD\xEF\xBF\xBD\xEF\xBF\xBD\xEF\xBF\xBD", __LINE__);
    utf8_ss.Clear();

    // A non-continuation byte must remain unconsumed.
    const SizeT8 invalid_then_ascii[] = {0xE2U, 0x41U};
    Unicode::ToUTF<char>(utf8_ss, invalid_then_ascii, invalid_then_ascii + 2);
    test.IsEqual(utf8_ss,
                 "\xEF\xBF\xBD"
                 "A",
                 __LINE__);
    utf8_ss.Clear();

    // Previously consumed continuation bytes are not processed again.
    const SizeT8 partial_then_ascii[] = {0xE2U, 0x82U, 0x41U};
    Unicode::ToUTF<char>(utf8_ss, partial_then_ascii, partial_then_ascii + 3);
    test.IsEqual(utf8_ss,
                 "\xEF\xBF\xBD"
                 "A",
                 __LINE__);
    utf8_ss.Clear();

    // A malformed sequence must not consume the following valid UTF-8 text.
    const SizeT8 invalid_then_valid[] = {0xE2U, 0x41U, 0xC2U, 0xA9U};
    Unicode::ToUTF<char>(utf8_ss, invalid_then_valid, invalid_then_valid + 4);
    test.IsEqual(utf8_ss,
                 "\xEF\xBF\xBD"
                 "A"
                 "\xC2\xA9",
                 __LINE__);
    utf8_ss.Clear();

    // Truncated two-, three-, and four-byte sequences.
    const SizeT8 truncated[] = {0xC2U, 0xE2U, 0x82U, 0xF0U, 0x9FU, 0x98U};

    Unicode::ToUTF<char>(utf8_ss, truncated, truncated + 6);
    test.IsEqual(utf8_ss,
                 "\xEF\xBF\xBD"
                 "\xEF\xBF\xBD"
                 "\xEF\xBF\xBD",
                 __LINE__);
    utf8_ss.Clear();

    // Overlong four-byte encodings (F0 followed by 80..8F). F0 is not accepted here, so the lead and every byte
    // after it are separate errors; a decoder that reads four bytes and then notices would report only one.
    const SizeT8 overlong_four_min[] = {0xF0U, 0x80U, 0x80U, 0x80U};
    Unicode::ToUTF<char32_t>(utf32_ss, overlong_four_min, overlong_four_min + 4);
    test.IsEqual(utf32_ss, U"\uFFFD\uFFFD\uFFFD\uFFFD", __LINE__);
    utf32_ss.Clear();

    const SizeT8 overlong_four_max[] = {0xF0U, 0x8FU, 0xBFU, 0xBFU};
    Unicode::ToUTF<char32_t>(utf32_ss, overlong_four_max, overlong_four_max + 4);
    test.IsEqual(utf32_ss, U"\uFFFD\uFFFD\uFFFD\uFFFD", __LINE__);
    utf32_ss.Clear();

    // Leads F5 to FF can never start a valid sequence, so the bytes after them are errors as well. (A lone F5 gives
    // one replacement either way; it takes the continuation bytes to tell a rejected lead from an accepted one.)
    const SizeT8 lead_f5[] = {0xF5U, 0x80U, 0x80U, 0x80U};
    Unicode::ToUTF<char32_t>(utf32_ss, lead_f5, lead_f5 + 4);
    test.IsEqual(utf32_ss, U"\uFFFD\uFFFD\uFFFD\uFFFD", __LINE__);
    utf32_ss.Clear();

    const SizeT8 lead_f7[] = {0xF7U, 0xBFU, 0xBFU, 0xBFU};
    Unicode::ToUTF<char32_t>(utf32_ss, lead_f7, lead_f7 + 4);
    test.IsEqual(utf32_ss, U"\uFFFD\uFFFD\uFFFD\uFFFD", __LINE__);
    utf32_ss.Clear();

    const SizeT8 lead_f8[] = {0xF8U, 0x88U, 0x80U, 0x80U, 0x80U};
    Unicode::ToUTF<char32_t>(utf32_ss, lead_f8, lead_f8 + 5);
    test.IsEqual(utf32_ss, U"\uFFFD\uFFFD\uFFFD\uFFFD\uFFFD", __LINE__);
    utf32_ss.Clear();

    const SizeT8 lead_ff[] = {0xFFU, 0x80U, 0x80U, 0x80U};
    Unicode::ToUTF<char32_t>(utf32_ss, lead_ff, lead_ff + 4);
    test.IsEqual(utf32_ss, U"\uFFFD\uFFFD\uFFFD\uFFFD", __LINE__);
    utf32_ss.Clear();

    // Embedded null bytes are valid input and do not terminate the range.
    const char embedded_null[] = {'A', '\0', 'B'};
    Unicode::ToUTF<char32_t>(utf32_ss, embedded_null, embedded_null + 3);

    test.IsEqual(utf32_ss.Length(), SizeT{3}, __LINE__);
    test.IsTrue((utf32_ss.First()[0] == U'A') && (utf32_ss.First()[1] == U'\0') && (utf32_ss.First()[2] == U'B'),
                __LINE__);
    utf32_ss.Clear();

    // Empty input.
    Unicode::ToUTF<char>(utf8_ss, valid, valid);
    test.IsEqual(utf8_ss.Length(), SizeT{0}, __LINE__);
}

static void TestToUTFFromUTF16(QTest &test) {
    StringStream<char>     utf8_ss;
    StringStream<char16_t> utf16_ss;
    StringStream<char32_t> utf32_ss;

    const char16_t pair[] = {0xD83D, 0xDE00};
    Unicode::ToUTF<char>(utf8_ss, &(pair[0]), (&(pair[0]) + 2));
    test.IsEqual(utf8_ss, "\xF0\x9F\x98\x80", __LINE__);
    utf8_ss.Clear();

    // The same text into UTF-16 and UTF-32.
    Unicode::ToUTF<char16_t>(utf16_ss, &(pair[0]), (&(pair[0]) + 2));
    test.IsEqual(utf16_ss.Length(), SizeT{2}, __LINE__);
    test.IsTrue((utf16_ss.First()[0] == char16_t{0xD83D}) && (utf16_ss.First()[1] == char16_t{0xDE00}), __LINE__);

    Unicode::ToUTF<char32_t>(utf32_ss, &(pair[0]), (&(pair[0]) + 2));
    test.IsEqual(utf32_ss, U"\U0001F600", __LINE__);
    utf16_ss.Clear();
    utf32_ss.Clear();

    const char16_t extremes[] = {0xD800, 0xDC00, 0xDBFF, 0xDFFF};
    Unicode::ToUTF<char>(utf8_ss, &(extremes[0]), (&(extremes[0]) + 4));
    test.IsEqual(utf8_ss, "\xF0\x90\x80\x80\xF4\x8F\xBF\xBF", __LINE__);
    utf8_ss.Clear();

    const char16_t mixed[] = {u'a', 0xD83D, 0xDE00, u'b', 0x20AC, u'c'};
    Unicode::ToUTF<char>(utf8_ss, &(mixed[0]), (&(mixed[0]) + 6));
    test.IsEqual(utf8_ss,
                 "a\xF0\x9F\x98\x80"
                 "b\xE2\x82\xAC"
                 "c",
                 __LINE__);
    utf8_ss.Clear();

    const char16_t lone_high[] = {0xD83D};
    Unicode::ToUTF<char>(utf8_ss, &(lone_high[0]), (&(lone_high[0]) + 1));
    test.IsEqual(utf8_ss, "\xEF\xBF\xBD", __LINE__);
    utf8_ss.Clear();

    const char16_t lone_low[] = {0xDE00};
    Unicode::ToUTF<char>(utf8_ss, &(lone_low[0]), (&(lone_low[0]) + 1));
    test.IsEqual(utf8_ss, "\xEF\xBF\xBD", __LINE__);
    utf8_ss.Clear();

    const char16_t high_then_plain[] = {0xD83D, u'A'};
    Unicode::ToUTF<char>(utf8_ss, &(high_then_plain[0]), (&(high_then_plain[0]) + 2));
    test.IsEqual(utf8_ss,
                 "\xEF\xBF\xBD"
                 "A",
                 __LINE__);
    utf8_ss.Clear();

    const char16_t high_high_low[] = {0xD83D, 0xD83D, 0xDE00};
    Unicode::ToUTF<char>(utf8_ss, &(high_high_low[0]), (&(high_high_low[0]) + 3));
    test.IsEqual(utf8_ss, "\xEF\xBF\xBD\xF0\x9F\x98\x80", __LINE__);
    utf8_ss.Clear();

    const char16_t low_then_high[] = {0xDE00, 0xD83D};
    Unicode::ToUTF<char>(utf8_ss, &(low_then_high[0]), (&(low_then_high[0]) + 2));
    test.IsEqual(utf8_ss, "\xEF\xBF\xBD\xEF\xBF\xBD", __LINE__);
    utf8_ss.Clear();

    // A pair that is cut by `end` is not completed from the unit beyond it.
    Unicode::ToUTF<char>(utf8_ss, &(pair[0]), (&(pair[0]) + 1));
    test.IsEqual(utf8_ss, "\xEF\xBF\xBD", __LINE__);
    utf8_ss.Clear();

    // Signed 16-bit input is read as unsigned code units: D83D DE00 is a pair even though both are negative as `short`.
    const short signed_pair[] = {static_cast<short>(0xD83D), static_cast<short>(0xDE00)};
    Unicode::ToUTF<char>(utf8_ss, &(signed_pair[0]), (&(signed_pair[0]) + 2));
    test.IsEqual(utf8_ss, "\xF0\x9F\x98\x80", __LINE__);
    utf8_ss.Clear();

    const short signed_bmp[] = {static_cast<short>(0xFFFD), static_cast<short>(0x20AC), static_cast<short>(0xE000)};
    Unicode::ToUTF<char>(utf8_ss, &(signed_bmp[0]), (&(signed_bmp[0]) + 3));
    test.IsEqual(utf8_ss, "\xEF\xBF\xBD\xE2\x82\xAC\xEE\x80\x80", __LINE__);
    utf8_ss.Clear();

    // Empty text.
    Unicode::ToUTF<char>(utf8_ss, &(pair[0]), &(pair[0]));
    test.IsEqual(utf8_ss.Length(), SizeT{0}, __LINE__);
}

static void TestToUTFFromUTF32(QTest &test) {
    StringStream<char> utf8_ss;

    // Signed 32-bit input (for example wchar_t where it is signed): a negative value is a value above U+10FFFF.
    const int signed_text[] = {-1, 0x41, static_cast<int>(0x80000000U), 0x1F600};
    Unicode::ToUTF<char>(utf8_ss, &(signed_text[0]), (&(signed_text[0]) + 4));
    test.IsEqual(utf8_ss,
                 "\xEF\xBF\xBD"
                 "A"
                 "\xEF\xBF\xBD"
                 "\xF0\x9F\x98\x80",
                 __LINE__);
    utf8_ss.Clear();

    // Valid scalar values pass through; surrogates and out-of-range values become U+FFFD.
    const char32_t text[] = {U'A', 0xD800, 0x110000, U'\U0001F600', 0xDFFF, 0xFFFFFFFF, U'\u20AC'};
    Unicode::ToUTF<char>(utf8_ss, &(text[0]), (&(text[0]) + 7));
    test.IsEqual(utf8_ss, "A\xEF\xBF\xBD\xEF\xBF\xBD\xF0\x9F\x98\x80\xEF\xBF\xBD\xEF\xBF\xBD\xE2\x82\xAC", __LINE__);
    utf8_ss.Clear();

    // A UTF-32 text never combines surrogate values: a "pair" in UTF-32 is two invalid values.
    const char32_t not_a_pair[] = {0xD83D, 0xDE00};
    Unicode::ToUTF<char>(utf8_ss, &(not_a_pair[0]), (&(not_a_pair[0]) + 2));
    test.IsEqual(utf8_ss, "\xEF\xBF\xBD\xEF\xBF\xBD", __LINE__);
}

static int RunUnicodeTests() {
    // convertTo4Hex(0x10A7B);
    // convertTo4Hex(0x1F859);
    // convertTo4Hex(0x10283);

    QTest test{"Unicode.hpp", __FILE__};

    test.PrintGroupName();

    test.Test("ToUTF 8 Test", TestToUTF8);
    test.Test("ToUTF 16 Test", TestToUTF16);
    test.Test("ToUTF 32 Test", TestToUTF32);

    test.Test("ToUTF Invalid Code Points Test", TestToUTFInvalidCodePoints);
    test.Test("Unicode Surrogate Helpers Test", TestUnicodeSurrogateHelpers);
    test.Test("ToUTF From UTF-8 Test", TestToUTFFromUTF8);
    test.Test("ToUTF From UTF-16 Test", TestToUTFFromUTF16);
    test.Test("ToUTF From UTF-32 Test", TestToUTFFromUTF32);

    return test.EndTests();
}

} // namespace Test
} // namespace Qentem

#endif
