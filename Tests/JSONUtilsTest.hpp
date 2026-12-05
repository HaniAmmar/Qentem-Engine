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

#include "Qentem/QTest.hpp"
#include "Qentem/JSONUtils.hpp"
#include "Qentem/StringStream.hpp"

#ifndef QENTEM_JSON_UTILS_TESTS_H
#define QENTEM_JSON_UTILS_TESTS_H

namespace Qentem {
namespace Test {

static void Escape(const char *str, StringStream<char> &buffer) {
    JSONUtils::Escape(str, StringUtils::Count(str), buffer);
}

static void TestEscapeJSON(QTest &test) {
    const char        *str;
    StringStream<char> buffer;
    /*
     * "
     * \
     * /
     * \b
     * \f
     * \n
     * \r
     * \t
     */

    str = "\"";
    Escape(str, buffer);
    test.IsEqual(buffer, R"(\")", __LINE__);
    buffer.Clear();

    str = "\\";
    Escape(str, buffer);
    test.IsEqual(buffer, R"(\\)", __LINE__);
    buffer.Clear();

    str = "/";
    Escape(str, buffer);
    test.IsEqual(buffer, R"(\/)", __LINE__);
    buffer.Clear();

    str = "\b";
    Escape(str, buffer);
    test.IsEqual(buffer, R"(\b)", __LINE__);
    buffer.Clear();

    str = "\f";
    Escape(str, buffer);
    test.IsEqual(buffer, R"(\f)", __LINE__);
    buffer.Clear();

    str = "\n";
    Escape(str, buffer);
    test.IsEqual(buffer, R"(\n)", __LINE__);
    buffer.Clear();

    str = "\r";
    Escape(str, buffer);
    test.IsEqual(buffer, R"(\r)", __LINE__);
    buffer.Clear();

    str = "\t";
    Escape(str, buffer);
    test.IsEqual(buffer, R"(\t)", __LINE__);
    buffer.Clear();

    str = "\"\"";
    Escape(str, buffer);
    test.IsEqual(buffer, R"(\"\")", __LINE__);
    buffer.Clear();

    str = "\\\\";
    Escape(str, buffer);
    test.IsEqual(buffer, R"(\\\\)", __LINE__);
    buffer.Clear();

    str = "//";
    Escape(str, buffer);
    test.IsEqual(buffer, R"(\/\/)", __LINE__);
    buffer.Clear();

    str = "\b\b";
    Escape(str, buffer);
    test.IsEqual(buffer, R"(\b\b)", __LINE__);
    buffer.Clear();

    str = "\f\f";
    Escape(str, buffer);
    test.IsEqual(buffer, R"(\f\f)", __LINE__);
    buffer.Clear();

    str = "\n\n";
    Escape(str, buffer);
    test.IsEqual(buffer, R"(\n\n)", __LINE__);
    buffer.Clear();

    str = "\r\r";
    Escape(str, buffer);
    test.IsEqual(buffer, R"(\r\r)", __LINE__);
    buffer.Clear();

    str = "\t\t";
    Escape(str, buffer);
    test.IsEqual(buffer, R"(\t\t)", __LINE__);
    buffer.Clear();

    str = R"(""")";
    Escape(str, buffer);
    test.IsEqual(buffer, R"(\"\"\")", __LINE__);
    buffer.Clear();

    str = R"(\\\)";
    Escape(str, buffer);
    test.IsEqual(buffer, R"(\\\\\\)", __LINE__);
    buffer.Clear();

    str = "///";
    Escape(str, buffer);
    test.IsEqual(buffer, R"(\/\/\/)", __LINE__);
    buffer.Clear();

    str = "\b\b\b";
    Escape(str, buffer);
    test.IsEqual(buffer, R"(\b\b\b)", __LINE__);
    buffer.Clear();

    str = "\f\f\f";
    Escape(str, buffer);
    test.IsEqual(buffer, R"(\f\f\f)", __LINE__);
    buffer.Clear();

    str = "\n\n\n";
    Escape(str, buffer);
    test.IsEqual(buffer, R"(\n\n\n)", __LINE__);
    buffer.Clear();

    str = "\r\r\r";
    Escape(str, buffer);
    test.IsEqual(buffer, R"(\r\r\r)", __LINE__);
    buffer.Clear();

    str = "\t\t\t";
    Escape(str, buffer);
    test.IsEqual(buffer, R"(\t\t\t)", __LINE__);
    buffer.Clear();

    str = " \"";
    Escape(str, buffer);
    test.IsEqual(buffer, R"( \")", __LINE__);
    buffer.Clear();

    str = " \\";
    Escape(str, buffer);
    test.IsEqual(buffer, R"( \\)", __LINE__);
    buffer.Clear();

    str = " /";
    Escape(str, buffer);
    test.IsEqual(buffer, R"( \/)", __LINE__);
    buffer.Clear();

    str = " \b";
    Escape(str, buffer);
    test.IsEqual(buffer, R"( \b)", __LINE__);
    buffer.Clear();

    str = " \f";
    Escape(str, buffer);
    test.IsEqual(buffer, R"( \f)", __LINE__);
    buffer.Clear();

    str = " \n";
    Escape(str, buffer);
    test.IsEqual(buffer, R"( \n)", __LINE__);
    buffer.Clear();

