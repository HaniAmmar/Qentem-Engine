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

#ifndef QENTEM_TO_CHARS_HELPER_TESTS_H
#define QENTEM_TO_CHARS_HELPER_TESTS_H

#include "Qentem/QTest.hpp"
#include "Qentem/ToCharsHelper.hpp"
#include "Qentem/LiteStream.hpp"
#include "Qentem/StringView.hpp"

namespace Qentem {
namespace Test {

// "0x" followed by exactly sizeof(void *) * 2 uppercase hexadecimal digits.
static bool IsPointerText(const LiteStream &buffer) noexcept {
    const SizeT digits = static_cast<SizeT>(sizeof(void *) * 2U);

    bool ok = (buffer.Length() == (digits + SizeT{2}));

    const char *str = buffer.First();

    if (ok) {
        ok &= ((str[0] == '0') && (str[1] == 'x'));

        for (SizeT i = SizeT{2}; i < buffer.Length(); ++i) {
            const char ch = str[i];

            ok &= (((ch >= '0') && (ch <= '9')) || ((ch >= 'A') && (ch <= 'F')));
        }
    }

    return ok;
}

static void TestToCharsHelperText(QTest &test, LiteStream &buffer) {
    ToCharsHelper to_char_h_{};

    // No values writes nothing.
    to_char_h_.Write(buffer);
    test.IsEqual(buffer.Length(), SizeT{0}, __LINE__);

    // String literals, pointers, arrays.
    to_char_h_.Write(buffer, "hello");
    test.IsEqual(buffer, "hello", __LINE__);
    buffer.Clear();

    const char *const_ptr = "pointer";
    to_char_h_.Write(buffer, const_ptr);
    test.IsEqual(buffer, "pointer", __LINE__);
    buffer.Clear();

    char array[] = "array";
    to_char_h_.Write(buffer, array);
    test.IsEqual(buffer, "array", __LINE__);
    buffer.Clear();

    to_char_h_.Write(buffer, "");
    test.IsEqual(buffer.Length(), SizeT{0}, __LINE__);

    // A null C string is written as an empty string.
    const char *null_str = nullptr;
    to_char_h_.Write(buffer, "[", null_str, "]");
    test.IsEqual(buffer, "[]", __LINE__);
    buffer.Clear();

    // Single characters.
    to_char_h_.Write(buffer, 'x');
    test.IsEqual(buffer, "x", __LINE__);
    buffer.Clear();

    to_char_h_.Write(buffer, static_cast<signed char>('s'));
    test.IsEqual(buffer, "s", __LINE__);
    buffer.Clear();

    to_char_h_.Write(buffer, static_cast<unsigned char>('u'));
    test.IsEqual(buffer, "u", __LINE__);
    buffer.Clear();

    const unsigned char unsigned_str[] = {'u', 'c', 's', '\0'};
    to_char_h_.Write(buffer, static_cast<const unsigned char *>(&(unsigned_str[0])));
    test.IsEqual(buffer, "ucs", __LINE__);
    buffer.Clear();

    // Control characters are written as they are.
    to_char_h_.Write(buffer, "line1\n", '\t', "line2\r\n");
    test.IsEqual(buffer, "line1\n\tline2\r\n", __LINE__);
    buffer.Clear();
}

static void TestToCharsHelperKeywords(QTest &test, LiteStream &buffer) {
    ToCharsHelper to_char_h_{};

    to_char_h_.Write(buffer, true);
    test.IsEqual(buffer, "true", __LINE__);
    buffer.Clear();

    to_char_h_.Write(buffer, false);
    test.IsEqual(buffer, "false", __LINE__);
    buffer.Clear();

    to_char_h_.Write(buffer, nullptr);
    test.IsEqual(buffer, "null", __LINE__);
    buffer.Clear();
}

static void TestToCharsHelperIntegers(QTest &test, LiteStream &buffer) {
    ToCharsHelper to_char_h_{};

    to_char_h_.Write(buffer, 0);
    test.IsEqual(buffer, "0", __LINE__);
    buffer.Clear();

    to_char_h_.Write(buffer, -42);
    test.IsEqual(buffer, "-42", __LINE__);
    buffer.Clear();

    to_char_h_.Write(buffer, static_cast<short>(-32768));
    test.IsEqual(buffer, "-32768", __LINE__);
    buffer.Clear();

    to_char_h_.Write(buffer, static_cast<short>(32767));
    test.IsEqual(buffer, "32767", __LINE__);
    buffer.Clear();

    to_char_h_.Write(buffer, static_cast<unsigned short>(65535U));
    test.IsEqual(buffer, "65535", __LINE__);
    buffer.Clear();

    to_char_h_.Write(buffer, 2147483647);
    test.IsEqual(buffer, "2147483647", __LINE__);
    buffer.Clear();

    to_char_h_.Write(buffer, 4294967295U);
    test.IsEqual(buffer, "4294967295", __LINE__);
    buffer.Clear();
}

static void TestToCharsHelperIntegerLimits(QTest &test, LiteStream &buffer) {
    ToCharsHelper to_char_h_{};

    to_char_h_.Write(buffer, (-2147483647 - 1));
    test.IsEqual(buffer, "-2147483648", __LINE__);
    buffer.Clear();

    // `long` is 32 bits on some platforms and 64 bits on others.
    if constexpr (sizeof(long) == 8U) {
        to_char_h_.Write(buffer, (-9223372036854775807L - 1L));
        test.IsEqual(buffer, "-9223372036854775808", __LINE__);
        buffer.Clear();

        to_char_h_.Write(buffer, 18446744073709551615UL);
        test.IsEqual(buffer, "18446744073709551615", __LINE__);
        buffer.Clear();
    } else {
        to_char_h_.Write(buffer, (-2147483647L - 1L));
        test.IsEqual(buffer, "-2147483648", __LINE__);
        buffer.Clear();

        to_char_h_.Write(buffer, 4294967295UL);
        test.IsEqual(buffer, "4294967295", __LINE__);
        buffer.Clear();
    }

    to_char_h_.Write(buffer, (-9223372036854775807LL - 1LL));
    test.IsEqual(buffer, "-9223372036854775808", __LINE__);
    buffer.Clear();

    to_char_h_.Write(buffer, 9223372036854775807LL);
    test.IsEqual(buffer, "9223372036854775807", __LINE__);
    buffer.Clear();

    to_char_h_.Write(buffer, 18446744073709551615ULL);
    test.IsEqual(buffer, "18446744073709551615", __LINE__);
    buffer.Clear();
}

// Real numbers are written with at most two fractional digits, without trailing zeros.
static void TestToCharsHelperReals(QTest &test, LiteStream &buffer) {
    ToCharsHelper to_char_h_{};

    to_char_h_.Write(buffer, 1.5F);
    test.IsEqual(buffer, "1.5", __LINE__);
    buffer.Clear();

    to_char_h_.Write(buffer, 3.14159F);
    test.IsEqual(buffer, "3.14", __LINE__);
    buffer.Clear();

    to_char_h_.SetFloatFormat(5U);

    to_char_h_.Write(buffer, 3.14159F);
    test.IsEqual(buffer, "3.14159", __LINE__);
    buffer.Clear();

    to_char_h_.ResetFloatFormat();

    to_char_h_.Write(buffer, -0.5F);
    test.IsEqual(buffer, "-0.5", __LINE__);
    buffer.Clear();

    to_char_h_.SetFloatFormat(5U, Digit::RealFormatType::Fixed);

    to_char_h_.Write(buffer, -0.5F);
    test.IsEqual(buffer, "-0.50000", __LINE__);
    buffer.Clear();

    to_char_h_.ResetFloatFormat();

    to_char_h_.Write(buffer, 2.0);
    test.IsEqual(buffer, "2", __LINE__);
    buffer.Clear();

    to_char_h_.Write(buffer, 100.0);
    test.IsEqual(buffer, "100", __LINE__);
    buffer.Clear();

    to_char_h_.Write(buffer, 0.0);
    test.IsEqual(buffer, "0", __LINE__);
    buffer.Clear();

    to_char_h_.Write(buffer, 0.1);
    test.IsEqual(buffer, "0.1", __LINE__);
    buffer.Clear();

    to_char_h_.Write(buffer, 0.05);
    test.IsEqual(buffer, "0.05", __LINE__);
    buffer.Clear();

    to_char_h_.Write(buffer, -2.25);
    test.IsEqual(buffer, "-2.25", __LINE__);
    buffer.Clear();

    to_char_h_.Write(buffer, 123456.789);
    test.IsEqual(buffer, "123456.79", __LINE__);
    buffer.Clear();

    // Rounding that carries into the integer part.
    to_char_h_.Write(buffer, 9.999);
    test.IsEqual(buffer, "10", __LINE__);
    buffer.Clear();

    to_char_h_.Write(buffer, 0.996);
    test.IsEqual(buffer, "1", __LINE__);
    buffer.Clear();

    // Values that round to zero.
    to_char_h_.Write(buffer, 0.001);
    test.IsEqual(buffer, "0", __LINE__);
    buffer.Clear();

    to_char_h_.Write(buffer, 1e-7);
    test.IsEqual(buffer, "0", __LINE__);
    buffer.Clear();

    // Large values are written in full, not in scientific notation.
    to_char_h_.Write(buffer, 1e20);
    test.IsEqual(buffer, "100000000000000000000", __LINE__);
    buffer.Clear();

    to_char_h_.Write(buffer, 3.4028235e38F);
    test.IsEqual(buffer, "340282346638528859811704183484516925440", __LINE__);
    buffer.Clear();

    // Non-finite values.
    QNumber64 q_inf{0x7FF0000000000000ULL};
    QNumber64 q_nan{0x7FF8000000000000ULL};

    to_char_h_.Write(buffer, q_inf.Real);
    test.IsEqual(buffer, "inf", __LINE__);
    buffer.Clear();

    q_inf.Natural = 0xFFF0000000000000ULL;

    to_char_h_.Write(buffer, q_inf.Real);
    test.IsEqual(buffer, "-inf", __LINE__);
    buffer.Clear();

    to_char_h_.Write(buffer, q_nan.Real);
    test.IsEqual(buffer, "nan", __LINE__);
    buffer.Clear();

    q_inf.Natural = 0xFFF8000000000000ULL;

    to_char_h_.Write(buffer, q_nan.Real);
    test.IsEqual(buffer, "nan", __LINE__);
    buffer.Clear();

    q_inf.Natural = 0x7FF0000000000001ULL;

    to_char_h_.Write(buffer, q_nan.Real);
    test.IsEqual(buffer, "nan", __LINE__);
    buffer.Clear();

    q_inf.Natural = 0xFFF0000000000001ULL;

    to_char_h_.Write(buffer, q_nan.Real);
    test.IsEqual(buffer, "nan", __LINE__);
    buffer.Clear();
}

static void TestToCharsHelperUnicode(QTest &test, LiteStream &buffer) {
    ToCharsHelper to_char_h_{};

    // Single code points are written as UTF-8.
    to_char_h_.Write(buffer, u'a');
    test.IsEqual(buffer, "a", __LINE__);
    buffer.Clear();

    to_char_h_.Write(buffer, u'\u00E9'); // 2 bytes
    test.IsEqual(buffer, "\xC3\xA9", __LINE__);
    buffer.Clear();

    to_char_h_.Write(buffer, u'\u20AC'); // 3 bytes
    test.IsEqual(buffer, "\xE2\x82\xAC", __LINE__);
    buffer.Clear();

    to_char_h_.Write(buffer, U'\u20AC');
    test.IsEqual(buffer, "\xE2\x82\xAC", __LINE__);
    buffer.Clear();

    to_char_h_.Write(buffer, U'\U0001F600'); // 4 bytes
    test.IsEqual(buffer, "\xF0\x9F\x98\x80", __LINE__);
    buffer.Clear();

    to_char_h_.Write(buffer, L'\u00E9');
    test.IsEqual(buffer, "\xC3\xA9", __LINE__);
    buffer.Clear();

    to_char_h_.Write(buffer, L'\u20AC');
    test.IsEqual(buffer, "\xE2\x82\xAC", __LINE__);
    buffer.Clear();

    // Strings.
    to_char_h_.Write(buffer, u"h\u00E9llo \u20AC");
    test.IsEqual(buffer, "h\xC3\xA9llo \xE2\x82\xAC", __LINE__);
    buffer.Clear();

    to_char_h_.Write(buffer, U"h\u00E9llo \U0001F600");
    test.IsEqual(buffer, "h\xC3\xA9llo \xF0\x9F\x98\x80", __LINE__);
    buffer.Clear();

    to_char_h_.Write(buffer, L"h\u00E9llo \u20AC");
    test.IsEqual(buffer, "h\xC3\xA9llo \xE2\x82\xAC", __LINE__);
    buffer.Clear();

    // Empty strings.
    to_char_h_.Write(buffer, u"", U"", L"");
    test.IsEqual(buffer.Length(), SizeT{0}, __LINE__);

    // Mixed encodings in one call.
    to_char_h_.Write(buffer, "a", u'\u00E9', U'\u20AC', L"z");
    test.IsEqual(buffer,
                 "a\xC3\xA9\xE2\x82\xAC"
                 "z",
                 __LINE__);
    buffer.Clear();
}

// Anything with begin() and end() is written element by element.
static void TestToCharsHelperRanges(QTest &test, LiteStream &buffer) {
    ToCharsHelper to_char_h_{};

    const StringView<char> view{"view"};
    to_char_h_.Write(buffer, view);
    test.IsEqual(buffer, "view", __LINE__);
    buffer.Clear();

    const StringView<char> empty_view{"", SizeT{0}};
    to_char_h_.Write(buffer, "[", empty_view, "]");
    test.IsEqual(buffer, "[]", __LINE__);
    buffer.Clear();

    const unsigned char       bytes[] = {'a', 'b', 'c'};
    StringView<unsigned char> bytes_view{&(bytes[0]), SizeT{3}};
    to_char_h_.Write(buffer, bytes_view);
    test.IsEqual(buffer, "abc", __LINE__);
    buffer.Clear();

    const StringView<char16_t> view16{u"v16\u00E9"};
    to_char_h_.Write(buffer, view16);
    test.IsEqual(buffer, "v16\xC3\xA9", __LINE__);
    buffer.Clear();

    const StringView<char32_t> view32{U"v32\U0001F600"};
    to_char_h_.Write(buffer, view32);
    test.IsEqual(buffer, "v32\xF0\x9F\x98\x80", __LINE__);
    buffer.Clear();

    const wchar_t             wch = 0x07FF;
    const StringView<wchar_t> wchr{&wch, 1};

    to_char_h_.Write(buffer, wchr);
    test.IsEqual(buffer, "߿", __LINE__);
    buffer.Clear();

    // A stream can be written into another stream.
    LiteStream inner;
    inner.Write("inner", SizeT{5});

    to_char_h_.Write(buffer, "<", inner, ">");
    test.IsEqual(buffer, "<inner>", __LINE__);
    buffer.Clear();
}

// Pointers (other than character pointers) are written as 0x<zero-padded uppercase hex>.
static void TestToCharsHelperPointers(QTest &test, LiteStream &buffer) {
    ToCharsHelper to_char_h_{};

    // Pointers to numbers and to other objects print their address, not the pointed-to value.
    int              number{5};
    unsigned int     number2{9};
    bool             flag{true};
    LiteStream       other;
    StringView<char> view{"view"};

    to_char_h_.Write(buffer, static_cast<const void *>(&buffer));
    test.IsEqual(buffer.Length(), static_cast<SizeT>((sizeof(void *) * 2U) + 2U), __LINE__);
    test.IsEqualBytes(buffer.First(), "0x", 2U, __LINE__);

    if (buffer.Length() == static_cast<SizeT>((sizeof(void *) * 2U) + 2U)) {
        SystemLong x_number = Digit::HexStringToNumber<SystemLong>((buffer.First() + 2U), buffer.Length() - 2U);
        test.IsEqual(x_number, reinterpret_cast<SystemLong>(&buffer), __LINE__);
    }

    buffer.Clear();

    to_char_h_.Write(buffer, &number);
    test.IsTrue(IsPointerText(buffer), __LINE__);

    to_char_h_.Write(other, static_cast<const void *>(&number));
    test.IsEqual(buffer, other, __LINE__);
    buffer.Clear();
    other.Clear();

    to_char_h_.Write(buffer, &number2);
    test.IsTrue(IsPointerText(buffer), __LINE__);

    to_char_h_.Write(other, static_cast<const void *>(&number2));
    test.IsEqual(buffer, other, __LINE__);
    buffer.Clear();
    other.Clear();

    to_char_h_.Write(buffer, &flag);
    test.IsTrue(IsPointerText(buffer), __LINE__);
    buffer.Clear();

    to_char_h_.Write(buffer, &view);
    test.IsTrue(IsPointerText(buffer), __LINE__);
    buffer.Clear();

    // The same address, written twice, is written identically.
    to_char_h_.Write(buffer, &number, &number);
    test.IsEqual(buffer.Length(), static_cast<SizeT>((sizeof(void *) * 2U + 2U) * 2U), __LINE__);
    buffer.Clear();
}

// Several values in one call, and several calls into the same stream (QConsole::Print() style).
static void TestToCharsHelperMultiple(QTest &test, LiteStream &buffer) {
    ToCharsHelper to_char_h_{};

    to_char_h_.Write(buffer, "a=", 1, ", b=", true, ", c=", 2.5, ", d=", nullptr, '\n');
    test.IsEqual(buffer, "a=1, b=true, c=2.5, d=null\n", __LINE__);
    buffer.Clear();

    to_char_h_.Write(buffer, "\x1b[31m", "Failed", "\x1b[0m", ": ", -7, " != ", 7U, '\n');
    test.IsEqual(buffer, "\x1b[31mFailed\x1b[0m: -7 != 7\n", __LINE__);
    buffer.Clear();

    // Calls append; they never overwrite.
    to_char_h_.Write(buffer, "one");
    to_char_h_.Write(buffer, ' ', 2, ' ');
    to_char_h_.Write(buffer, "three");
    test.IsEqual(buffer, "one 2 three", __LINE__);
    buffer.Clear();

    // Values are written in order, from left to right.
    to_char_h_.Write(buffer, 1, 2, 3, 4, 5, 6, 7, 8, 9, 10);
    test.IsEqual(buffer, "12345678910", __LINE__);
    buffer.Clear();

    // Existing content is kept.
    buffer.Write("prefix:", SizeT{7});
    to_char_h_.Write(buffer, 42);
    test.IsEqual(buffer, "prefix:42", __LINE__);
    buffer.Clear();
}

// Output that outgrows the stream's first allocation must not be truncated or corrupted.
static void TestToCharsHelperLargeOutput(QTest &test, LiteStream &buffer) {
    ToCharsHelper to_char_h_{};

    // 0..1999 written as separate numbers: 10 * 1 + 90 * 2 + 900 * 3 + 1000 * 4 = 6890 characters.
    for (int i = 0; i < 2000; ++i) {
        to_char_h_.Write(buffer, i);
    }

    test.IsEqual(buffer.Length(), SizeT{6890}, __LINE__);
    test.IsEqual(StringView<char>{buffer.First(), SizeT{12}}, StringView<char>{"012345678910"}, __LINE__);
    test.IsEqual(StringView<char>{(buffer.First() + (buffer.Length() - SizeT{8})), SizeT{8}},
                 StringView<char>{"19981999"}, __LINE__);
    buffer.Clear();

    // The same 16-byte chunk, repeated across several pages, stays intact.
    static constexpr SizeT CHUNK_LENGTH = 16U;
    static constexpr SizeT CHUNKS       = 900U; // 14,400 bytes

    const char *chunk = "0123456789abcdef";

    for (SizeT i = 0; i < CHUNKS; ++i) {
        to_char_h_.Write(buffer, chunk);
    }

    test.IsEqual(buffer.Length(), (CHUNK_LENGTH * CHUNKS), __LINE__);

    bool intact = true;

    for (SizeT i = 0; i < CHUNKS; ++i) {
        intact = ((StringView<char>{(buffer.First() + (i * CHUNK_LENGTH)), CHUNK_LENGTH} == StringView<char>{chunk}) &&
                  intact);
    }

    test.IsTrue(intact, __LINE__);
    buffer.Clear();

    // One long string, larger than two pages.
    LiteStream source;

    for (SizeT i = 0; i < SizeT{10000}; ++i) {
        source.Write(static_cast<char>('a' + static_cast<char>(i % SizeT{26})));
    }

    to_char_h_.Write(buffer, "[", source, "]");
    test.IsEqual(buffer.Length(), SizeT{10002}, __LINE__);
    test.IsEqual(buffer.First()[0], '[', __LINE__);
    test.IsEqual(buffer.First()[10001], ']', __LINE__);
    test.IsEqual(buffer.First()[10000], static_cast<char>('a' + static_cast<char>(9999 % 26)), __LINE__);
    buffer.Clear();
}

static void TestToCharsHelperSignedCharPointer(QTest &test, LiteStream &buffer) {
    ToCharsHelper to_char_h_{};

    const signed char str[] = {'s', 'i', 'g', 'n', 'e', 'd', '\0'};

    to_char_h_.Write(buffer, static_cast<const signed char *>(&(str[0])));
    test.IsEqual(buffer, "signed", __LINE__);
    buffer.Clear();
}

static void TestToCharsHelperSurrogatePairs(QTest &test, LiteStream &buffer) {
    ToCharsHelper to_char_h_{};

    to_char_h_.Write(buffer, u"\U0001F600");
    test.IsEqualBytes(buffer.First(), "\xF0\x9F\x98\x80", buffer.Length(), __LINE__);
    test.IsEqual(buffer.Length(), SizeT{4}, __LINE__);
    buffer.Clear();

    to_char_h_.Write(buffer, char16_t{55357});
    to_char_h_.Write(buffer, char16_t{56832});
    test.IsEqualBytes(buffer.First(), "\xF0\x9F\x98\x80", buffer.Length(), __LINE__);
    test.IsEqual(buffer.Length(), SizeT{4}, __LINE__);
    buffer.Clear();

    to_char_h_.Write(buffer, u"a\U0001F600b\u20ACc");
    test.IsEqual(buffer,
                 "a\xF0\x9F\x98\x80"
                 "b\xE2\x82\xAC"
                 "c",
                 __LINE__);
    buffer.Clear();

    const StringView<char16_t> view{u"x\U0001F600y"};
    to_char_h_.Write(buffer, view);
    test.IsEqual(buffer,
                 "x\xF0\x9F\x98\x80"
                 "y",
                 __LINE__);
    buffer.Clear();
}

static int RunToCharsHelperTests() {
    QTest test{"ToCharsHelper.hpp", __FILE__};

    test.PrintGroupName();

    LiteStream buffer{};

    test.Test("ToCharsHelper Text Test", TestToCharsHelperText, false, buffer);
    test.Test("ToCharsHelper Keywords Test", TestToCharsHelperKeywords, false, buffer);
    test.Test("ToCharsHelper Integers Test", TestToCharsHelperIntegers, false, buffer);
    test.Test("ToCharsHelper Integer Limits Test", TestToCharsHelperIntegerLimits, false, buffer);
    test.Test("ToCharsHelper Reals Test", TestToCharsHelperReals, false, buffer);
    test.Test("ToCharsHelper Unicode Test", TestToCharsHelperUnicode, false, buffer);
    test.Test("ToCharsHelper Ranges Test", TestToCharsHelperRanges, false, buffer);
    test.Test("ToCharsHelper Pointers Test", TestToCharsHelperPointers, false, buffer);
    test.Test("ToCharsHelper Multiple Values Test", TestToCharsHelperMultiple, false, buffer);
    test.Test("ToCharsHelper Large Output Test", TestToCharsHelperLargeOutput, false, buffer);

    test.Test("ToCharsHelper Signed Char Pointer Test", TestToCharsHelperSignedCharPointer, false, buffer);
    test.Test("ToCharsHelper Surrogate Pairs Test", TestToCharsHelperSurrogatePairs, false, buffer);

    return test.EndTests();
}

} // namespace Test
} // namespace Qentem

#endif
