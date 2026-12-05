
/**
 * @file Unicode.hpp
 * @brief Unicode scalar validation and UTF-8, UTF-16, and UTF-32 encoding utilities.
 *
 * Provides header-only utilities for converting Unicode scalar values into UTF-8,
 * UTF-16, or UTF-32 sequences. The output encoding is selected from the size of
 * the output code-unit type.
 *
 * The range-based overload also converts UTF-16 or UTF-32 input into the selected
 * output encoding. UTF-16 surrogate pairs are combined into a single scalar value.
 *
 * Inputs that are not Unicode scalar values are replaced with U+FFFD (REPLACEMENT CHARACTER).:
 * - Surrogate code points (U+D800 through U+DFFF).
 * - Values greater than U+10FFFF.
 *
 * An unpaired UTF-16 surrogate is also replaced with U+FFFD. The code unit
 * following an unpaired high surrogate is processed independently.
 *
 * Example:
 * @code
 * Qentem::Unicode::ToUTF<char>(stream, 0x10A7BU);
 * Qentem::Unicode::ToUTF<char>(stream, utf16_begin, utf16_end);
 * Qentem::Unicode::ToUTF<char32_t>(stream, 0x10A7BU);
 * @endcode
 *
 * The stream type must provide Write(OutChar_T) for the selected output type.
 *
 * @copyright Copyright (c) 2026 Hani Ammar
 * @license MIT
 */

#ifndef QENTEM_UNICODE_H
#define QENTEM_UNICODE_H

#include "Qentem/QCommon.hpp"

namespace Qentem {

/**
 * @brief Unicode scalar validation and UTF encoding utilities.
 *
 * Provides Unicode scalar validation, UTF-16 surrogate handling, and conversion
 * of scalar values or UTF-16/UTF-32 code-unit sequences into UTF-8, UTF-16,
 * or UTF-32 output.
 *
 * The output encoding is selected by sizeof(OutChar_T):
 * - 1 byte: UTF-8.
 * - 2 bytes: UTF-16.
 * - 4 bytes: UTF-32.
 */
struct Unicode {
    /** The Unicode replacement character, U+FFFD. */
    static constexpr SizeT32 UNICODE_REPLACEMENT_CHARACTER = 0xFFFDU;

    /** The maximum Unicode code point, U+10FFFF. */
    static constexpr SizeT32 UNICODE_MAX_CODE_POINT = 0x10FFFFU;

    /**
     * @brief Checks whether a value is a UTF-16 surrogate code point.
     *
     * Surrogate code points occupy the inclusive range U+D800 through U+DFFF.
     *
     * @param unit Value to check.
     *
     * @return true if the value is a high or low surrogate; otherwise false.
     */
    QENTEM_INLINE static bool IsSurrogate(SizeT32 unit) noexcept {
        return ((unit - 0xD800U) < 0x800U);
    }

    /**
     * @brief Checks whether a value is a UTF-16 high surrogate.
     *
     * High surrogates occupy the inclusive range U+D800 through U+DBFF.
     *
     * @param unit Value to check.
     *
     * @return true if the value is a high surrogate; otherwise false.
     */
    QENTEM_INLINE static bool IsHighSurrogate(SizeT32 unit) noexcept {
        return ((unit - 0xD800U) < 0x400U);
    }

    /**
     * @brief Checks whether a value is a UTF-16 low surrogate.
     *
     * Low surrogates occupy the inclusive range U+DC00 through U+DFFF.
     *
     * @param unit Value to check.
     *
     * @return true if the value is a low surrogate; otherwise false.
     */
    QENTEM_INLINE static bool IsLowSurrogate(SizeT32 unit) noexcept {
        return ((unit - 0xDC00U) < 0x400U);
    }

    /**
     * @brief Combines a UTF-16 high and low surrogate into a Unicode scalar value.
     *
     * @param high High surrogate in the range U+D800 through U+DBFF.
     * @param low Low surrogate in the range U+DC00 through U+DFFF.
     *
     * @return The Unicode scalar value represented by the surrogate pair.
     *
     * @pre high must be a valid high surrogate.
     * @pre low must be a valid low surrogate.
     */
    QENTEM_INLINE static SizeT32 CombineSurrogates(SizeT32 high, SizeT32 low) noexcept {
        return (0x10000U + ((high - 0xD800U) << 10U) + (low - 0xDC00U));
    }

    /**
     * @brief Checks whether a value is a Unicode scalar value.
     *
     * A Unicode scalar value is a code point in the range U+0000 through
     * U+10FFFF, excluding the UTF-16 surrogate range U+D800 through U+DFFF.
     *
     * @param unicode Value to check.
     *
     * @return true if the value is a Unicode scalar value; otherwise false.
     */
    QENTEM_INLINE static bool IsValid(SizeT32 unicode) noexcept {
        return ((unicode <= UNICODE_MAX_CODE_POINT) && !IsSurrogate(unicode));
    }