    str = " \r";
    Escape(str, buffer);
    test.IsEqual(buffer, R"( \r)", __LINE__);
    buffer.Clear();

    str = " \t";
    Escape(str, buffer);
    test.IsEqual(buffer, R"( \t)", __LINE__);
    buffer.Clear();

    str = "\" ";
    Escape(str, buffer);
    test.IsEqual(buffer, R"(\" )", __LINE__);
    buffer.Clear();

    str = "\\ ";
    Escape(str, buffer);
    test.IsEqual(buffer, R"(\\ )", __LINE__);
    buffer.Clear();

    str = "/ ";
    Escape(str, buffer);
    test.IsEqual(buffer, R"(\/ )", __LINE__);
    buffer.Clear();

    str = "\b ";
    Escape(str, buffer);
    test.IsEqual(buffer, R"(\b )", __LINE__);
    buffer.Clear();

    str = "\f ";
    Escape(str, buffer);
    test.IsEqual(buffer, R"(\f )", __LINE__);
    buffer.Clear();

    str = "\n ";
    Escape(str, buffer);
    test.IsEqual(buffer, R"(\n )", __LINE__);
    buffer.Clear();

    str = "\r ";
    Escape(str, buffer);
    test.IsEqual(buffer, R"(\r )", __LINE__);
    buffer.Clear();

    str = "\t ";
    Escape(str, buffer);
    test.IsEqual(buffer, R"(\t )", __LINE__);
    buffer.Clear();

    str = " \" ";
    Escape(str, buffer);
    test.IsEqual(buffer, R"( \" )", __LINE__);
    buffer.Clear();

    str = " \\ ";
    Escape(str, buffer);
    test.IsEqual(buffer, R"( \\ )", __LINE__);
    buffer.Clear();

    str = " / ";
    Escape(str, buffer);
    test.IsEqual(buffer, R"( \/ )", __LINE__);
    buffer.Clear();

    str = " \b ";
    Escape(str, buffer);
    test.IsEqual(buffer, R"( \b )", __LINE__);
    buffer.Clear();

    str = " \f ";
    Escape(str, buffer);
    test.IsEqual(buffer, R"( \f )", __LINE__);
    buffer.Clear();

    str = " \n ";
    Escape(str, buffer);
    test.IsEqual(buffer, R"( \n )", __LINE__);
    buffer.Clear();

    str = " \r ";
    Escape(str, buffer);
    test.IsEqual(buffer, R"( \r )", __LINE__);
    buffer.Clear();

    str = " \t ";
    Escape(str, buffer);
    test.IsEqual(buffer, R"( \t )", __LINE__);
    buffer.Clear();

    str = R"(" ")";
    Escape(str, buffer);
    test.IsEqual(buffer, R"(\" \")", __LINE__);
    buffer.Clear();

    str = R"(\ \)";
    Escape(str, buffer);
    test.IsEqual(buffer, R"(\\ \\)", __LINE__);
    buffer.Clear();

    str = "/ /";
    Escape(str, buffer);
    test.IsEqual(buffer, R"(\/ \/)", __LINE__);
    buffer.Clear();

    str = "\b \b";
    Escape(str, buffer);
    test.IsEqual(buffer, R"(\b \b)", __LINE__);
    buffer.Clear();

    str = "\f \f";
    Escape(str, buffer);
    test.IsEqual(buffer, R"(\f \f)", __LINE__);
    buffer.Clear();

    str = "\n \n";
    Escape(str, buffer);
    test.IsEqual(buffer, R"(\n \n)", __LINE__);
    buffer.Clear();

    str = "\r \r";
    Escape(str, buffer);
    test.IsEqual(buffer, R"(\r \r)", __LINE__);
    buffer.Clear();

    str = "\t \t";
    Escape(str, buffer);
    test.IsEqual(buffer, R"(\t \t)", __LINE__);
    buffer.Clear();

    str = "\"\\/\b\f\n\r\t";
    Escape(str, buffer);
    test.IsEqual(buffer, R"(\"\\\/\b\f\n\r\t)", __LINE__);
    buffer.Clear();

