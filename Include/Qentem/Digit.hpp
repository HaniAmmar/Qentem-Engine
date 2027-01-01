/**
 * @file Digit.hpp
 * @brief Declares fundamental digit and character classification utilities for Qentem Engine.
 *
 * This header provides essential functions and constants for identifying,
 * classifying, and working with digit characters and numeric values.
 * Digit.hpp serves as a foundational component for parsing and validating
 * numeric input throughout the Qentem Engine library.
 *
 * @copyright Copyright (c) 2026 Hani Ammar
 * @license MIT
 */

#ifndef QENTEM_DIGIT_H
#define QENTEM_DIGIT_H

#include "Qentem/QNumber.hpp"
#include "Qentem/BigInt.hpp"
#include "Qentem/DigitUtils.hpp"
#include "Qentem/StringUtils.hpp"

namespace Qentem {

struct Digit {
    // Default: Same as std::defaultfloat.
    // Fixed: Same as std::fixed.
    // SemiFixed: Same as std::fixed, but does not append unnecessary trailing fractional zeros.
    // Scientific: Not implemented.
    enum struct RealFormatType : SizeT8 { Default = 0, Fixed = 1, SemiFixed = 2, Scientific = 3 };

    struct RealFormatInfo {
        constexpr RealFormatInfo() noexcept : Precision{6U} {
        }

        constexpr RealFormatInfo(SizeT32 precision) noexcept : Precision{precision} {
        }

        constexpr RealFormatInfo(RealFormatType type) noexcept : Precision{6U}, Type{type} {
        }

        constexpr RealFormatInfo(SizeT32 precision, RealFormatType type) noexcept : Precision{precision}, Type{type} {
        }

        RealFormatInfo &operator=(SizeT32 precision) noexcept {
            Precision = precision;
            return *this;
        }

        RealFormatInfo &operator=(RealFormatType type) noexcept {
            Type = type;
            return *this;
        }

        SizeT32        Precision;
        RealFormatType Type{RealFormatType::Default};
    };
    /////////////////////////////////////////////////////////////////
    template <bool Reverse_V_T = false, typename Stream_T, typename Number_T>
    QENTEM_INLINE static void NumberToString(Stream_T &stream, Number_T number,
                                             const RealFormatInfo &format_info = RealFormatInfo{}) {
        constexpr SizeT32 n_size = sizeof(Number_T);
        using Char_T             = typename Stream_T::CharType;
        using QNumberType_T      = typename QNumberAutoTypeT<Number_T, n_size>::QNumberType_T;

        QNumberType_T qn{number};

        if constexpr (IsFloat<Number_T>()) {
            realToString<Number_T>(stream, QNumberType_T{number}.Natural, format_info);
        } else {
            constexpr SizeT32 max_number_of_digits = (((n_size * 8U * 30103U) / 100000) + 1U);
            Char_T            storage[max_number_of_digits];

            if constexpr (!IsUnsigned<Number_T>()) {
                if (number < 0) {
                    qn.Natural = static_cast<decltype(qn.Natural)>(QNumberType_T{0}.Natural - qn.Natural);
                    stream.Write(DigitUtils::DigitChar::Negative);
                }
            }

            if constexpr (Reverse_V_T) {
                stream.Write(&(storage[0]), IntToString<true>(&(storage[0]), qn.Natural));
            } else {
                const SizeT length = IntToString(&(storage[max_number_of_digits]), qn.Natural);
                stream.Write(&(storage[max_number_of_digits - length]), length);
            }
        }
    }

    /////////////////////////////////////////
    template <bool Reverse_V_T = false, typename Char_T, typename Number_T>
    static SizeT IntToString(Char_T *storage, Number_T number) noexcept {
        const Char_T *str = storage;

        if constexpr (sizeof(Number_T) <= sizeof(SystemLong)) {
            if constexpr (!Reverse_V_T) {
                while (number >= Number_T{10}) {
                    SizeT32 index = static_cast<SizeT32>(number % Number_T{100});
                    number /= Number_T{100};
                    index *= 2U;

                    --storage;
                    *storage = Char_T(DigitUtils::DigitTable1[index + 1U]);
                    --storage;
                    *storage = Char_T(DigitUtils::DigitTable1[index]);
                }

                if ((number != 0) || (str == storage)) {
                    --storage;
                    *storage = Char_T(DigitUtils::DigitTable2[number]);
                }

                return SizeT(str - storage);
            } else {
                while (number >= Number_T{10}) {
                    SizeT32 index = static_cast<SizeT32>(number % Number_T{100});
                    number /= Number_T{100};
                    index *= 2U;

                    *storage = Char_T(DigitUtils::DigitTable1[index + 1U]);
                    ++storage;
                    *storage = Char_T(DigitUtils::DigitTable1[index]);
                    ++storage;
                }

                if ((number != 0) || (str == storage)) {
                    *storage = Char_T(DigitUtils::DigitTable2[number]);
                    ++storage;
                }

                return SizeT(storage - str);
            }
        } else {
            BigInt<SystemLong, (sizeof(Number_T) * 8U)> b_int{number};

            if constexpr (!Reverse_V_T) {
                while (b_int >= Number_T{10}) {
                    SizeT32 index = static_cast<SizeT32>(b_int.Divide(100U));
                    index *= 2U;

                    --storage;
                    *storage = Char_T(DigitUtils::DigitTable1[index + 1U]);
                    --storage;
                    *storage = Char_T(DigitUtils::DigitTable1[index]);
                }

                if ((b_int != 0) || (str == storage)) {
                    --storage;
                    *storage = Char_T(DigitUtils::DigitTable2[SizeT32(b_int)]);
                }

                return SizeT(str - storage);
            } else {
                while (b_int >= Number_T{10}) {
                    SizeT32 index = static_cast<SizeT32>(b_int.Divide(100U));
                    index *= 2U;

                    *storage = Char_T(DigitUtils::DigitTable1[index + 1U]);
                    ++storage;
                    *storage = Char_T(DigitUtils::DigitTable1[index]);
                    ++storage;
                }

                if ((b_int != 0) || (str == storage)) {
                    *storage = Char_T(DigitUtils::DigitTable2[SizeT32(b_int)]);
                    ++storage;
                }

                return SizeT(storage - str);
            }
        }
    }

    // MAX: 20 for unsigned long long, 10 for unsigned int, 5 for unsigned short
    /**
     *    char        buffer[20];
     *    const char *out_str;
     *    SizeT32     out_length;
     *
     *    Digit::IntToString(buffer, out_str, out_length, number);
     */
    template <typename Number_T, SizeT32 MAX = 20>
    QENTEM_INLINE static void IntToString(char (&buffer)[MAX], const char *&out, SizeT32 &out_length,
                                          Number_T number) noexcept {
        out_length = IntToString(&(buffer[MAX]), number);
        out        = &(buffer[MAX - out_length]);
    }
    /////////////////////////////////////////////////////////////////
    template <typename Number_T, typename Char_T, typename SizeT_Type>
    static Number_T HexStringToNumber(const Char_T *value, SizeT_Type &offset, const SizeT_Type end_offset) noexcept {
        Number_T number{0};

        while (offset < end_offset) {
            const Char_T digit = value[offset];

            if ((digit >= DigitUtils::DigitChar::Zero) && (digit <= DigitUtils::DigitChar::Nine)) {
                // 0-9
                ++offset;
                number <<= 4U;
                number |= Number_T(digit - DigitUtils::DigitChar::Zero);
                continue;
            }

            if ((digit >= DigitUtils::DigitChar::UA) && (digit <= DigitUtils::DigitChar::UF)) {
                // A-F
                ++offset;
                number <<= 4U;
                number |= Number_T(digit - DigitUtils::DigitChar::Seven);
                continue;
            }

            if ((digit >= DigitUtils::DigitChar::A) && (digit <= DigitUtils::DigitChar::F)) {
                // a-f
                ++offset;
                number <<= 4U;
                number |= Number_T(digit - DigitUtils::DigitChar::UW);
                continue;
            }

            break;
        }

        return number;
    }

