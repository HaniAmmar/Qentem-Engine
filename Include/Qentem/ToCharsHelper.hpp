/**
 * @file ToCharsHelper.hpp
 * @brief Type-safe and Unicode-aware streaming utility for converting values to character streams.
 *
 * This header defines the `ToCharsHelper` utility, a compile-time dispatch system for writing values
 * of arbitrary types into Qentem-compatible character streams. It handles numeric types, strings,
 * pointers, and Unicode characters (including `char16_t`, `char32_t`, and `wchar_t`) with proper UTF conversion.
 *
 * Used internally by `QTest`, `Console`, and various Qentem modules to render formatted output
 * in a lightweight, header-only, STL-free environment.
 *
 * The system uses type decay and static dispatch to eliminate ambiguity and avoid overload pitfalls
 * across pointer and value categories. Supports safe fallback for unknown types via iteration-based rendering.
 *
 * @copyright Copyright (c) 2026 Hani Ammar
 * @license MIT
 */

#ifndef QENTEM_TO_CHARS_HELPER_H
#define QENTEM_TO_CHARS_HELPER_H

#include "Qentem/Digit.hpp"
#include "Qentem/QTraits.hpp"
#include "Qentem/Unicode.hpp"
#include "Qentem/StringUtils.hpp"

namespace Qentem {

struct ToCharsHelper {
    ToCharsHelper() noexcept  = default;
    ~ToCharsHelper() noexcept = default;

    template <typename Stream_T, typename Value_T>
    struct Writer;

    template <typename Char_T, typename = void>
    struct IsCharRange {
        static constexpr bool Value = false;
    };

    void SetFloatFormat(SizeT32 precision, Digit::RealFormatType type = Digit::RealFormatType::SemiFixed) noexcept {
        number_format_ = Digit::RealFormatInfo{precision, type};
    }

    void ResetFloatFormat() noexcept {
        number_format_ = Digit::RealFormatInfo{2U, Digit::RealFormatType::SemiFixed};
    }

    template <typename Stream_T, typename... Values_T>
    void Write(Stream_T &stream, const Values_T &...values) {
        (Writer<Stream_T, typename QTraits::Decay<Values_T>::Type>::Write(stream, number_format_, values), ...);
    }

    template <typename Stream_T, typename Value_T>
    struct Writer {
        static void Write(Stream_T &stream, const Digit::RealFormatInfo &, const Value_T &value) {
            using Char_T = typename QTraits::Decay<decltype(value.begin())>::Type;

            if constexpr (IsCharRange<Char_T>::Value) {
                Unicode::ToUTF<char>(stream, value.begin(), value.end());
            } else {
                stream << value;
            }
        }

        static void Write(Stream_T &stream, const Digit::RealFormatInfo &format, const Value_T *value) {
            Writer<Stream_T, void>::Write(stream, format, value);
        }
    };

    template <typename Stream_T>
    struct Writer<Stream_T, NullType> {
        static void Write(Stream_T &stream, const Digit::RealFormatInfo &, NullType) {
            stream.Write("null", SizeT{4});
        }
    };

    template <typename Stream_T>
    struct Writer<Stream_T, bool> {
        static void Write(Stream_T &stream, const Digit::RealFormatInfo &, bool b) {
            b ? stream.Write("true", SizeT{4}) : stream.Write("false", SizeT{5});
        }

        static void Write(Stream_T &stream, const Digit::RealFormatInfo &format, const bool *b) {
            Writer<Stream_T, void>::Write(stream, format, b);
        }
    };

    template <typename Stream_T>
    struct Writer<Stream_T, char> {
        static void Write(Stream_T &stream, const Digit::RealFormatInfo &, char ch) {
            stream.Write(ch);
        }

        static void Write(Stream_T &stream, const Digit::RealFormatInfo &, const char *str) {
            stream.Write(str, StringUtils::Count<char>(str));
        }
    };

    template <typename Stream_T>
    struct Writer<Stream_T, signed char> {
        static void Write(Stream_T &stream, const Digit::RealFormatInfo &, signed char ch) {
            stream.Write(ch);
        }