    str = "\t\r\n\f\b/\\\"";
    Escape(str, buffer);
    test.IsEqual(buffer, R"(\t\r\n\f\b\/\\\")", __LINE__);
    buffer.Clear();
}

static void TestUnEscapeJSON1(QTest &test) {
    StringStream<char> buffer;
    const char        *str1;
    const char        *str2;
    SizeT              len1;
    SizeT              len2;

    str1 = R"(\")";
    str2 = "\"";
    len1 = StringUtils::Count(str1);
    len2 = JSONUtils::UnEscape(str1, len1, buffer);
    test.IsEqual(len2, len1, __LINE__);
    test.IsTrue((buffer == str2), __LINE__);
    buffer.Clear();

    str1 = R"(\\)";
    str2 = "\\";
    len1 = StringUtils::Count(str1);
    len2 = JSONUtils::UnEscape(str1, len1, buffer);
    test.IsEqual(len2, len1, __LINE__);
    test.IsTrue((buffer == str2), __LINE__);
    buffer.Clear();

    str1 = R"(\/)";
    str2 = "/";
    len1 = StringUtils::Count(str1);
    len2 = JSONUtils::UnEscape(str1, len1, buffer);
    test.IsEqual(len2, len1, __LINE__);
    test.IsTrue((buffer == str2), __LINE__);
    buffer.Clear();

    str1 = R"(\b)";
    str2 = "\b";
    len1 = StringUtils::Count(str1);
    len2 = JSONUtils::UnEscape(str1, len1, buffer);
    test.IsEqual(len2, len1, __LINE__);
    test.IsTrue((buffer == str2), __LINE__);
    buffer.Clear();

    str1 = R"(\f)";
    str2 = "\f";
    len1 = StringUtils::Count(str1);
    len2 = JSONUtils::UnEscape(str1, len1, buffer);
    test.IsEqual(len2, len1, __LINE__);
    test.IsTrue((buffer == str2), __LINE__);
    buffer.Clear();

    str1 = R"(\n)";
    str2 = "\n";
    len1 = StringUtils::Count(str1);
    len2 = JSONUtils::UnEscape(str1, len1, buffer);
    test.IsEqual(len2, len1, __LINE__);
    test.IsTrue((buffer == str2), __LINE__);
    buffer.Clear();

    str1 = R"(\r)";
    str2 = "\r";
    len1 = StringUtils::Count(str1);
    len2 = JSONUtils::UnEscape(str1, len1, buffer);
    test.IsEqual(len2, len1, __LINE__);
    test.IsTrue((buffer == str2), __LINE__);
    buffer.Clear();

    str1 = R"(\t)";
    str2 = "\t";
    len1 = StringUtils::Count(str1);
    len2 = JSONUtils::UnEscape(str1, len1, buffer);
    test.IsEqual(len2, len1, __LINE__);
    test.IsTrue((buffer == str2), __LINE__);
    buffer.Clear();

    str1 = R"(\"\")";
    str2 = "\"\"";
    len1 = StringUtils::Count(str1);
    len2 = JSONUtils::UnEscape(str1, len1, buffer);
    test.IsEqual(len2, len1, __LINE__);
    test.IsTrue((buffer == str2), __LINE__);
    buffer.Clear();

    str1 = R"(\\\\)";
    str2 = R"(\\)";
    len1 = StringUtils::Count(str1);
    len2 = JSONUtils::UnEscape(str1, len1, buffer);
    test.IsEqual(len2, len1, __LINE__);
    test.IsTrue((buffer == str2), __LINE__);
    buffer.Clear();

    str1 = R"(\/\/)";
    str2 = "//";
    len1 = StringUtils::Count(str1);
    len2 = JSONUtils::UnEscape(str1, len1, buffer);
    test.IsEqual(len2, len1, __LINE__);
    test.IsTrue((buffer == str2), __LINE__);
    buffer.Clear();

    str1 = R"(\b\b)";
    str2 = "\b\b";
    len1 = StringUtils::Count(str1);
    len2 = JSONUtils::UnEscape(str1, len1, buffer);
    test.IsEqual(len2, len1, __LINE__);
    test.IsTrue((buffer == str2), __LINE__);
    buffer.Clear();

    str1 = R"(\f\f)";
    str2 = "\f\f";
    len1 = StringUtils::Count(str1);
    len2 = JSONUtils::UnEscape(str1, len1, buffer);
    test.IsEqual(len2, len1, __LINE__);
    test.IsTrue((buffer == str2), __LINE__);
    buffer.Clear();

    str1 = R"(\n\n)";
    str2 = "\n\n";
    len1 = StringUtils::Count(str1);
    len2 = JSONUtils::UnEscape(str1, len1, buffer);
    test.IsEqual(len2, len1, __LINE__);
    test.IsTrue((buffer == str2), __LINE__);
    buffer.Clear();

    str1 = R"(\r\r)";
    str2 = "\r\r";
    len1 = StringUtils::Count(str1);
    len2 = JSONUtils::UnEscape(str1, len1, buffer);
    test.IsEqual(len2, len1, __LINE__);
    test.IsTrue((buffer == str2), __LINE__);
    buffer.Clear();

    str1 = R"(\t\t)";
    str2 = "\t\t";
    len1 = StringUtils::Count(str1);
    len2 = JSONUtils::UnEscape(str1, len1, buffer);
    test.IsEqual(len2, len1, __LINE__);
    test.IsTrue((buffer == str2), __LINE__);
    buffer.Clear();

    str1 = R"(\"\"\")";
    str2 = R"(""")";
    len1 = StringUtils::Count(str1);
    len2 = JSONUtils::UnEscape(str1, len1, buffer);
    test.IsEqual(len2, len1, __LINE__);
    test.IsTrue((buffer == str2), __LINE__);
    buffer.Clear();

    str1 = R"(\\\\\\)";
    str2 = R"(\\\)";
    len1 = StringUtils::Count(str1);
    len2 = JSONUtils::UnEscape(str1, len1, buffer);
    test.IsEqual(len2, len1, __LINE__);
    test.IsTrue((buffer == str2), __LINE__);
    buffer.Clear();

    str1 = R"(\/\/\/)";
    str2 = "///";
    len1 = StringUtils::Count(str1);
    len2 = JSONUtils::UnEscape(str1, len1, buffer);
    test.IsEqual(len2, len1, __LINE__);
    test.IsTrue((buffer == str2), __LINE__);
    buffer.Clear();

    str1 = R"(\b\b\b)";
    str2 = "\b\b\b";
    len1 = StringUtils::Count(str1);
    len2 = JSONUtils::UnEscape(str1, len1, buffer);
    test.IsEqual(len2, len1, __LINE__);
    test.IsTrue((buffer == str2), __LINE__);
    buffer.Clear();