    /**
     * @brief Converts an integer to its minimal-width hexadecimal representation.
     *
     * Writes the hexadecimal digits into the end of the destination buffer,
     * omitting leading zeros. The output is right-aligned within the buffer.
     *
     * @tparam Lowercase If true, uses lowercase hexadecimal digits (a-f).
     *                   Otherwise, uses uppercase hexadecimal digits (A-F).
     * @tparam Number_T  Unsigned integer type to convert.
     *
     * @param[out] buffer Destination buffer. Must have a capacity of at least
     *                    sizeof(Number_T) * 2 characters.
     * @param[in] number  Integer value to convert.
     *
     * @return Number of hexadecimal characters written.
     *
     * @note The first output character is located at
     *       buffer + (sizeof(Number_T) * 2 - return_value).
     * @note Does not append a null terminator.
     *
     * @note If number is zero, writes nothing and returns 0.
     */
    template <bool Lowercase = false, typename Number_T>
    static SizeT32 NumberToHexMinimal(char *buffer, Number_T number) {
        static constexpr const char *table  = (Lowercase ? DigitUtils::HexTableL : DigitUtils::HexTableU);
        static constexpr SizeT32     length = (sizeof(Number_T) * 2U);

        SizeT32 index{length};

        while (number != 0) {
            --index;
            buffer[index] = table[static_cast<SizeT32>(number & Number_T{0x0F})];
            number >>= 4U;

            if (number != 0) {
                --index;
                buffer[index] = table[static_cast<SizeT32>((number & Number_T{0x0F}))];
                number >>= 4U;

                continue;
            }

            break;
        }

        return (length - index);
    }

    /**
     * @brief Converts an integer to its fixed-width hexadecimal representation.
     *
     * Writes exactly two hexadecimal characters for each byte of the input
     * integer, including leading zeros. The output is right-aligned during
     * conversion.
     *
     * @tparam Lowercase If true, uses lowercase hexadecimal digits (a-f).
     *                   Otherwise, uses uppercase hexadecimal digits (A-F).
     * @tparam Number_T  Unsigned integer type to convert.
     *
     * @param[out] buffer Destination buffer. Must have a capacity of at least
     *                    sizeof(Number_T) * 2 characters.
     * @param[in] number  Integer value to convert.
     *
     * @note Always writes exactly sizeof(Number_T) * 2 characters.
     * @note Does not append a null terminator.
     */
    template <bool Lowercase = false, typename Number_T>
    static void NumberToHex(char *buffer, Number_T number) {
        static constexpr const char *table  = (Lowercase ? DigitUtils::HexTableL : DigitUtils::HexTableU);
        static constexpr SizeT32     length = (sizeof(Number_T) * 2U);

        SizeT32 index{length};

        while (true) {
            --index;
            buffer[index] = table[static_cast<SizeT32>(number & Number_T{0x0F})];
            number >>= 4U;

            --index;
            buffer[index] = table[static_cast<SizeT32>((number & Number_T{0x0F}))];

            if (index == 0) {
                break;
            }

            number >>= 4U;
        }
    }

    /**
     * @brief Converts a byte sequence to its hexadecimal representation.
     *
     * Converts each input byte into two hexadecimal characters, writing the
     * high nibble first and the low nibble second. The input byte order is
     * preserved.
     *
     * @tparam Lowercase If true, uses lowercase hexadecimal digits (a-f).
     *                   Otherwise, uses uppercase hexadecimal digits (A-F).
     *
     * @param[out] buffer Destination buffer. Must have a capacity of at least
     *                    length * 2 characters.
     * @param[in] byte    Pointer to the first input byte.
     * @param[in] length  Number of input bytes to convert.
     *
     * @note Always writes exactly length * 2 characters.
     * @note Does not append a null terminator.
     * @note A zero-length input produces no output.
     */
    template <bool Lowercase = false, typename Number_T = SizeT>
    static void ToHex(char *buffer, const SizeT8 *byte, Number_T length) {
        static constexpr const char *table = (Lowercase ? DigitUtils::HexTableL : DigitUtils::HexTableU);

        while (length > 0) {
            SizeT8 c = *byte;

            *buffer = table[static_cast<SizeT32>(c >> 4U)];
            ++buffer;

            *buffer = table[static_cast<SizeT32>(c & SizeT8{0x0F})];
            ++buffer;

            --length;
            ++byte;
        }
    }

    template <typename Number_T, typename Char_T>
    QENTEM_INLINE static Number_T HexStringToNumber(const Char_T *value, const SizeT length) noexcept {
        SizeT offset{0};
        return HexStringToNumber<Number_T>(value, offset, length);
    }

    /////////////////////////////////////////////////////////////////

    /**
     * @brief Writes the binary representation of a number to a stream.
     *
     * This function prints the bits of @p value from most-significant bit (MSB)
     * to least-significant bit (LSB), independent of machine endianness.
     *
     * The output is formatted into groups of bits (columns) separated by spaces,
     * and wrapped into rows separated by newlines.
     *
     * Internally, the value is converted to its unsigned QNumber representation
     * to ensure well-defined shifting and masking behavior for all integer types,
     * including signed types.
     *
     * @tparam Stream_T  Output stream type. Must provide:
     *                   - CharType
     *                   - Write(CharType)
     * @tparam Number_T  Integer type to be printed.
     *
     * @param stream               Destination stream.
     * @param value                Number whose binary form will be written.
     * @param max_bits_per_column  Number of bits per column (group). Default is 8.
     * @param max_bits_per_row     Number of bits per row before inserting a newline.
     *                             Default is 32.
     */
    template <typename Stream_T, typename Number_T>
    static void NumberToBinary(Stream_T &stream, Number_T value, const SizeT32 max_bits_per_column = 8U,
                               const SizeT32 max_bits_per_row = 32U) {
        using Char_T        = typename Stream_T::CharType;
        using QNumberType_T = typename QNumberAutoTypeT<Number_T, sizeof(Number_T)>::QNumberType_T;

        static constexpr SizeT32  TOTAL_BITS{sizeof(Number_T) * 8U};
        static constexpr SizeT32  TOTAL_BITS_M1{TOTAL_BITS - 1U};
        static constexpr Number_T High{Number_T{1} << TOTAL_BITS_M1};

        QNumberType_T qn{value};
        SizeT32       column{0};
        SizeT32       row{0};

        SizeT32 index{0};

        do {
            if (row == max_bits_per_row) {
                stream.Write(Char_T{'\n'});
                row    = 0;
                column = 0;
            } else if (column == max_bits_per_column) {
                stream.Write(Char_T{' '});
                column = 0;
            }

            stream.Write(Char_T(((qn.Natural & High) >> TOTAL_BITS_M1) + DigitUtils::DigitChar::Zero));
            qn.Natural <<= 1U;

            ++column;
            ++row;

            ++index;
        } while (index < TOTAL_BITS);
    }