    /**
     * @brief Selects the encoder according to the output code-unit size.
     *
     * The specializations implement UTF-8, UTF-16, and UTF-32 encoding.
     * They expect a valid Unicode scalar value.
     */
    template <typename, typename, SizeT32>
    struct UnicodeToUTF;

    /**
     * @brief Encodes a Unicode scalar value into the selected output encoding.
     *
     * The output encoding is selected from sizeof(OutChar_T):
     * - 1 byte: UTF-8.
     * - 2 bytes: UTF-16.
     * - 4 bytes: UTF-32.
     *
     * Values that are not Unicode scalar values are replaced with U+FFFD before
     * encoding. This includes surrogate values and values greater than U+10FFFF.
     *
     * @tparam OutChar_T Output code-unit type. Its size selects the encoding.
     * @tparam Stream_T Output stream type. Must provide Write(OutChar_T).
     *
     * @param stream Destination stream.
     * @param unicode Unicode code point to encode.
     */
    template <typename OutChar_T, typename Stream_T>
    QENTEM_INLINE static void ToUTF(Stream_T &stream, SizeT32 unicode) {
        if (!IsValid(unicode)) {
            unicode = UNICODE_REPLACEMENT_CHARACTER;
        }

        UnicodeToUTF<OutChar_T, Stream_T, sizeof(OutChar_T)>::ToUTF(stream, unicode);
    }

    /**
     * @brief Converts a UTF-16 or UTF-32 code-unit range into the selected output encoding.
     *
     * The input range is interpreted according to sizeof(InChar_T):
     * - 2 bytes: UTF-16 code units.
     * - 4 bytes: UTF-32 code units.
     *
     * Signed and unsigned input code-unit types are supported. Each input value is
     * interpreted as an unsigned code unit of the corresponding width.
     *
     * For UTF-16 input, a high surrogate immediately followed by a low surrogate
     * is combined into one Unicode scalar value. An unpaired surrogate is
     * replaced with UNICODE_REPLACEMENT_CHARACTER.
     *
     * When a high surrogate is not followed by a low surrogate, only the high
     * surrogate is consumed. The following code unit is processed independently.
     *
     * For UTF-32 input, values that are not Unicode scalar values are replaced
     * with UNICODE_REPLACEMENT_CHARACTER.
     *
     * @tparam OutChar_T Output code-unit type. Its size selects UTF-8, UTF-16,
     *                   or UTF-32 encoding.
     * @tparam Stream_T Output stream type. Must provide Write(OutChar_T).
     * @tparam InChar_T Input code-unit type. Must be a 2-byte or 4-byte
     *                  integer type, signed or unsigned.
     *
     * @param stream Destination stream.
     * @param begin Pointer to the first input code unit.
     * @param end Pointer one past the last input code unit.
     *
     * @pre [begin, end) must be a valid range of code units.
     * @pre InChar_T must have a size of 2 or 4 bytes.
     *
     * An empty range is valid when begin == end.
     */
    template <typename OutChar_T, typename Stream_T, typename InChar_T>
    static void ToUTF(Stream_T &stream, const InChar_T *begin, const InChar_T *end) {
        static_assert((sizeof(InChar_T) == 1U) || (sizeof(InChar_T) == 2U) || (sizeof(InChar_T) == 4U),
                      "InChar_T must be a 1-byte UTF-8, 2-byte UTF-16, or 4-byte UTF-32 code unit.");

        while (begin != end) {
            SizeT32 unit;

            if constexpr (sizeof(InChar_T) == 1U) {
                unit = decodeUTF8(begin, end);
            } else if constexpr (sizeof(InChar_T) == 2U) {
                unit = static_cast<SizeT32>(static_cast<SizeT16>(*begin));
                ++begin;

                if (IsHighSurrogate(unit) && (begin != end)) {
                    const SizeT32 low = static_cast<SizeT32>(static_cast<SizeT16>(*begin));

                    if (IsLowSurrogate(low)) {
                        unit = CombineSurrogates(unit, low);
                        ++begin;
                    }
                }
            } else {
                unit = static_cast<SizeT32>(*begin);
                ++begin;
            }

            ToUTF<OutChar_T>(stream, unit);
        }
    }

    // The encoders below assume a valid Unicode scalar value.
    // The public ToUTF() overloads validate or normalize their input first.