    str1 = R"(\f\f\f)";
    str2 = "\f\f\f";
    len1 = StringUtils::Count(str1);
    len2 = JSONUtils::UnEscape(str1, len1, buffer);
    test.IsEqual(len2, len1, __LINE__);
    test.IsTrue((buffer == str2), __LINE__);
    buffer.Clear();

    str1 = R"(\n\n\n)";
    str2 = "\n\n\n";
    len1 = StringUtils::Count(str1);
    len2 = JSONUtils::UnEscape(str1, len1, buffer);
    test.IsEqual(len2, len1, __LINE__);
    test.IsTrue((buffer == str2), __LINE__);
    buffer.Clear();

    str1 = R"(\r\r\r)";
    str2 = "\r\r\r";
    len1 = StringUtils::Count(str1);
    len2 = JSONUtils::UnEscape(str1, len1, buffer);
    test.IsEqual(len2, len1, __LINE__);
    test.IsTrue((buffer == str2), __LINE__);
    buffer.Clear();

    str1 = R"(\t\t\t)";
    str2 = "\t\t\t";
    len1 = StringUtils::Count(str1);
    len2 = JSONUtils::UnEscape(str1, len1, buffer);
    test.IsEqual(len2, len1, __LINE__);
    test.IsTrue((buffer == str2), __LINE__);
    buffer.Clear();

    str1 = R"( \")";
    str2 = " \"";
    len1 = StringUtils::Count(str1);
    len2 = JSONUtils::UnEscape(str1, len1, buffer);
    test.IsEqual(len2, len1, __LINE__);
    test.IsTrue((buffer == str2), __LINE__);
    buffer.Clear();

    str1 = R"( \\)";
    str2 = " \\";
    len1 = StringUtils::Count(str1);
    len2 = JSONUtils::UnEscape(str1, len1, buffer);
    test.IsEqual(len2, len1, __LINE__);
    test.IsTrue((buffer == str2), __LINE__);
    buffer.Clear();

    str1 = R"( \/)";
    str2 = " /";
    len1 = StringUtils::Count(str1);
    len2 = JSONUtils::UnEscape(str1, len1, buffer);
    test.IsEqual(len2, len1, __LINE__);
    test.IsTrue((buffer == str2), __LINE__);
    buffer.Clear();

    str1 = R"( \b)";
    str2 = " \b";
    len1 = StringUtils::Count(str1);
    len2 = JSONUtils::UnEscape(str1, len1, buffer);
    test.IsEqual(len2, len1, __LINE__);
    test.IsTrue((buffer == str2), __LINE__);
    buffer.Clear();

    str1 = R"( \f)";
    str2 = " \f";
    len1 = StringUtils::Count(str1);
    len2 = JSONUtils::UnEscape(str1, len1, buffer);
    test.IsEqual(len2, len1, __LINE__);
    test.IsTrue((buffer == str2), __LINE__);
    buffer.Clear();

    str1 = R"( \n)";
    str2 = " \n";
    len1 = StringUtils::Count(str1);
    len2 = JSONUtils::UnEscape(str1, len1, buffer);
    test.IsEqual(len2, len1, __LINE__);
    test.IsTrue((buffer == str2), __LINE__);
    buffer.Clear();

    str1 = R"( \r)";
    str2 = " \r";
    len1 = StringUtils::Count(str1);
    len2 = JSONUtils::UnEscape(str1, len1, buffer);
    test.IsEqual(len2, len1, __LINE__);
    test.IsTrue((buffer == str2), __LINE__);
    buffer.Clear();

    str1 = R"( \t)";
    str2 = " \t";
    len1 = StringUtils::Count(str1);
    len2 = JSONUtils::UnEscape(str1, len1, buffer);
    test.IsEqual(len2, len1, __LINE__);
    test.IsTrue((buffer == str2), __LINE__);
    buffer.Clear();

    str1 = R"(\" )";
    str2 = "\" ";
    len1 = StringUtils::Count(str1);
    len2 = JSONUtils::UnEscape(str1, len1, buffer);
    test.IsEqual(len2, len1, __LINE__);
    test.IsTrue((buffer == str2), __LINE__);
    buffer.Clear();

    str1 = R"(\\ )";
    str2 = "\\ ";
    len1 = StringUtils::Count(str1);
    len2 = JSONUtils::UnEscape(str1, len1, buffer);
    test.IsEqual(len2, len1, __LINE__);
    test.IsTrue((buffer == str2), __LINE__);
    buffer.Clear();

    str1 = R"(\/ )";
    str2 = "/ ";
    len1 = StringUtils::Count(str1);
    len2 = JSONUtils::UnEscape(str1, len1, buffer);
    test.IsEqual(len2, len1, __LINE__);
    test.IsTrue((buffer == str2), __LINE__);
    buffer.Clear();

    str1 = R"(\b )";
    str2 = "\b ";
    len1 = StringUtils::Count(str1);
    len2 = JSONUtils::UnEscape(str1, len1, buffer);
    test.IsEqual(len2, len1, __LINE__);
    test.IsTrue((buffer == str2), __LINE__);
    buffer.Clear();