    /**
     * @brief Writes the binary representation of a character string to a stream.
     *
     * This function converts each character in the input string into its binary
     * form and writes the result to @p stream, starting from the most-significant
     * bit (MSB) to the least-significant bit (LSB) of each character.
     *
     * The binary output is formatted into columns and rows:
     * - Columns group bits (e.g. 8 bits per character).
     * - Rows wrap after a specified number of bits.
     *
     * Internally, each character is converted to its unsigned QNumber
     * representation to ensure well-defined shifting and masking behavior,
     * even when CharType is a signed type.
     *
     * @tparam Stream_T  Output stream type. Must provide:
     *                   - CharType
     *                   - Write(CharType)
     *
     * @param stream               Destination stream.
     * @param content              Pointer to the character sequence to convert.
     * @param length               Number of characters to process.
     * @param max_bits_per_column  Number of bits per column (group). Default is 8.
     * @param max_bits_per_row     Number of bits per row before inserting a newline.
     *                             Default is 32.
     */
    template <typename Stream_T>
    static void StringToBinary(Stream_T &stream, const typename Stream_T::CharType *content, SizeT length,
                               const SizeT32 max_bits_per_column = 8U, const SizeT32 max_bits_per_row = 32U) {
        using Char_T        = typename Stream_T::CharType;
        using QNumberType_T = typename QNumberAutoTypeT<Char_T, sizeof(Char_T)>::QNumberType_T;
        QNumberType_T qn;

        using Natural_T = decltype(qn.Natural);

        static constexpr SizeT32   TOTAL_BITS{sizeof(Char_T) * 8U};
        static constexpr SizeT32   TOTAL_BITS_M1{TOTAL_BITS - 1U};
        static constexpr Natural_T High{Natural_T{1} << TOTAL_BITS_M1};

        SizeT32 column{0};
        SizeT32 row{0};
        SizeT32 offset{0};

        while (offset < length) {
            qn = content[offset];
            SizeT32 index{0};

            do {
                if (row == max_bits_per_row) {
                    stream.Write(Char_T{'\n'});
                    row    = 0;
                    column = 0;
                } else if (column == max_bits_per_column) {
                    stream.Write(Char_T{' '});
                    column = 0;
                }

                stream.Write(Char_T(((qn.Natural & High) >> TOTAL_BITS_M1) + DigitUtils::DigitChar::Zero));
                qn.Natural <<= 1U;

                ++column;
                ++row;

                ++index;
            } while (index < TOTAL_BITS);

            ++offset;
        }
    }

    /////////////////////////////////////////////////////////////////

    template <typename Number_T, typename Char_T>
    static void FastStringToNumber(Number_T &number, const Char_T *content, SizeT length) noexcept {
        SizeT offset = 0;
        number       = 0;

        if (offset < length) {
            number += Number_T(content[offset]);
            number -= Number_T{DigitUtils::DigitChar::Zero};
            ++offset;

            while (offset < length) {
                number *= Number_T{10};
                number += Number_T(content[offset]);
                number -= Number_T{DigitUtils::DigitChar::Zero};
                ++offset;
            }
        }
    }

    template <typename QNumber_T, typename Char_T> // QNumber64, QNumber32 and QNumber16
    QENTEM_INLINE static QNumberType StringToNumber(QNumber_T &number, const Char_T *content, SizeT &offset,
                                                    SizeT end_offset) noexcept {
        return stringToNumber(number, content, offset, end_offset);
    }

    template <typename QNumber_T, typename Char_T>
    QENTEM_INLINE static QNumberType StringToNumber(QNumber_T &number, const Char_T *content, SizeT length) noexcept {
        SizeT offset{0};
        return stringToNumber(number, content, offset, length);
    }

    /**
     * @brief Formats a timestamp into a decimal string with sub-second precision.
     *
     * Converts a `(seconds, nanoseconds)` pair into human-readable form:
     *     "<seconds>.<fraction>"
     *
     * The fractional part is generated from the nanoseconds value, respecting
     * the requested precision (up to 9 digits, since nanoseconds are capped
     * at 1e9).
     *
     * Example (precision = 6):
     *     seconds = 12, nanoseconds = 345678900 → "12.345679"
     *
     * Rounding is applied at the cutoff digit, so "…6789" with precision 6
     * becomes "…678900" → rounded to "…679".
     *
     * @tparam Stream_T   Output stream type; must provide `CharType`, `Write()`.
     * @param stream      Target stream to write into.
     * @param seconds     Whole seconds component.
     * @param nanosecond  Nanoseconds component (0 ≤ ns < 1e9).
     * @param precision   Desired fractional digits (default = 6, max = 9).
     */
    template <typename Stream_T>
    static void FormatBenchmarkTime(Stream_T &stream, SizeT64I seconds, SizeT64I nanosecond,
                                    SizeT32 precision = 4) noexcept {
        using Char_T = typename Stream_T::CharType;
        constexpr SizeT32 max_nanosecond{9};       // maximum nanosecond digits
        Char_T            storage[max_nanosecond]; // temporary digit buffer

        // Ensure nanoseconds is within valid range
        if (nanosecond < SizeT64I{1000000000}) {
            // Convert nanoseconds to string (stored in reverse buffer layout).
            SizeT length = IntToString(&(storage[max_nanosecond]), nanosecond);
            SizeT start  = (max_nanosecond - length);

            // Handle precision trimming and rounding
            if (precision < max_nanosecond) {
                if (start > precision) {
                    // Entire fractional part is below requested precision
                    start  = static_cast<SizeT>(precision);
                    length = 0;
                } else {
                    const SizeT og_length = length;
                    length                = static_cast<SizeT>(precision - start);

                    if (og_length > SizeT{1}) {
                        // Look at digit immediately after cutoff to decide rounding
                        SizeT index = static_cast<SizeT>(precision);

                        Char_T       *number = (storage + index);
                        const Char_T *first  = (storage + start);

                        // Standard rounding: if digit > 5, increment the previous
                        if (*number > DigitUtils::DigitChar::Five) {
                            --number;

                            // Carry propagation: 999... rolls over
                            while ((number >= first) && (*number == DigitUtils::DigitChar::Nine)) {
                                --number;
                                --length;
                            }

                            if (number < storage) {
                                // All digits rolled over → increment seconds
                                ++seconds;
                                start  = static_cast<SizeT>(precision);
                                length = 0;
                            } else if (number < first) {
                                // Rounded into a new leading digit (e.g. .999 → .1000)
                                *number = DigitUtils::DigitChar::One;
                                length  = SizeT{1};
                                --start;
                            } else {
                                // Normal carry increment
                                ++(*number);
                            }
                        }
                    }
                }
            }

            // Emit seconds part
            NumberToString(stream, seconds);
            stream.Write(DigitUtils::DigitChar::Dot);

            // Emit fractional part, padded with leading zeros
            InsertZeros(stream, start);
            stream.Write(&(storage[start]), length);

            // Pad with trailing zeros if requested precision not yet reached
            const SizeT total = (start + length);
            if (total < precision) {
                InsertZeros(stream, (precision - total));
            }
        }
    }

    template <typename Stream_T>
    QENTEM_INLINE static void InsertZeros(Stream_T &stream, const SizeT length) {
        using Char_T = typename Stream_T::CharType;

        stream.Write(DigitUtils::DigitString<Char_T, sizeof(Char_T)>::Zeros, length);
    }