        static void Write(Stream_T &stream, const Digit::RealFormatInfo &, const signed char *str) {
            const char *ch_ptr = reinterpret_cast<const char *>(str);
            stream.Write(ch_ptr, StringUtils::Count<char>(ch_ptr));
        }
    };

    template <typename Stream_T>
    struct Writer<Stream_T, unsigned char> {
        static void Write(Stream_T &stream, const Digit::RealFormatInfo &, unsigned char ch) {
            stream.Write(static_cast<char>(ch));
        }

        static void Write(Stream_T &stream, const Digit::RealFormatInfo &, const unsigned char *str) {
            const char *ch_ptr = reinterpret_cast<const char *>(str);
            stream.Write(ch_ptr, StringUtils::Count<char>(ch_ptr));
        }
    };

    template <typename Stream_T>
    struct Writer<Stream_T, char16_t> {
        static void Write(Stream_T &stream, const Digit::RealFormatInfo &, char16_t ch) {
            SizeT32 unicode = static_cast<SizeT32>(ch);

            if (Unicode::IsHighSurrogate(unicode)) {
                stream.Write(static_cast<char>(unicode));
                stream.Write(static_cast<char>(unicode >> 8U));
                return;
            }

            if (Unicode::IsLowSurrogate(unicode) && stream.Length() >= SizeT{2}) {
                char *last = stream.Last();

                SizeT32 last_unicode = static_cast<SizeT32>(static_cast<SizeT8>(*last)) << 8U;
                last_unicode |= static_cast<SizeT32>(static_cast<SizeT8>(*(--last)));

                if (Unicode::IsHighSurrogate(last_unicode)) {
                    stream.SetLength(stream.Length() - SizeT{2});
                    unicode = Unicode::CombineSurrogates(last_unicode, unicode);
                }
            }

            Unicode::ToUTF<char>(stream, unicode);
        }

        static void Write(Stream_T &stream, const Digit::RealFormatInfo &, const char16_t *str) {
            Unicode::ToUTF<char>(stream, str, (str + StringUtils::Count(str)));
        }
    };

    template <typename Stream_T>
    struct Writer<Stream_T, char32_t> {
        static void Write(Stream_T &stream, const Digit::RealFormatInfo &, char32_t ch) {
            Unicode::ToUTF<char>(stream, ch);
        }

        static void Write(Stream_T &stream, const Digit::RealFormatInfo &, const char32_t *str) {
            Unicode::ToUTF<char>(stream, str, (str + StringUtils::Count(str)));
        }
    };

    template <typename Stream_T>
    struct Writer<Stream_T, wchar_t> {
        static void Write(Stream_T &stream, const Digit::RealFormatInfo &, wchar_t ch) {
            Unicode::ToUTF<char>(stream, static_cast<SizeT32>(ch));
        }

        static void Write(Stream_T &stream, const Digit::RealFormatInfo &, const wchar_t *str) {
            Unicode::ToUTF<char>(stream, str, (str + StringUtils::Count(str)));
        }
    };

    template <typename Stream_T>
    struct Writer<Stream_T, void> {
        static void Write(Stream_T &stream, const Digit::RealFormatInfo &, const void *ptr) {
            static constexpr SizeT32 TOTAL_LENGTH{sizeof(void *) * 2U};
            stream.Write("0x", SizeT{2});
            Digit::NumberToHex(stream.Buffer(SizeT{TOTAL_LENGTH}), reinterpret_cast<SystemLong>(ptr));
        }
    };

    template <typename Stream_T>
    struct Writer<Stream_T, short> {
        static void Write(Stream_T &stream, const Digit::RealFormatInfo &, short number) {
            Digit::NumberToString(stream, number);
        }

        static void Write(Stream_T &stream, const Digit::RealFormatInfo &format, const short int *number) {
            Writer<Stream_T, void>::Write(stream, format, number);
        }
    };

    template <typename Stream_T>
    struct Writer<Stream_T, unsigned short> {
        static void Write(Stream_T &stream, const Digit::RealFormatInfo &, unsigned short number) {
            Digit::NumberToString(stream, number);
        }

        static void Write(Stream_T &stream, const Digit::RealFormatInfo &format, const unsigned short *number) {
            Writer<Stream_T, void>::Write(stream, format, number);
        }
    };