    str1 = R"(\f )";
    str2 = "\f ";
    len1 = StringUtils::Count(str1);
    len2 = JSONUtils::UnEscape(str1, len1, buffer);
    test.IsEqual(len2, len1, __LINE__);
    test.IsTrue((buffer == str2), __LINE__);
    buffer.Clear();
}

static void TestUnEscapeJSON2(QTest &test) {
    StringStream<char> buffer;
    const char        *str1;
    const char        *str2;
    SizeT              len1;
    SizeT              len2;

    str1 = R"(\n )";
    str2 = "\n ";
    len1 = StringUtils::Count(str1);
    len2 = JSONUtils::UnEscape(str1, len1, buffer);
    test.IsEqual(len2, len1, __LINE__);
    test.IsTrue((buffer == str2), __LINE__);
    buffer.Clear();

    str1 = R"(\r )";
    str2 = "\r ";
    len1 = StringUtils::Count(str1);
    len2 = JSONUtils::UnEscape(str1, len1, buffer);
    test.IsEqual(len2, len1, __LINE__);
    test.IsTrue((buffer == str2), __LINE__);
    buffer.Clear();

    str1 = R"(\t )";
    str2 = "\t ";
    len1 = StringUtils::Count(str1);
    len2 = JSONUtils::UnEscape(str1, len1, buffer);
    test.IsEqual(len2, len1, __LINE__);
    test.IsTrue((buffer == str2), __LINE__);
    buffer.Clear();

    str1 = R"( \" )";
    str2 = " \" ";
    len1 = StringUtils::Count(str1);
    len2 = JSONUtils::UnEscape(str1, len1, buffer);
    test.IsEqual(len2, len1, __LINE__);
    test.IsTrue((buffer == str2), __LINE__);
    buffer.Clear();

    str1 = R"( \\ )";
    str2 = " \\ ";
    len1 = StringUtils::Count(str1);
    len2 = JSONUtils::UnEscape(str1, len1, buffer);
    test.IsEqual(len2, len1, __LINE__);
    test.IsTrue((buffer == str2), __LINE__);
    buffer.Clear();

    str1 = R"( \/ )";
    str2 = " / ";
    len1 = StringUtils::Count(str1);
    len2 = JSONUtils::UnEscape(str1, len1, buffer);
    test.IsEqual(len2, len1, __LINE__);
    test.IsTrue((buffer == str2), __LINE__);
    buffer.Clear();

    str1 = R"( \b )";
    str2 = " \b ";
    len1 = StringUtils::Count(str1);
    len2 = JSONUtils::UnEscape(str1, len1, buffer);
    test.IsEqual(len2, len1, __LINE__);
    test.IsTrue((buffer == str2), __LINE__);
    buffer.Clear();

    str1 = R"( \f )";
    str2 = " \f ";
    len1 = StringUtils::Count(str1);
    len2 = JSONUtils::UnEscape(str1, len1, buffer);
    test.IsEqual(len2, len1, __LINE__);
    test.IsTrue((buffer == str2), __LINE__);
    buffer.Clear();

    str1 = R"( \n )";
    str2 = " \n ";
    len1 = StringUtils::Count(str1);
    len2 = JSONUtils::UnEscape(str1, len1, buffer);
    test.IsEqual(len2, len1, __LINE__);
    test.IsTrue((buffer == str2), __LINE__);
    buffer.Clear();

    str1 = R"( \r )";
    str2 = " \r ";
    len1 = StringUtils::Count(str1);
    len2 = JSONUtils::UnEscape(str1, len1, buffer);
    test.IsEqual(len2, len1, __LINE__);
    test.IsTrue((buffer == str2), __LINE__);
    buffer.Clear();

    str1 = R"( \t )";
    str2 = " \t ";
    len1 = StringUtils::Count(str1);
    len2 = JSONUtils::UnEscape(str1, len1, buffer);
    test.IsEqual(len2, len1, __LINE__);
    test.IsTrue((buffer == str2), __LINE__);
    buffer.Clear();

    str1 = R"(\" \")";
    str2 = "\" \"";
    len1 = StringUtils::Count(str1);
    len2 = JSONUtils::UnEscape(str1, len1, buffer);
    test.IsEqual(len2, len1, __LINE__);
    test.IsTrue((buffer == str2), __LINE__);
    buffer.Clear();

    str1 = R"(\\ \\)";
    str2 = "\\ \\";
    len1 = StringUtils::Count(str1);
    len2 = JSONUtils::UnEscape(str1, len1, buffer);
    test.IsEqual(len2, len1, __LINE__);
    test.IsTrue((buffer == str2), __LINE__);
    buffer.Clear();

    str1 = R"(\/ \/)";
    str2 = "/ /";
    len1 = StringUtils::Count(str1);
    len2 = JSONUtils::UnEscape(str1, len1, buffer);
    test.IsEqual(len2, len1, __LINE__);
    test.IsTrue((buffer == str2), __LINE__);
    buffer.Clear();

    str1 = R"(\b \b)";
    str2 = "\b \b";
    len1 = StringUtils::Count(str1);
    len2 = JSONUtils::UnEscape(str1, len1, buffer);
    test.IsEqual(len2, len1, __LINE__);
    test.IsTrue((buffer == str2), __LINE__);
    buffer.Clear();

    str1 = R"(\f \f)";
    str2 = "\f \f";
    len1 = StringUtils::Count(str1);
    len2 = JSONUtils::UnEscape(str1, len1, buffer);
    test.IsEqual(len2, len1, __LINE__);
    test.IsTrue((buffer == str2), __LINE__);
    buffer.Clear();

    str1 = R"(\n \n)";
    str2 = "\n \n";
    len1 = StringUtils::Count(str1);
    len2 = JSONUtils::UnEscape(str1, len1, buffer);
    test.IsEqual(len2, len1, __LINE__);
    test.IsTrue((buffer == str2), __LINE__);
    buffer.Clear();

    str1 = R"(\r \r)";
    str2 = "\r \r";
    len1 = StringUtils::Count(str1);
    len2 = JSONUtils::UnEscape(str1, len1, buffer);
    test.IsEqual(len2, len1, __LINE__);
    test.IsTrue((buffer == str2), __LINE__);
    buffer.Clear();

    str1 = R"(\t \t)";
    str2 = "\t \t";
    len1 = StringUtils::Count(str1);
    len2 = JSONUtils::UnEscape(str1, len1, buffer);
    test.IsEqual(len2, len1, __LINE__);
    test.IsTrue((buffer == str2), __LINE__);
    buffer.Clear();

    str1 = R"(\"\\\/\b\f\n\r\t)";
    str2 = "\"\\/\b\f\n\r\t";
    len1 = StringUtils::Count(str1);
    len2 = JSONUtils::UnEscape(str1, len1, buffer);
    test.IsEqual(len2, len1, __LINE__);
    test.IsTrue((buffer == str2), __LINE__);
    buffer.Clear();

    str1 = R"(\t\r\n\f\b\/\\\")";
    str2 = "\t\r\n\f\b/\\\"";
    len1 = StringUtils::Count(str1);
    len2 = JSONUtils::UnEscape(str1, len1, buffer);
    test.IsEqual(len2, len1, __LINE__);
    test.IsTrue((buffer == str2), __LINE__);
    buffer.Clear();

    str1 = R"(\u003D)";
    str2 = "=";
    len1 = StringUtils::Count(str1);
    len2 = JSONUtils::UnEscape(str1, len1, buffer);
    test.IsEqual(len2, len1, __LINE__);
    test.IsTrue((buffer == str2), __LINE__);
    buffer.Clear();

    str1 = R"(\u00a1)";
    str2 = "¡";
    len1 = StringUtils::Count(str1);
    len2 = JSONUtils::UnEscape(str1, len1, buffer);
    test.IsEqual(len2, len1, __LINE__);
    test.IsTrue((buffer == str2), __LINE__);
    buffer.Clear();

    str1 = R"(\u08A7)";
    str2 = "ࢧ";
    len1 = StringUtils::Count(str1);
    len2 = JSONUtils::UnEscape(str1, len1, buffer);
    test.IsEqual(len2, len1, __LINE__);
    test.IsTrue((buffer == str2), __LINE__);
    buffer.Clear();

    str1 = R"(\ud802\uDE7B)";
    str2 = "𐩻";
    len1 = StringUtils::Count(str1);
    len2 = JSONUtils::UnEscape(str1, len1, buffer);
    test.IsEqual(len2, len1, __LINE__);
    test.IsTrue((buffer == str2), __LINE__);
    buffer.Clear();

    str1 = R"(\uD83E\uFC59)";
    str2 = "\xEF\xBF\xBD\xEF\xB1\x99";
    len1 = StringUtils::Count(str1);
    len2 = JSONUtils::UnEscape(str1, len1, buffer);
    test.IsEqual(len2, len1, __LINE__);
    test.IsTrue((buffer == str2), __LINE__);
    buffer.Clear();

    str1 = R"(\UD800\UDE83W\U003DW\UD800\UDE83\U00A1\UD83E\UFC59\U08A7)";
    str2 = "𐊃W=W𐊃¡"
           "\xEF\xBF\xBD\xEF\xB1\x99"
           "ࢧ";
    len1 = StringUtils::Count(str1);
    len2 = JSONUtils::UnEscape(str1, len1, buffer);
    test.IsEqual(len2, len1, __LINE__);
    test.IsTrue((buffer == str2), __LINE__);
    buffer.Clear();

    str1 = "";
    str2 = "";
    len1 = StringUtils::Count(str1);
    len2 = JSONUtils::UnEscape(str1, len1, buffer);
    test.IsEqual(len2, len1, __LINE__);
    test.IsTrue((buffer == str2), __LINE__);
    buffer.Clear();

    str1 = "abcd";
    len1 = StringUtils::Count(str1);
    len2 = JSONUtils::UnEscape(str1, len1, buffer);
    test.IsEqual(len2, len1, __LINE__);
    test.IsEqual(buffer.Length(), 0U, __LINE__);
    buffer.Clear();

    str1 = R"(abcd\"efgh)";
    str2 = R"(abcd"efgh)";
    len1 = StringUtils::Count(str1);
    len2 = JSONUtils::UnEscape(str1, len1, buffer);
    test.IsEqual(len2, len1, __LINE__);
    test.IsTrue((buffer == str2), __LINE__);
    buffer.Clear();

    str1 = R"(abcd\"efgh\"1234)";
    str2 = R"(abcd"efgh"1234)";
    len1 = StringUtils::Count(str1);
    len2 = JSONUtils::UnEscape(str1, len1, buffer);
    test.IsEqual(len2, len1, __LINE__);
    test.IsTrue((buffer == str2), __LINE__);
    buffer.Clear();

    str1 = R"(abcd\""asd)";
    str2 = R"(abcd")";
    len1 = StringUtils::Count(str1);
    len2 = JSONUtils::UnEscape(str1, len1, buffer);
    test.IsEqual(len2, 7U, __LINE__);
    test.IsTrue((buffer == str2), __LINE__);
    buffer.Clear();

    str1 = R"(a\"bcd"asd)";
    str2 = R"(a"bcd)";
    len1 = StringUtils::Count(str1);
    len2 = JSONUtils::UnEscape(str1, len1, buffer);
    test.IsEqual(len2, 7U, __LINE__);
    test.IsTrue((buffer == str2), __LINE__);
    buffer.Clear();

    str1 = R"(")";
    str2 = R"()";
    len1 = StringUtils::Count(str1);
    len2 = JSONUtils::UnEscape(str1, len1, buffer);
    test.IsEqual(len2, len1, __LINE__);
    test.IsTrue((buffer == str2), __LINE__);
    buffer.Clear();

    str1 = R"(\uD83E\uFC5)";
    len1 = StringUtils::Count(str1);
    len2 = JSONUtils::UnEscape(str1, len1, buffer);
    test.IsEqual(len2, 0U, __LINE__);
    buffer.Clear();

    str1 = R"(\u00a)";
    len1 = StringUtils::Count(str1);
    len2 = JSONUtils::UnEscape(str1, len1, buffer);
    test.IsEqual(len2, 0U, __LINE__);
}