    template <typename Stream_T, typename BigInt_T>
    static void BigIntToString(Stream_T &stream, BigInt_T &b_int) {
        using DigitConst = DigitUtils::DigitConst<BigInt_T::ByteWidth()>;

        while (b_int.IsMultiLimb()) {
            const SizeT length = stream.Length();
            NumberToString<true>(stream, b_int.Divide(DigitConst::MaxPowerOfTenValue));

            // dividing '1000000000000000000' by '1000000000' yield zeros remainder
            InsertZeros(stream, (DigitConst::MaxPowerOfTen - (stream.Length() - length)));
        }

        if (b_int.IsNotZero()) {
            NumberToString<true>(stream, b_int.Number());
        }
    }

  private:
    template <typename QNumber_T, typename Char_T>
    static QNumberType stringToNumber(QNumber_T &number, const Char_T *content, SizeT &offset,
                                      SizeT end_offset) noexcept {
        using Number_T       = decltype(number.Natural);
        using DigitConst     = DigitUtils::DigitConst<sizeof(Number_T)>;
        using RealNumberInfo = DigitUtils::RealNumberInfo<decltype(number.Real), sizeof(Number_T)>;

        constexpr SizeT max_length = DigitConst::MaxPowerOfTen;
        number.Natural             = 0;

        if (offset < end_offset) {
            SizeT  dot_offset   = 0;
            SizeT  exp_offset   = 0;
            SizeT  start_offset = 0;
            SizeT  tmp_offset;
            Char_T digit         = content[offset];
            bool   is_negative   = false;
            bool   is_real       = false;
            bool   has_dot       = false;
            bool   fraction_only = false;
            ///////////////////////////////////////////////////////////
            if (digit == DigitUtils::DigitChar::Negative) {
                ++offset;
                is_negative = true;
            } else if (digit == DigitUtils::DigitChar::Positive) {
                ++offset;
            }

            tmp_offset = offset;
            ///////////////////////////////////////////////////////////
            if (offset < end_offset) {
                digit = content[offset];

                if ((digit > DigitUtils::DigitChar::Zero) && (digit <= DigitUtils::DigitChar::Nine)) {
                    // 123456789
                    number.Natural += Number_T(digit);
                    number.Natural -= Number_T{DigitUtils::DigitChar::Zero};
                    tmp_offset   = (((end_offset - offset) < max_length) ? end_offset : (offset + max_length));
                    start_offset = offset;
                    ++offset;
                } else if ((digit == DigitUtils::DigitChar::Zero) || (digit == DigitUtils::DigitChar::Dot)) {
                    if ((digit == DigitUtils::DigitChar::Zero) && (offset + SizeT{1}) < end_offset) {
                        ++offset;
                        digit = content[offset];

                        if ((digit == DigitUtils::DigitChar::X) || (digit == DigitUtils::DigitChar::UX)) {
                            // Hex
                            ++offset;

                            number.Natural = HexStringToNumber<decltype(number.Natural)>(content, offset, end_offset);
                            return QNumberType::Natural;
                        }

                        if ((digit >= DigitUtils::DigitChar::Zero) && (digit <= DigitUtils::DigitChar::Nine)) {
                            // 0000xxxx
                            return QNumberType::NotANumber; // Leading zero.
                        }
                    }

                    if (digit == DigitUtils::DigitChar::Dot) {
                        // 0.xxxxxxxx
                        dot_offset = offset;
                        ++offset;
                        start_offset  = offset;
                        is_real       = true;
                        has_dot       = true;
                        fraction_only = true;

                        while (offset < end_offset) {
                            // 0.000000000x
                            digit = content[offset];

                            if (digit == DigitUtils::DigitChar::Zero) {
                                ++offset;
                                continue;
                            }

                            break;
                        }
                        ///////////////////////////////////////////////////////////
                        if ((start_offset == offset) && (dot_offset == tmp_offset) &&
                            ((digit < DigitUtils::DigitChar::Zero) || (digit > DigitUtils::DigitChar::Nine))) {
                            return QNumberType::NotANumber; // Just a dot.
                        }
                        ///////////////////////////////////////////////////////////
                        start_offset = offset;
                    }

                    tmp_offset = (((end_offset - offset) < max_length) ? end_offset : (offset + max_length));
                } else {
                    return QNumberType::NotANumber;
                }
                ///////////////////////////////////////////////////////////
                SizeT max_end_offset = tmp_offset;
                ///////////////////////////////////////////////////////////
                while (offset < end_offset) {
                    while (offset < max_end_offset) {
                        digit = content[offset];

                        if ((digit >= DigitUtils::DigitChar::Zero) && (digit <= DigitUtils::DigitChar::Nine)) {
                            number.Natural *= Number_T{10};
                            number.Natural += Number_T(digit);
                            number.Natural -= Number_T{DigitUtils::DigitChar::Zero};
                            ++offset;
                            continue;
                        }

                        break;
                    }

                    if (digit == DigitUtils::DigitChar::Dot) {
                        if (!has_dot) {
                            dot_offset = offset;
                            ++offset;
                            is_real = true;
                            has_dot = true;

                            if (max_end_offset < end_offset) {
                                ++max_end_offset; // Ignore dot
                            }

                            if (offset < max_end_offset) {
                                digit = content[offset];

                                if ((digit > DigitUtils::DigitChar::Zero) && (digit <= DigitUtils::DigitChar::Nine)) {
                                    continue;
                                }

                                if ((digit == DigitUtils::DigitChar::Zero) && (offset + 1U) < max_end_offset) {
                                    digit = content[offset + SizeT{1}];

                                    if ((digit >= DigitUtils::DigitChar::Zero) &&
                                        (digit <= DigitUtils::DigitChar::Nine)) {
                                        continue;
                                    }
                                }
                            }

                            // Just zero at the end.
                            break;
                        }

                        return QNumberType::NotANumber; // x.x.x..x
                    }

                    break;
                }
                ///////////////////////////////////////////////////////////
                tmp_offset = offset;
                ///////////////////////////////////////////////////////////
                if (!is_real && (offset < end_offset)) {
                    digit = content[offset];

                    switch (digit) {
                        case DigitUtils::DigitChar::Dot:
                        case DigitUtils::DigitChar::E:
                        case DigitUtils::DigitChar::UE: {
                            is_real = true;
                            break;
                        }

                        default: {
                            if ((digit >= DigitUtils::DigitChar::Zero) && (digit <= DigitUtils::DigitChar::Nine)) {
                                if ((number.Natural > DigitConst::MaxUIntV10) ||
                                    ((number.Natural == DigitConst::MaxUIntV10) &&
                                     (digit > DigitUtils::DigitChar::Five))) {
                                    is_real = true;
                                    break;
                                }

                                number.Natural *= Number_T{10};
                                number.Natural += (Number_T(digit) - Number_T{DigitUtils::DigitChar::Zero});

                                ++offset;
                                ++tmp_offset;

                                if (offset < end_offset) {
                                    digit = content[offset];

                                    switch (digit) {
                                        case DigitUtils::DigitChar::Dot:
                                        case DigitUtils::DigitChar::E:
                                        case DigitUtils::DigitChar::UE: {
                                            is_real = true;
                                            break;
                                        }

                                        default: {
                                            if ((digit >= DigitUtils::DigitChar::Zero) &&
                                                (digit <= DigitUtils::DigitChar::Nine)) {
                                                is_real = true;
                                            }
                                        }
                                    }
                                }
                            }
                        }
                    }
                }
                ///////////////////////////////////////////////////////////
                if (!is_real) {
                    if (!is_negative) {
                        return QNumberType::Natural;
                    }

                    if (number.Natural == 0) {
                        number.Natural |= RealNumberInfo::SignMask;
                        return QNumberType::Real;
                    }

                    if (number.Natural <= (RealNumberInfo::SignMask - 1U)) {
                        number.Integer = -number.Integer;
                        return QNumberType::Integer;
                    }
                }
                ///////////////////////////////////////////////////////////
                if (number.Natural != 0) {
                    const SizeT32 e_p10_power = (static_cast<SizeT32>(tmp_offset - start_offset) -
                                                 static_cast<SizeT32>(!fraction_only && has_dot));

                    const SizeT32 e_n10_power =
                        (fraction_only ? (e_p10_power + (static_cast<SizeT32>(start_offset - dot_offset) - 1U))
                                       : (has_dot ? (static_cast<SizeT32>(offset - dot_offset) - 1U) : 0));

                    SizeT32 exponent        = 0;
                    bool    is_negative_exp = false;
                    bool    dropped_nonzero = false; // A non-zero digit was left out of number.Natural.
                    bool    keep_going      = (offset < end_offset);
                    ///////////////////////////////////////////////////////////
                    // Every significant digit is kept, so the scaling below is exact. A double needs at most 768.
                    constexpr SizeT32 max_extra = ((sizeof(Number_T) == 8U) ? 780U : 108U);
                    SizeT32           extra     = 0; // Digits appended to b_int after number.Natural.

                    BigInt<SystemLong, ((sizeof(Number_T) == 8U) ? 2880U : 576U)> b_int{number.Natural};
                    ///////////////////////////////////////////////////////////
                    tmp_offset   = dot_offset;
                    start_offset = offset;
                    ///////////////////////////////////////////////////////////
                    while (keep_going) {
                        digit = content[offset];

                        if ((digit >= DigitUtils::DigitChar::Zero) && (digit <= DigitUtils::DigitChar::Nine)) {
                            if (extra < max_extra) {
                                b_int *= SystemLong{10};
                                b_int += SystemLong(digit - DigitUtils::DigitChar::Zero);
                                ++extra;
                            } else {
                                dropped_nonzero = (dropped_nonzero || (digit != DigitUtils::DigitChar::Zero));
                            }

                            ++offset;
                            keep_going = (offset < end_offset);
                            continue;
                        }

                        switch (content[offset]) {
                            case DigitUtils::DigitChar::Dot: {
                                if (!has_dot) {
                                    dot_offset = offset;
                                    ++offset;
                                    has_dot    = true;
                                    keep_going = (offset < end_offset);
                                    continue;
                                }

                                return QNumberType::NotANumber;
                            }

                            case DigitUtils::DigitChar::E:
                            case DigitUtils::DigitChar::UE: {
                                exp_offset = offset;
                                ++offset;

                                if (parseExponent(content, exponent, is_negative_exp, offset, end_offset)) {
                                    keep_going = false;
                                    continue;
                                }

                                return QNumberType::NotANumber;
                            }

                            default: {
                                keep_going = false;
                            }
                        }
                    }
                    ///////////////////////////////////////
                    SizeT32 e_extra_p10_power = 0;

                    if (!fraction_only && (start_offset != offset)) {
                        if (!has_dot) {
                            e_extra_p10_power = static_cast<SizeT32>((exp_offset == 0) ? (offset - start_offset)
                                                                                       : (exp_offset - start_offset));
                        } else if (dot_offset != tmp_offset) {
                            e_extra_p10_power = static_cast<SizeT32>(dot_offset - start_offset);
                        }

                        if (!is_negative_exp) {
                            if (e_extra_p10_power > (~SizeT32{0} - exponent)) {
                                return QNumberType::NotANumber;
                            }

                            exponent += e_extra_p10_power;
                        } else if (exponent <= e_extra_p10_power) {
                            exponent        = (e_extra_p10_power - exponent);
                            is_negative_exp = false;
                        } else {
                            exponent -= e_extra_p10_power;
                        }
                    }
                    ///////////////////////////////////////
                    if (is_negative_exp) {
                        if (e_n10_power > (~SizeT32{0} - exponent)) {
                            return QNumberType::NotANumber;
                        }

                        exponent += e_n10_power;
                    } else if (exponent >= e_n10_power) {
                        exponent -= e_n10_power;
                    } else {
                        exponent        = (e_n10_power - exponent);
                        is_negative_exp = true;
                    }

                    if ((is_negative_exp && (exponent > e_p10_power) &&
                         ((exponent - e_p10_power) > RealNumberInfo::MaxNegativeExponent)) ||
                        (!is_negative_exp && ((exponent > RealNumberInfo::MaxExponent) ||
                                              (e_p10_power > (RealNumberInfo::MaxExponent - exponent))))) {
                        return QNumberType::NotANumber;
                    }

                    //////////////////////////////////////////////////////////////
                    // Each appended digit lowers the power of ten by one.
                    SizeT32I power =
                        (is_negative_exp ? -static_cast<SizeT32I>(exponent) : static_cast<SizeT32I>(exponent));
                    power -= static_cast<SizeT32I>(extra);

                    if (power < 0) {
                        powerOfNegativeTen<RealNumberInfo>(number.Natural, static_cast<SizeT32>(-power), b_int,
                                                           dropped_nonzero);
                    } else {
                        powerOfPositiveTen<RealNumberInfo>(number.Natural, static_cast<SizeT32>(power), b_int,
                                                           dropped_nonzero);
                    }
                }
                ///////////////////////////////////////
                if (is_negative) {
                    number.Natural |= RealNumberInfo::SignMask;
                }

                return QNumberType::Real;
            }
        }

        return QNumberType::NotANumber;
    }
    /////////////////////////////////////////
    template <typename RealNumberInfo_T, typename Number_T, typename BigInt_T>
    static void powerOfNegativeTen(Number_T &number, const SizeT32 exponent, BigInt_T &b_int, bool sticky) noexcept {
        using DigitConst = DigitUtils::DigitConst<sizeof(SystemLong)>;

        // Keep the quotient's leading bit at or above the guard-bit position.
        // 2.322 is a conservative upper bound for log2(5).
        constexpr SizeT32 target_top_bit = (RealNumberInfo_T::MantissaSize + 1U);
        const SizeT32     power5_bits    = ((exponent * 2322U + 999U) / 1000U);
        const SizeT32     needed         = (power5_bits + target_top_bit);
        const SizeT32     bits           = b_int.FindLastBit();
        const SizeT32     shift          = ((needed > bits) ? (needed - bits) : 0U);
        SizeT32           times          = exponent;

        b_int <<= shift;

        while (times >= DigitConst::MaxPowerOfFive) {
            sticky |= (b_int.Divide(DigitConst::PowerOfFive[DigitConst::MaxPowerOfFive]) != 0);
            times -= DigitConst::MaxPowerOfFive;
        }

        if (times != 0U) {
            sticky |= (b_int.Divide(DigitConst::PowerOfFive[times]) != 0);
        }

        const SizeT32I binary_exponent = -(static_cast<SizeT32I>(exponent) + static_cast<SizeT32I>(shift));
        roundToReal<RealNumberInfo_T>(number, b_int, binary_exponent, sticky);
    }
    /////////////////////////////////////////
    template <typename RealNumberInfo_T, typename Number_T, typename BigInt_T>
    static void powerOfPositiveTen(Number_T &number, const SizeT32 exponent, BigInt_T &b_int,
                                   const bool sticky) noexcept {
        using DigitConst = DigitUtils::DigitConst<sizeof(SystemLong)>;

        SizeT32 times = exponent;

        while (times >= DigitConst::MaxPowerOfFive) {
            b_int *= DigitConst::PowerOfFive[DigitConst::MaxPowerOfFive];
            times -= DigitConst::MaxPowerOfFive;
        }

        if (times != 0U) {
            b_int *= DigitConst::PowerOfFive[times];
        }

        roundToReal<RealNumberInfo_T>(number, b_int, static_cast<SizeT32I>(exponent), sticky);
    }
    /////////////////////////////////////////
    // The value is b_int * 2^binary_exponent. Rounds to nearest, ties to even.
    template <typename RealNumberInfo_T, typename Number_T, typename BigInt_T>
    static void roundToReal(Number_T &number, BigInt_T &b_int, SizeT32I binary_exponent, bool sticky) noexcept {
        constexpr SizeT32  mantissa_size = RealNumberInfo_T::MantissaSize;
        constexpr SizeT32I max_exponent  = SizeT32I(RealNumberInfo_T::ExponentMask >> mantissa_size);

        SizeT32 bit = b_int.FindLastBit();

        if (bit <= mantissa_size) {
            const SizeT32 shift = ((mantissa_size + 1U) - bit);
            b_int <<= shift;
            bit += shift;
            binary_exponent -= static_cast<SizeT32I>(shift);
        }

        SizeT32  discarded = (bit - (mantissa_size + 1U)); // Keeps the mantissa and one guard bit.
        SizeT32I exp = (static_cast<SizeT32I>(bit) + binary_exponent + static_cast<SizeT32I>(RealNumberInfo_T::Bias));

        if (exp <= 0) {
            discarded += static_cast<SizeT32>(1 - exp); // Subnormal: fewer bits survive.
            exp = 0;
        }

        number = 0;

        if (discarded <= bit) {
            if (discarded != 0U) {
                sticky |= (b_int.FindFirstBit() < discarded);
            }

            b_int >>= discarded;

            const Number_T with_guard  = Number_T(b_int);
            number                     = static_cast<Number_T>(with_guard >> 1U);
            const bool guard           = ((with_guard & Number_T{1}) != 0U);
            const bool retained_is_odd = ((number & Number_T{1}) != 0U);

            if (guard && (sticky || retained_is_odd)) {
                ++number;
            }
        }

        if (exp >= max_exponent) {
            number = static_cast<Number_T>(RealNumberInfo_T::ExponentMask); // Infinity.
        } else if (exp > 0) {
            // number still holds the leading bit, which adds the missing one (or two) to the exponent.
            number += static_cast<Number_T>(static_cast<Number_T>(exp - 1) << mantissa_size);
        }
    }
    /////////////////////////////////////////
    template <typename Char_T>
    static bool parseExponent(const Char_T *content, SizeT32 &exponent, bool &is_negative_exp, SizeT &offset,
                              const SizeT end_offset) noexcept {
        bool sign_set{false};

        while (offset < end_offset) {
            switch (content[offset]) {
                case DigitUtils::DigitChar::Positive: {
                    if (!sign_set) {
                        ++offset;
                        sign_set = true;
                        break;
                    }

                    return false;
                }
                case DigitUtils::DigitChar::Negative: {
                    if (!sign_set) {
                        ++offset;
                        is_negative_exp = true;
                        sign_set        = true;
                        break;
                    }

                    return false;
                }

                default: {
                    const SizeT o_offset = offset;

                    while (offset < end_offset) {
                        const Char_T digit = content[offset];

                        if ((digit >= DigitUtils::DigitChar::Zero) && (digit <= DigitUtils::DigitChar::Nine)) {
                            const SizeT32 value = SizeT32(digit - DigitUtils::DigitChar::Zero);

                            if (exponent > ((~SizeT32{0} - value) / SizeT32{10})) {
                                return false;
                            }

                            exponent = (exponent * SizeT32{10}) + value;
                            ++offset;
                            continue;
                        }

                        break;
                    }

                    return (o_offset != offset);
                }
            }
        }

        return false;
    }
    /////////////////////////////////////////
    template <typename Float_T, typename Stream_T, typename Number_T>
    static void realToString(Stream_T &stream, const Number_T number, const RealFormatInfo &format_info) {
        constexpr SizeT32 number_size = sizeof(Number_T);

        using Info_T = DigitUtils::RealNumberInfo<Float_T, number_size>;
        // Exact digits of the tiniest values: about 2550 bits (double), 370 (float).
        using BigIntSys  = BigInt<SystemLong, ((number_size == 8U) ? 2560U : 384U)>;
        using DigitConst = DigitUtils::DigitConst<BigIntSys::ByteWidth()>;

        const Number_T bias = (number & Info_T::ExponentMask);

        if (bias != Info_T::ExponentMask) {
            if ((number & Info_T::SignMask) != 0) {
                stream.Write(DigitUtils::DigitChar::Negative);
            }

            Number_T mantissa = (number & Info_T::MantissaMask);

            if ((mantissa != 0) || (bias != 0)) {
                (bias != 0) ? (mantissa |= Info_T::LeadingBit) : (mantissa <<= 1U);

                BigIntSys b_int{mantissa};
                /////////////////////////////////////
                const SizeT32 first_shift      = Platform::FindFirstBit(mantissa);
                const int     exponent         = static_cast<int>((bias >> Info_T::MantissaSize) - Info_T::Bias);
                const bool    is_positive_exp  = (exponent >= 0);
                const SizeT32 positive_exp     = static_cast<SizeT32>(is_positive_exp ? exponent : -exponent);
                const SizeT32 first_bit        = (Info_T::MantissaSize - first_shift);
                const SizeT32 exp_actual_value = (positive_exp + (static_cast<SizeT32>(bias == 0) * first_bit));
                const SizeT32 digits           = (((exp_actual_value * 30103U) / 100000) + 1U);
                SizeT32       fraction_length  = 0;
                SizeT32       dropped          = 0;
                const bool    fixed =
                    ((format_info.Type == RealFormatType::SemiFixed) | (format_info.Type == RealFormatType::Fixed));
                const SizeT32 precision    = ((fixed || format_info.Precision != 0U) ? format_info.Precision : 1U);
                const bool    extra_digits = ((digits > (precision + 1U)) & !fixed);
                const bool    big_offset   = (positive_exp >= first_bit);
                const bool    no_fraction  = (is_positive_exp & (big_offset | extra_digits));
                bool          sticky       = false;

                /////////////////////////////////////
                if (no_fraction) {
                    dropped = (static_cast<SizeT32>(extra_digits) * (digits - (precision + 1U)));

                    const SizeT32  m_shift = (Info_T::MantissaSize + dropped);
                    const SizeT32I diff    = (static_cast<SizeT32I>(positive_exp) - static_cast<SizeT32I>(m_shift));

                    if (diff > 0) {
                        b_int <<= static_cast<SizeT32>(diff);
                    } else if (diff < 0) {
                        const SizeT32 shift = (0U - static_cast<SizeT32>(diff));
                        b_int >>= shift;
                    }

                    if (dropped != 0U) {
                        sticky = hasDecimalSticky(mantissa, dropped);

                        bigIntDropDigits(b_int, dropped, precision);
                    }
                } else {
                    SizeT32 shift   = 0;
                    SizeT32 needed  = 0;
                    fraction_length = first_bit;

                    if (is_positive_exp) {
                        fraction_length -= positive_exp;
                        needed = precision;

                        if (!fixed) {
                            needed -= digits;
                        }
                    } else {
                        fraction_length += positive_exp;
                        needed = (digits + precision);
                    }

                    ++needed; // For rounding.

                    if (fraction_length > needed) {
                        shift           = (fraction_length - needed);
                        fraction_length = needed;
                        sticky          = true;
                    }

                    b_int >>= first_shift;

                    SizeT32 times = fraction_length;

                    if (times >= DigitConst::MaxPowerOfFive) {
                        /*  When formatting a floating-point value with a limited precision (e.g.,
                        three significant digits), it is unnecessary—and inefficient—to carry the full precision of the
                        underlying big integer representation.

                        To optimize performance, the algorithm computes a threshold max_index representing the maximal
                        necessary limb count for the requested output precision. If the BigInt's internal index exceeds
                        this threshold, and further shifting is available, blocks of least-significant bits may be
                        discarded via right-shift operations without affecting the accuracy of the final output.

                        This ensures that the computational cost scales with the requested output precision rather than
                        the internal floating-point width, dramatically improving speed when formatting numbers to short
                        or moderate precision.
                        */
                        const SizeT32 max_index = (precision < Info_T::MaxCut)
                                                      ? ((precision / DigitConst::MaxPowerOfTen) + 3U)
                                                      : b_int.MaxIndex();

                        do {
                            b_int *= DigitConst::PowerOfFive[DigitConst::MaxPowerOfFive];

                            if ((b_int.Index() >= max_index) && (shift >= DigitConst::MaxShift)) {
                                b_int >>= DigitConst::MaxShift;
                                shift -= DigitConst::MaxShift;
                            }

                            times -= DigitConst::MaxPowerOfFive;
                        } while (times >= DigitConst::MaxPowerOfFive);
                    }

                    if (times != 0) {
                        b_int *= DigitConst::PowerOfFive[times];
                    }

                    b_int >>= shift;
                }

                const SizeT start_at = stream.Length();
                BigIntToString(stream, b_int);

                switch (format_info.Type) {
                    case RealFormatType::Default: {
                        formatStringNumberDefault(stream, start_at, precision, fraction_length, dropped,
                                                  is_positive_exp, sticky);
                        break;
                    }

                    case RealFormatType::Fixed: {
                        formatStringNumberFixed<true>(stream, start_at, precision, fraction_length, dropped, sticky);
                        break;
                    }

                    case RealFormatType::SemiFixed: {
                        formatStringNumberFixed<false>(stream, start_at, precision, fraction_length, dropped, sticky);
                        break;
                    }

                    case RealFormatType::Scientific: {
                        break;
                    }
                }
            } else {
                stream.Write(DigitUtils::DigitChar::Zero);

                if ((format_info.Type == RealFormatType::Fixed) && (format_info.Precision != 0)) {
                    stream.Write(DigitUtils::DigitChar::Dot);
                    insertZerosLarge(stream, static_cast<SizeT>(format_info.Precision));
                }
            }
        } else {
            using Char_T           = typename Stream_T::CharType;
            constexpr SizeT32 size = sizeof(Char_T);
            using DigitString      = DigitUtils::DigitString<Char_T, size>;

            if ((number & Info_T::MantissaMask) == 0) {
                if ((number & Info_T::SignMask) != 0) {
                    stream.Write(DigitUtils::DigitChar::Negative);
                }

                stream.Write(DigitString::Infinity, DigitString::InfinityLength);
            } else {
                stream.Write(DigitString::NotANumber, DigitString::NotANumberLength);
            }
        }
    }