    /** @brief UTF-8 encoder for one-byte output code units. */
    template <typename OutChar_T, typename Stream_T>
    struct UnicodeToUTF<OutChar_T, Stream_T, 1U> {
        static void ToUTF(Stream_T &stream, SizeT32 unicode) {
            if (unicode < 0x80U) {
                stream.Write(OutChar_T(unicode));
            } else {
                if (unicode < 0x800U) {
                    stream.Write(OutChar_T(0xC0U | (unicode >> 6U)));
                } else if (unicode < 0x10000U) {
                    stream.Write(OutChar_T(0xE0U | (unicode >> 12U)));
                    stream.Write(OutChar_T(0x80U | ((unicode >> 6U) & 0x3FU)));
                } else {
                    stream.Write(OutChar_T(0xF0U | (unicode >> 18U)));
                    stream.Write(OutChar_T(0x80U | ((unicode >> 12U) & 0x3FU)));
                    stream.Write(OutChar_T(0x80U | ((unicode >> 6U) & 0x3FU)));
                }

                stream.Write(OutChar_T(0x80U | (unicode & 0x3FU)));
            }
        }
    };

    /** @brief UTF-16 encoder for two-byte output code units. */
    template <typename OutChar_T, typename Stream_T>
    struct UnicodeToUTF<OutChar_T, Stream_T, 2U> {
        static void ToUTF(Stream_T &stream, SizeT32 unicode) {
            if (unicode < 0x10000U) {
                stream.Write(OutChar_T(unicode));
            } else {
                unicode -= 0x10000U;
                stream.Write(OutChar_T(0xD800U | (unicode >> 10U)));
                stream.Write(OutChar_T(0xDC00U | (unicode & 0x3FFU)));
            }
        }
    };

    /** @brief UTF-32 encoder for four-byte output code units. */
    template <typename OutChar_T, typename Stream_T>
    struct UnicodeToUTF<OutChar_T, Stream_T, 4U> {
        QENTEM_INLINE static void ToUTF(Stream_T &stream, SizeT32 unicode) {
            stream.Write(OutChar_T(unicode));
        }
    };

  private:
    /**
     * @brief Decodes one UTF-8 sequence into a Unicode scalar value.
     *
     * Invalid input is replaced according to the Unicode maximal-subpart
     * substitution policy. Each maximal subpart produces one U+FFFD.
     *
     * Valid bytes belonging to an incomplete sequence are consumed before
     * replacement. A byte that cannot continue the current sequence remains
     * unconsumed and is processed independently.
     *
     * @param begin Reference to the current input position.
     * @param end Pointer one past the last input byte.
     *
     * @return The decoded Unicode scalar value, or U+FFFD for invalid input.
     */
    template <typename InChar_T>
    QENTEM_INLINE static SizeT32 decodeUTF8(const InChar_T *&begin, const InChar_T *end) noexcept {
        const SizeT32 first = static_cast<SizeT32>(static_cast<SizeT8>(*begin));
        ++begin;

        // ASCII: U+0000 through U+007F.
        if (first < 0x80U) {
            return first;
        }

        SizeT32 unicode;
        SizeT32 remaining;
        SizeT32 minimum;

        // Valid range for the next continuation byte.
        SizeT32 next_min = 0x80U;
        SizeT32 next_max = 0xBFU;

        if ((first >= 0xC2U) && (first <= 0xDFU)) {
            unicode   = (first & 0x1FU);
            remaining = 1U;
            minimum   = 0x80U;
        } else if ((first >= 0xE0U) && (first <= 0xEFU)) {
            unicode   = (first & 0x0FU);
            remaining = 2U;
            minimum   = 0x800U;

            // Prevent overlong encodings and UTF-16 surrogates.
            if (first == 0xE0U) {
                next_min = 0xA0U;
            } else if (first == 0xEDU) {
                next_max = 0x9FU;
            }
        } else if ((first >= 0xF0U) && (first <= 0xF4U)) {
            unicode   = (first & 0x07U);
            remaining = 3U;
            minimum   = 0x10000U;

            // Prevent overlong encodings and values above U+10FFFF.
            if (first == 0xF0U) {
                next_min = 0x90U;
            } else if (first == 0xF4U) {
                next_max = 0x8FU;
            }
        } else {
            return UNICODE_REPLACEMENT_CHARACTER;
        }

        while (remaining != 0U) {
            if (begin != end) {
                const SizeT32 next = static_cast<SizeT32>(static_cast<SizeT8>(*begin));

                if ((next >= next_min) && (next <= next_max)) {
                    ++begin;
                    unicode = ((unicode << 6U) | (next & 0x3FU));
                    --remaining;

                    // Subsequent continuation bytes use the standard range.
                    next_min = 0x80U;
                    next_max = 0xBFU;

                    continue;
                }
            }

            return UNICODE_REPLACEMENT_CHARACTER;
        }

        if ((unicode >= minimum) && IsValid(unicode)) {
            return unicode;
        }

        return UNICODE_REPLACEMENT_CHARACTER;
    }
};

} // namespace Qentem

#endif