template <typename LineNumber_T>
static void CheckUnEscapeText(QTest &test, const char *input, const char *expected, LineNumber_T line) {
    StringStream<char> buffer;
    const SizeT        length = StringUtils::Count(input);

    test.IsEqual(JSONUtils::UnEscape(input, length, buffer), length, line);
    test.IsEqual(buffer, expected, line);
}

// A high surrogate (D800-DBFF) followed by a low surrogate (DC00-DFFF) is one code point, on every plane.
static void TestUnEscapeSurrogatePairs(QTest &test) {
    CheckUnEscapeText(test, R"(\uD800\uDC00)", "\xF0\x90\x80\x80", __LINE__); // U+10000, first supplementary
    CheckUnEscapeText(test, R"(\uD83D\uDE00)", "\xF0\x9F\x98\x80", __LINE__); // U+1F600, plane 1
    CheckUnEscapeText(test, R"(\uD840\uDC00)", "\xF0\xA0\x80\x80", __LINE__); // U+20000, plane 2
    CheckUnEscapeText(test, R"(\uD880\uDC00)", "\xF0\xB0\x80\x80", __LINE__); // U+30000, plane 3
    CheckUnEscapeText(test, R"(\uD8C0\uDC00)", "\xF1\x80\x80\x80", __LINE__); // U+40000, plane 4
    CheckUnEscapeText(test, R"(\uD900\uDC00)", "\xF1\x90\x80\x80", __LINE__); // U+50000, plane 5 (high surrogate D9xx)
    CheckUnEscapeText(test, R"(\uDA00\uDC00)", "\xF2\x90\x80\x80", __LINE__); // U+90000, plane 9 (DAxx)
    CheckUnEscapeText(test, R"(\uDB40\uDC01)", "\xF3\xA0\x80\x81", __LINE__); // U+E0001, plane 14 (language tag)
    CheckUnEscapeText(test, R"(\uDB80\uDC00)", "\xF3\xB0\x80\x80", __LINE__); // U+F0000, plane 15
    CheckUnEscapeText(test, R"(\uDBFF\uDFFF)", "\xF4\x8F\xBF\xBF", __LINE__); // U+10FFFF, the last code point

    // Upper-case U and mixed case are accepted, as elsewhere in this library.
    CheckUnEscapeText(test, R"(\UDBFF\UDFFF)", "\xF4\x8F\xBF\xBF", __LINE__);
    CheckUnEscapeText(test, R"(\uDBFF\UDFFF)", "\xF4\x8F\xBF\xBF", __LINE__);
    CheckUnEscapeText(test, R"(\udbff\udfff)", "\xF4\x8F\xBF\xBF", __LINE__);

    // Pairs between other characters.
    CheckUnEscapeText(test, R"(a\uD83D\uDE00b\u20ACc\uDBFF\uDFFFd)",
                      "a\xF0\x9F\x98\x80"
                      "b\xE2\x82\xAC"
                      "c\xF4\x8F\xBF\xBF"
                      "d",
                      __LINE__);
}