    template <typename BigInt_T>
    QENTEM_INLINE static void bigIntDropDigits(BigInt_T &b_int, SizeT32 drop, SizeT32 precision) noexcept {
        using DigitConst = DigitUtils::DigitConst<BigInt_T::ByteWidth()>;

        if (precision < DigitConst::MaxPowerOfTen) {
            while (drop >= DigitConst::MaxPowerOfFive) {
                b_int *= DigitConst::PowerOfOneOverFive[DigitConst::MaxPowerOfFive];
                b_int >>= (DigitConst::PowerOfOneOverFiveShift[DigitConst::MaxPowerOfFive] + BigInt_T::BitWidth());
                drop -= DigitConst::MaxPowerOfFive;
            }
        }

        while (drop >= DigitConst::MaxPowerOfFive) {
            b_int.Divide(DigitConst::PowerOfFive[DigitConst::MaxPowerOfFive]);
            drop -= DigitConst::MaxPowerOfFive;
        }

        if (drop != 0) {
            b_int.Divide(DigitConst::PowerOfFive[drop]);
        }
    }

    template <typename Number_T>
    QENTEM_INLINE static bool hasDecimalSticky(Number_T mantissa, SizeT32 drop) noexcept {
        constexpr Number_T FIVE = Number_T{5};

        while (drop != 0U) {
            const Number_T quotient = (mantissa / FIVE);

            if ((mantissa - (quotient * FIVE)) != 0U) {
                return true;
            }

            mantissa = quotient;
            --drop;
        }

        return false;
    }