    template <typename Stream_T>
    struct Writer<Stream_T, int> {
        static void Write(Stream_T &stream, const Digit::RealFormatInfo &, int number) {
            Digit::NumberToString(stream, number);
        }

        static void Write(Stream_T &stream, const Digit::RealFormatInfo &format, const int *number) {
            Writer<Stream_T, void>::Write(stream, format, number);
        }
    };

    template <typename Stream_T>
    struct Writer<Stream_T, unsigned int> {
        static void Write(Stream_T &stream, const Digit::RealFormatInfo &, unsigned int number) {
            Digit::NumberToString(stream, number);
        }

        static void Write(Stream_T &stream, const Digit::RealFormatInfo &format, const unsigned int *number) {
            Writer<Stream_T, void>::Write(stream, format, number);
        }
    };

    template <typename Stream_T>
    struct Writer<Stream_T, long> {
        static void Write(Stream_T &stream, const Digit::RealFormatInfo &, long number) {
            Digit::NumberToString(stream, number);
        }

        static void Write(Stream_T &stream, const Digit::RealFormatInfo &format, const long *number) {
            Writer<Stream_T, void>::Write(stream, format, number);
        }
    };

    template <typename Stream_T>
    struct Writer<Stream_T, unsigned long> {
        static void Write(Stream_T &stream, const Digit::RealFormatInfo &, unsigned long number) {
            Digit::NumberToString(stream, number);
        }

        static void Write(Stream_T &stream, const Digit::RealFormatInfo &format, const unsigned long *number) {
            Writer<Stream_T, void>::Write(stream, format, number);
        }
    };

    template <typename Stream_T>
    struct Writer<Stream_T, long long> {
        static void Write(Stream_T &stream, const Digit::RealFormatInfo &, long long number) {
            Digit::NumberToString(stream, number);
        }

        static void Write(Stream_T &stream, const Digit::RealFormatInfo &format, const long long *number) {
            Writer<Stream_T, void>::Write(stream, format, number);
        }
    };

    template <typename Stream_T>
    struct Writer<Stream_T, unsigned long long> {
        static void Write(Stream_T &stream, const Digit::RealFormatInfo &, unsigned long long number) {
            Digit::NumberToString(stream, number);
        }

        static void Write(Stream_T &stream, const Digit::RealFormatInfo &format, const unsigned long long *number) {
            Writer<Stream_T, void>::Write(stream, format, number);
        }
    };

    template <typename Stream_T>
    struct Writer<Stream_T, float> {
        static void Write(Stream_T &stream, const Digit::RealFormatInfo &format, float number) {
            Digit::NumberToString(stream, number, format);
        }

        static void Write(Stream_T &stream, const Digit::RealFormatInfo &format, const float *number) {
            Writer<Stream_T, void>::Write(stream, format, number);
        }
    };

    template <typename Stream_T>
    struct Writer<Stream_T, double> {
        static void Write(Stream_T &stream, const Digit::RealFormatInfo &format, double number) {
            Digit::NumberToString(stream, number, format);
        }

        static void Write(Stream_T &stream, const Digit::RealFormatInfo &format, const double *number) {
            Writer<Stream_T, void>::Write(stream, format, number);
        }
    };

    template <typename Dummy_T>
    struct IsCharRange<char, Dummy_T> {
        static constexpr bool Value = true;
    };

    template <typename Dummy_T>
    struct IsCharRange<unsigned char, Dummy_T> {
        static constexpr bool Value = true;
    };

    template <typename Dummy_T>
    struct IsCharRange<signed char, Dummy_T> {
        static constexpr bool Value = true;
    };

    template <typename Dummy_T>
    struct IsCharRange<char16_t, Dummy_T> {
        static constexpr bool Value = true;
    };

    template <typename Dummy_T>
    struct IsCharRange<char32_t, Dummy_T> {
        static constexpr bool Value = true;
    };

    template <typename Dummy_T>
    struct IsCharRange<wchar_t, Dummy_T> {
        static constexpr bool Value = true;
    };

    Digit::RealFormatInfo number_format_{2U, Digit::RealFormatType::SemiFixed};
};

} // namespace Qentem

#endif