// An unpaired surrogate becomes U+FFFD. The text around it is never consumed or altered.
static void TestUnEscapeUnpairedSurrogates(QTest &test) {
    CheckUnEscapeText(test, R"(a\uDC00b)",
                      "a\xEF\xBF\xBD"
                      "b",
                      __LINE__); // lone low
    CheckUnEscapeText(test, R"(a\uD83Db)",
                      "a\xEF\xBF\xBD"
                      "b",
                      __LINE__);                                      // lone high
    CheckUnEscapeText(test, R"(a\uD83D)", "a\xEF\xBF\xBD", __LINE__); // lone high at the very end
    CheckUnEscapeText(test, R"(\uDBFF)", "\xEF\xBF\xBD", __LINE__);

    // A high surrogate followed by an escape that is not a low surrogate: that escape stands on its own.
    CheckUnEscapeText(test, R"(\uD800\u0041)",
                      "\xEF\xBF\xBD"
                      "A",
                      __LINE__);
    CheckUnEscapeText(test, R"(\uD83E\uFC59)", "\xEF\xBF\xBD\xEF\xB1\x99", __LINE__);
    CheckUnEscapeText(test, R"(\uDBFF\uE000)", "\xEF\xBF\xBD\xEE\x80\x80", __LINE__);
    CheckUnEscapeText(test, R"(\uD83D\n\t)", "\xEF\xBF\xBD\n\t", __LINE__);

    // A high surrogate followed by plain text keeps all of that text.
    CheckUnEscapeText(test, R"(\uD83Dabcdefgh)",
                      "\xEF\xBF\xBD"
                      "abcdefgh",
                      __LINE__);

    // Only a high surrogate directly followed by a low surrogate pairs up.
    CheckUnEscapeText(test, R"(\uD83D\uD83D\uDE00)", "\xEF\xBF\xBD\xF0\x9F\x98\x80", __LINE__);
    CheckUnEscapeText(test, R"(\uDE00\uD83D)", "\xEF\xBF\xBD\xEF\xBF\xBD", __LINE__);
    CheckUnEscapeText(test, R"(\uDE00\uDE00)", "\xEF\xBF\xBD\xEF\xBF\xBD", __LINE__);
    CheckUnEscapeText(test, R"(\uD83D\uDE00\uDE00)", "\xF0\x9F\x98\x80\xEF\xBF\xBD", __LINE__);

    // The length passed in is respected: a pair that is cut by `length` is not completed from the bytes beyond it.
    StringStream<char> buffer;
    const char        *str = R"(\uD83D\uDE00)";

    test.IsEqual(JSONUtils::UnEscape(str, SizeT{6}, buffer), SizeT{6}, __LINE__);
    test.IsEqual(buffer, "\xEF\xBF\xBD", __LINE__);
    buffer.Clear();

    // 11 of 12: what follows the high surrogate is a truncated escape, which is an error.
    test.IsEqual(JSONUtils::UnEscape(str, SizeT{11}, buffer), SizeT{0}, __LINE__);
    buffer.Clear();

    // The whole pair.
    test.IsEqual(JSONUtils::UnEscape(str, SizeT{12}, buffer), SizeT{12}, __LINE__);
    test.IsEqual(buffer, "\xF0\x9F\x98\x80", __LINE__);
}