    template <typename Stream_T>
    static void insertPowerOfTen(Stream_T &stream, SizeT32 power_of_ten, bool positive) {
        stream.Write(DigitUtils::DigitChar::E);
        stream.Write(positive ? DigitUtils::DigitChar::Positive : DigitUtils::DigitChar::Negative);

        if (power_of_ten < SizeT32{10}) {
            // e+01,e+09
            stream.Write(DigitUtils::DigitChar::Zero);
        }

        NumberToString(stream, power_of_ten);
    }

    template <typename Stream_T>
    static void insertZerosLarge(Stream_T &stream, SizeT length) {
        using Char_T           = typename Stream_T::CharType;
        constexpr SizeT32 size = sizeof(Char_T);
        using DigitString      = DigitUtils::DigitString<Char_T, size>;

        while (length > DigitString::ZerosLength) {
            stream.Write(DigitString::Zeros, SizeT(DigitString::ZerosLength));
            length -= DigitString::ZerosLength;
        }

        stream.Write(DigitString::Zeros, length);
    }

    template <typename Stream_T>
    static void formatStringNumberDefault(Stream_T &stream, const SizeT started_at, const SizeT32 precision,
                                          SizeT32 fraction_length, SizeT32 dropped, const bool is_positive_exp,
                                          bool sticky) {
        using Char_T = typename Stream_T::CharType;

        Char_T       *storage         = stream.Storage();
        const SizeT32 number_length   = static_cast<SizeT32>(stream.Length() - started_at);
        const SizeT32 digits_count    = ((number_length + dropped) - fraction_length);
        SizeT         index           = started_at;
        SizeT32       power           = 0;
        bool          power_increased = false;
        /////////////////////////////////////////////////////
        if (number_length > precision) {
            index += (number_length - precision);
            --index;
            SizeT offset = started_at;

            while (!sticky && (offset < index)) {
                sticky = (storage[offset] != DigitUtils::DigitChar::Zero);
                ++offset;
            }

            roundStringNumber(stream, index, power_increased, sticky);

            if (is_positive_exp) {
                const SizeT32 decimal_exponent = ((digits_count - 1U) + power_increased);

                if (decimal_exponent >= precision) {
                    const Char_T *number = (storage + index);
                    const Char_T *last   = stream.Last();

                    while ((number < last) && (*number == DigitUtils::DigitChar::Zero)) {
                        ++number;
                        ++index;
                    }

                    power           = decimal_exponent;
                    fraction_length = 0;
                }
            }
        }

        if (fraction_length != 0) {
            const Char_T *number        = (storage + index);
            const Char_T *last          = stream.Last();
            const SizeT32 dot_index     = static_cast<SizeT32>(started_at + fraction_length);
            const bool    fraction_only = (number_length <= fraction_length);

            while ((number < last) && (*number == DigitUtils::DigitChar::Zero)) {
                ++number;
                ++index;
            }

            if (fraction_only) {
                const SizeT32 diff = ((fraction_length > number_length) ? (fraction_length - number_length) : 0);

                if (!power_increased) {
                    if (diff < 4U) {
                        InsertZeros(stream, static_cast<SizeT>(diff));
                        stream.Write(DigitUtils::DigitChar::Dot);
                        stream.Write(DigitUtils::DigitChar::Zero);
                    } else {
                        power = diff;
                        ++power;
                    }
                } else if ((diff != 0) && (diff < 5U)) {
                    InsertZeros(stream, static_cast<SizeT>(diff - 1U));
                    stream.Write(DigitUtils::DigitChar::Dot);
                    stream.Write(DigitUtils::DigitChar::Zero);
                } else {
                    power = diff;
                }
            } else if (index < dot_index) {
                StringUtils::InsertAt(stream, DigitUtils::DigitChar::Dot, static_cast<SizeT>(dot_index));
            } else {
                SizeT32 zeros = 0;

                if (power_increased) {
                    zeros = (number_length - fraction_length);
                } else {
                    const SizeT32 rem    = static_cast<SizeT32>(index - started_at);
                    const SizeT32 needed = (number_length - digits_count);

                    if (rem > needed) {
                        zeros = (rem - needed);
                    }
                }

                while (zeros != 0) {
                    --index;
                    storage[index] = DigitUtils::DigitChar::Zero;
                    --zeros;
                }
            }
        }

        SizeT new_length = static_cast<SizeT>(stream.Length() - static_cast<SizeT>(index - started_at));

        if ((power != 0) && ((new_length - started_at) > SizeT{1})) {
            StringUtils::InsertAt(stream, DigitUtils::DigitChar::Dot, stream.Length() - SizeT{1});
            ++new_length;
        }

        StringUtils::Reverse(stream.Storage(), started_at, stream.Length(),
                             static_cast<SizeT>(new_length - started_at));

        stream.SetLength(new_length);

        if (power != 0) {
            insertPowerOfTen(stream, power, is_positive_exp);
        }
    }