// Malformed escapes are errors (0), never silently decoded.
static void TestUnEscapeMalformed(QTest &test) {
    StringStream<char> buffer;
    const char        *str;

    str = R"(a\uZZZZb)"; // not hexadecimal
    test.IsEqual(JSONUtils::UnEscape(str, StringUtils::Count(str), buffer), SizeT{0}, __LINE__);
    buffer.Clear();

    str = R"(a\u12G4b)";
    test.IsEqual(JSONUtils::UnEscape(str, StringUtils::Count(str), buffer), SizeT{0}, __LINE__);
    buffer.Clear();

    str = R"(a\u+123b)";
    test.IsEqual(JSONUtils::UnEscape(str, StringUtils::Count(str), buffer), SizeT{0}, __LINE__);
    buffer.Clear();

    str = R"(a\u12)"; // truncated
    test.IsEqual(JSONUtils::UnEscape(str, StringUtils::Count(str), buffer), SizeT{0}, __LINE__);
    buffer.Clear();

    str = R"(a\u)";
    test.IsEqual(JSONUtils::UnEscape(str, StringUtils::Count(str), buffer), SizeT{0}, __LINE__);
    buffer.Clear();

    // A backslash that ends the content has nothing to escape.
    str = "abc\\";
    test.IsEqual(JSONUtils::UnEscape(str, SizeT{4}, buffer), SizeT{0}, __LINE__);
    buffer.Clear();

    // A high surrogate followed by a malformed escape: the malformed escape is the error, not the surrogate.
    str = R"(\uD83D\uZZZZ)";
    test.IsEqual(JSONUtils::UnEscape(str, StringUtils::Count(str), buffer), SizeT{0}, __LINE__);
    buffer.Clear();

    // The NUL character can only come from \u0000.
    str = R"(a\u0000b)";
    test.IsEqual(JSONUtils::UnEscape(str, StringUtils::Count(str), buffer), StringUtils::Count(str), __LINE__);
    test.IsEqual(buffer.Length(), SizeT{3}, __LINE__);
    test.IsTrue(buffer.First()[1] == '\0', __LINE__);
}

static int RunJSONUtilsTests() {
    QTest test{"JSONUtils.hpp", __FILE__};

    test.PrintGroupName();

    test.Test("Escape Test", TestEscapeJSON);
    test.Test("UnEscape Test 1", TestUnEscapeJSON1);
    test.Test("UnEscape Test 2", TestUnEscapeJSON2);

    test.Test("UnEscape Surrogate Pairs Test", TestUnEscapeSurrogatePairs);
    test.Test("UnEscape Unpaired Surrogates Test", TestUnEscapeUnpairedSurrogates);
    test.Test("UnEscape Malformed Test", TestUnEscapeMalformed);

    return test.EndTests();
}

} // namespace Test
} // namespace Qentem

#endif