    template <bool Fixed_T, typename Stream_T>
    static void formatStringNumberFixed(Stream_T &stream, const SizeT started_at, const SizeT32 precision,
                                        const SizeT32 fraction_length, SizeT32 dropped, bool sticky) {
        using Char_T = typename Stream_T::CharType;

        Char_T       *storage       = stream.Storage();
        SizeT         index         = started_at;
        const SizeT32 number_length = static_cast<SizeT32>(stream.Length() - started_at);
        const SizeT32 digits_count  = ((number_length + dropped) - fraction_length);
        const SizeT   dot_index     = static_cast<SizeT>(started_at + fraction_length);
        SizeT32 diff = ((fraction_length > number_length) ? static_cast<SizeT32>(fraction_length - number_length) : 0);
        bool    power_increased  = false;
        const bool fraction_only = (number_length <= fraction_length);
        /////////////////////////////////////////////////////
        if (fraction_length != 0) {
            if (diff <= precision) {
                if (fraction_length > precision) {
                    index += static_cast<SizeT>(fraction_length - (precision + 1U));

                    SizeT offset = started_at;

                    while (!sticky && (offset < index)) {
                        sticky = (storage[offset] != DigitUtils::DigitChar::Zero);
                        ++offset;
                    }

                    if (roundStringNumber(stream, index, power_increased, sticky)) {
                        --index;
                        storage[index] = DigitUtils::DigitChar::One;
                    } else {
                        const Char_T *number = (storage + index);
                        const Char_T *last   = stream.Last();

                        while ((number < last) && (*number == DigitUtils::DigitChar::Zero)) {
                            ++number;
                            ++index;
                        }
                    }
                }

                if (fraction_only) {
                    if ((index < stream.Length()) || power_increased) {
                        if (diff != 0) {
                            if (power_increased) {
                                index -= static_cast<SizeT>(index == stream.Length());
                                storage[index] = DigitUtils::DigitChar::One;
                            }

                            diff -= SizeT32(power_increased);
                            insertZerosLarge(stream, static_cast<SizeT>(diff));
                            stream.Write(DigitUtils::DigitChar::Dot);
                            stream.Write(DigitUtils::DigitChar::Zero);
                        } else if (!power_increased) {
                            stream.Write(DigitUtils::DigitChar::Dot);
                            stream.Write(DigitUtils::DigitChar::Zero);
                        }
                    } else {
                        --index;
                        storage[index] = DigitUtils::DigitChar::Zero;
                    }
                } else if (index < dot_index) {
                    StringUtils::InsertAt(stream, DigitUtils::DigitChar::Dot, dot_index);
                } else {
                    SizeT32 zeros = 0;

                    if (power_increased) {
                        zeros = (number_length - fraction_length);
                    } else {
                        const SizeT32 rem    = static_cast<SizeT32>(index - started_at);
                        const SizeT32 needed = (number_length - digits_count);

                        if (rem > needed) {
                            zeros = (rem - needed);
                        }
                    }

                    while (zeros != 0) {
                        --index;
                        storage[index] = DigitUtils::DigitChar::Zero;
                        --zeros;
                    }
                }
            } else {
                index += SizeT(number_length - SizeT{1});
                storage[index] = DigitUtils::DigitChar::Zero;
            }
        }

        const SizeT new_length = (stream.Length() - (index - started_at));

        StringUtils::Reverse(stream.Storage(), started_at, stream.Length(),
                             static_cast<SizeT>(new_length - started_at));
        stream.SetLength(new_length);

        if constexpr (Fixed_T) {
            if (precision != 0) {
                if ((dot_index == index) || ((stream.Length() - started_at) == SizeT{1}) ||
                    (!fraction_only && power_increased)) {
                    stream.Write(DigitUtils::DigitChar::Dot);
                    insertZerosLarge(stream, static_cast<SizeT>(precision));
                } else if (fraction_only) {
                    insertZerosLarge(stream, static_cast<SizeT>(
                                                 precision - static_cast<SizeT32>(
                                                                 stream.Length() -
                                                                 (started_at + SizeT{2})))); // 2 is the length of '0.'.
                } else {
                    insertZerosLarge(stream, static_cast<SizeT>(precision - (dot_index - index)));
                }
            }
        }
    }

    template <typename Stream_T>
    static bool roundStringNumber(Stream_T &stream, SizeT &index, bool &power_increased, bool sticky) noexcept {
        using Char_T = typename Stream_T::CharType;

        const Char_T *last   = stream.Last();
        Char_T       *number = (stream.Storage() + index);

        ++index;

        // The buffer stores digits in reverse order.
        // If no retained digit exists, its implicit value is zero.
        const Char_T *retained = (stream.Storage() + index);

        const bool round =
            ((*number > DigitUtils::DigitChar::Five) ||
             ((*number == DigitUtils::DigitChar::Five) &&
              (sticky ||
               ((retained <= last) && ((static_cast<SizeT32>(*retained - DigitUtils::DigitChar::Zero) & 1U) != 0U)))));

        if (round) {
            ++number;

            while ((number < last) && (*number == DigitUtils::DigitChar::Nine)) {
                ++index;
                ++number;
            }

            if (number > last) {
                // No retained digit exists. The caller must materialize the leading one.
                power_increased = true;
                return true;
            }

            if (*number == DigitUtils::DigitChar::Nine) {
                // Carry propagated through all retained digits.
                power_increased = true;
                *number         = DigitUtils::DigitChar::One;
            } else {
                ++(*number);
            }
        }

        return false;
    }
};

} // namespace Qentem

#endif
