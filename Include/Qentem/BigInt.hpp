/**
 * @file BigInt.hpp
 * @brief Fixed-capacity, arbitrary-precision unsigned integer arithmetic.
 *
 * This header defines Qentem::BigInt, a compile-time-sized unsigned
 * multi-precision integer. Values are stored as an array of unsigned limbs,
 * with the least-significant limb at index zero. The requested capacity is
 * specified in bits and rounded up to a whole number of limbs.
 *
 * The implementation provides arithmetic, comparison, bitwise, shifting,
 * division/remainder, and modular-arithmetic operations. It also includes
 * GCD, Extended GCD, modular inversion, modular exponentiation, and Barrett
 * reduction helpers.
 *
 * Typical use cases include:
 * - Multi-precision integer and number-theory algorithms
 * - Floating-point-to-string conversion and numeric formatting
 * - GCD, Extended GCD, and least-common-multiple calculations
 * - Modular arithmetic, exponentiation, and modular inversion
 * - Finite-field arithmetic and cryptographic building blocks
 * - Barrett reciprocal computation and modular reduction
 * - Primality-testing algorithms such as Miller-Rabin
 * - Rational, fixed-point, and decimal numeric implementations
 * - Parsing, encoding, and serialization of large integer values
 * - Protocols and file formats containing large integer fields
 *
 * Features:
 * - Configurable unsigned limb types (8, 16, 32, or 64 bits)
 * - Compile-time fixed storage capacity, rounded up to a whole limb
 * - Addition, subtraction, multiplication, division, and squaring
 * - Quotient and remainder calculation
 * - Comparisons, bitwise operations, and bit shifts
 * - GCD, Extended GCD, LCM, and modular multiplicative inverse
 * - Modular multiplication and exponentiation
 * - Barrett reciprocal computation and Barrett reduction
 * - Architecture-specific double-width arithmetic where available,
 *   with portable arithmetic fallbacks
 *
 * @note BigInt is unsigned. A signed representation can be built separately
 *       using a magnitude and sign, as in SignedBigInt.
 * @note 32-bit and 64-bit limbs are generally preferable for performance,
 *       while smaller limbs can be useful on constrained targets.
 * @warning The arithmetic is not constant-time and does not provide
 *          side-channel protection. Do not use it directly for operations on
 *          secret cryptographic values without a separate side-channel review.
 *
 * @example
 * @code
 * #include "Qentem/BigInt.hpp"
 * using Qentem::BigInt;
 *
 * // A 128-bit unsigned integer using 64-bit limbs.
 * BigInt<unsigned long long, 128U> value = 0xFFFFFFFFFFFFFFFFULL;
 * value <<= 64U;
 * value |= 0xFFFFFFFFFFFFFFFFULL;
 * @endcode
 *
 * @copyright Copyright (c) 2026 Hani Ammar
 * @license MIT
 */

#ifndef QENTEM_BIG_INT_H
#define QENTEM_BIG_INT_H

#include "Qentem/Platform.hpp"

namespace Qentem {
// Width_T is the total number of bits to represent.
// Example: For 128 bits using 64-bit limbs, Width_T = 128.
// 2 limbs (uint64_t) × 64 = 128 bits
// 6 limbs (uint64_t) × 64 = 384 bits
// 16 limbs (uint64_t) × 64 = 1024 bits
// In general: (number of limbs) * sizeof(Number_T) * 8 = Width_T

/**
 * @brief Declares the double-width arithmetic backend used by BigInt.
 *
 * Specializations provide multiplication, squaring, and division for a
 * particular limb width. The selected backend returns the high half of a
 * double-width product while writing the low half through the input limb.
 *
 * @tparam Number_T Unsigned integer type used for one limb.
 * @tparam Width_T  Limb width in bits; supported specializations are 8, 16,
 *                  32, and 64.
 */
template <typename Number_T, SizeT32 Width_T>
struct DoubleWidthArithmetic {};

/**
 * @brief Stores a signed integer as an unsigned magnitude and a sign flag.
 *
 * This lightweight wrapper is used for signed Bézout coefficients while
 * BigInt itself remains unsigned.
 *
 * @tparam BigInt_T Unsigned BigInt type used to store the magnitude.
 *
 */
template <typename BigInt_T>
struct SignedBigInt {
    BigInt_T Value;    ///< Magnitude of the represented value.
    bool     Negative; ///< True when the represented value is negative.
};

/**
 * @brief Compile-time-sized, fixed-capacity unsigned multi-precision integer.
 *
 * Limbs are stored in little-endian order: limb zero contains the least-
 * significant bits. The active range is described by Index(), which identifies
 * the highest active limb. Zero is represented by Index() == 0 and Storage()[0]
 * equal to zero.
 *
 * Arithmetic that exceeds the object's storage capacity discards bits beyond
 * that capacity. Operations that produce a full product accept a separate
 * destination BigInt, which should be sized to hold the complete result.
 *
 * @tparam Number_T Unsigned limb type. The double-width backend supports
 *                  8-, 16-, 32-, and 64-bit limbs.
 * @tparam Width_T  Requested capacity in bits, rounded up to a whole number
 *                  of limbs.
 *
 * @example
 * @code
 * // 256-bit unsigned integer using 64-bit limbs.
 * BigInt<uint64_t, 256U> value;
 * @endcode
 */
template <typename Number_T, SizeT32 Width_T>
struct BigInt {
    /// Unsigned integer type used for each storage limb.
    using NumberType = Number_T;

    /**
     * @brief Internal operations used by BigInt for template-based arithmetic.
     */
    enum struct BigIntOperation : SizeT8 {
        Set = 0, ///< Assignment (=)
        Or,      ///< Bitwise OR (|)
        And,     ///< Bitwise AND (&)
        Add,     ///< Addition (+)
        Subtract ///< Subtraction (-)
    };

    /**
     * @brief Default constructor. Initializes to zero.
     */
    BigInt() noexcept {
        SizeT32 index = 0;

        while (index <= MaxIndex()) {
            Storage()[index] = 0;
            ++index;
        }
    }

    /**
     * @brief Destructor.
     */
    QENTEM_INLINE ~BigInt() noexcept = default;

    /**
     * @brief Move constructor.
     * @param src Source BigInt. Its contents are cleared after construction.
     */
    BigInt(BigInt &&src) noexcept : index_{src.index_} {
        SizeT32 index = 0;
        // Copy all active limbs from src to this BigInt
        while (index <= index_) {
            storage_[index] = src.storage_[index];
            ++index;
        }

        while (index <= MaxIndex()) {
            Storage()[index] = 0;
            ++index;
        }

        src.Clear();
    }

    /**
     * @brief Copy constructor.
     * @param src Source BigInt to copy from.
     */
    BigInt(const BigInt &src) noexcept : index_{src.index_} {
        SizeT32 index = 0;
        // Copy all limbs from src to this BigInt
        while (index <= index_) {
            storage_[index] = src.storage_[index];
            ++index;
        }

        while (index <= MaxIndex()) {
            Storage()[index] = 0;
            ++index;
        }
    }

    /**
     * @brief Construct BigInt from a built-in integer type.
     * @tparam N_Number_T Integer type; the supplied value must be nonnegative.
     * @param number Nonnegative integer value to initialize with.
     */
    template <typename N_Number_T>
    BigInt(const N_Number_T number) noexcept : index_{0} {
        SizeT32 index = 0;

        while (index <= MaxIndex()) {
            Storage()[index] = 0;
            ++index;
        }

        doOperation<BigIntOperation::Set>(number);
    }

    /**
     * @brief Assign BigInt from a built-in integer type.
     * @tparam N_Number_T Integer type; the supplied value must be nonnegative.
     * @param number Nonnegative integer value to assign.
     * @return Reference to this BigInt.
     *
     * Unused higher limbs are cleared.
     */
    template <typename N_Number_T>
    BigInt &operator=(const N_Number_T number) noexcept {
        SizeT32 index = index_;
        doOperation<BigIntOperation::Set>(number);

        // Zero out unused higher limbs, if any
        while (index > index_) {
            storage_[index] = 0;
            --index;
        }

        return *this;
    }

    /**
     * @brief Move assignment operator.
     * @param src Source BigInt to move from. The source is cleared after assignment.
     * @return Reference to this BigInt.
     */
    BigInt &operator=(BigInt &&src) noexcept {
        if (this != &src) {
            Copy(src);
            src.Clear();
        }

        return *this;
    }

    /**
     * @brief Copy assignment operator.
     * @param src Source BigInt to copy from.
     * @return Reference to this BigInt.
     */
    BigInt &operator=(const BigInt &src) noexcept {
        if (this != &src) {
            Copy(src);
        }

        return *this;
    }

    /**
     * @brief Converts this BigInt to a built-in integer type.
     * @tparam N_Number_T Target integer type (e.g., uint64_t, unsigned int).
     * @return The value as N_Number_T. If the BigInt does not fit into the target type,
     *         only the least significant bits are preserved (higher bits are truncated).
     *
     * Example:
     *     BigInt<uint64_t, 256> big = ...;
     *     uint32_t val = static_cast<uint32_t>(big); // Only the lowest 32 bits are used.
     */
    template <typename N_Number_T>
    explicit operator N_Number_T() const noexcept {
        // Number of bits in the target type
        constexpr SizeT32 n_width = (sizeof(N_Number_T) * 8U);

        // True if target type fits in a single limb or is equal width
        constexpr bool is_same_size    = (n_width == BitWidth());
        constexpr bool is_smaller_size = (n_width < BitWidth());

        // Fast path: fits in a single limb, just return storage_[0] truncated
        if constexpr (is_smaller_size || is_same_size) {
            return N_Number_T(storage_[0]);
        } else {
            // Otherwise, need to assemble from multiple limbs
            constexpr SizeT32 max_index = ((n_width / BitWidth()) - 1U);
            // Limit to the number of non-zero limbs present in this BigInt
            SizeT32    index = ((max_index <= index_) ? max_index : index_);
            N_Number_T num{0};

            // Loop through limbs from high to low, combining bits
            while (index != 0) {
                num |= storage_[index];
                num <<= BitWidth();
                --index;
            }

            // Add in the lowest limb
            num |= storage_[0];
            return num;
        }
    }

    /**
     * @brief Compares BigInt with a limb-sized integer for less-than.
     * @param left   The BigInt instance (left operand).
     * @param number The limb-sized integer value (right operand).
     * @return True if BigInt is less than number.
     *
     * Only true if the BigInt fits in a single limb.
     */
    QENTEM_INLINE friend bool operator<(const BigInt &left, const Number_T number) noexcept {
        // If BigInt has only one limb, compare directly.
        return ((left.index_ == 0) && (left.storage_[0] < number));
    }

    /**
     * @brief Compares a limb-sized integer with a BigInt for less-than.
     * @param number The limb-sized integer value (left operand).
     * @param right    The BigInt instance (right operand).
     * @return True if number is less than BigInt.
     */
    QENTEM_INLINE friend bool operator<(const Number_T number, const BigInt &right) noexcept {
        // Reuse the greater-than operator
        return (right > number);
    }

    /**
     * @brief Checks whether a BigInt value is less than another.
     *
     * Compares the number of used limbs first. If the limb counts differ,
     * the value with fewer used limbs is considered smaller. Otherwise, the
     * limbs are compared from the most significant limb down to the least
     * significant limb until a difference is found.
     *
     * @param left Left-hand BigInt operand.
     * @param right Right-hand BigInt operand.
     *
     * @return True if @p left is less than @p right; otherwise, false.
     */
    QENTEM_NOINLINE friend bool operator<(const BigInt &left, const BigInt &right) noexcept {
        return IsLess(left, right);
    }

    /**
     * @brief Checks whether a BigInt value is less than another.
     *
     * Compares the number of used limbs first. If the limb counts differ,
     * the value with fewer used limbs is considered smaller. Otherwise, the
     * limbs are compared from the most significant limb down to the least
     * significant limb until a difference is found.
     *
     * @tparam BigInt_Left_T Type of the left-hand operand.
     * @tparam BigInt_Right_T Type of the right-hand operand.
     *
     * @return True if @p left is less than @p right; otherwise, false.
     */
    template <typename BigInt_Left_T, typename BigInt_Right_T>
    QENTEM_NOINLINE static bool IsLess(const BigInt_Left_T &left, const BigInt_Right_T &right) noexcept {
        if (left.Index() != right.Index()) {
            return (left.Index() < right.Index());
        }

        SizeT32 index = left.Index();

        while (index != 0) {
            if (left.Storage()[index] == right.Storage()[index]) {
                --index;
                continue;
            }

            return (left.Storage()[index] < right.Storage()[index]);
        }

        return (left.Storage()[index] < right.Storage()[index]);
    }

    /**
     * @brief Compares BigInt with a limb-sized integer for less-than-or-equal.
     * @param left    The BigInt instance (left operand).
     * @param number The limb-sized integer value (right operand).
     * @return True if BigInt is less than or equal to number.
     */
    QENTEM_INLINE friend bool operator<=(const BigInt &left, const Number_T number) noexcept {
        // If BigInt has only one limb, compare directly.
        return ((left.index_ == 0) && (left.storage_[0] <= number));
    }

    /**
     * @brief Compares a limb-sized integer with a BigInt for less-than-or-equal.
     * @param number The limb-sized integer value (left operand).
     * @param right    The BigInt instance (right operand).
     * @return True if number is less than or equal to BigInt.
     */
    QENTEM_INLINE friend bool operator<=(const Number_T number, const BigInt &right) noexcept {
        // Reuse the greater-than-or-equal operator
        return (right >= number);
    }

    /**
     * @brief Checks whether a BigInt value is less than or equal to another.
     *
     * Compares the number of used limbs first. If the limb counts differ,
     * the value with fewer used limbs is considered smaller. Otherwise, the
     * limbs are compared from the most significant limb down to the least
     * significant limb until a difference is found.
     *
     * @param left Left-hand BigInt operand.
     * @param right Right-hand BigInt operand.
     *
     * @return True if @p left is less than or equal to @p right;
     *         otherwise, false.
     */
    QENTEM_NOINLINE friend bool operator<=(const BigInt &left, const BigInt &right) noexcept {
        return IsLessOrEqual(left, right);
    }

    /**
     * @brief Checks whether a BigInt value is less than or equal to another.
     *
     * Compares the number of used limbs first. If the limb counts differ,
     * the value with fewer used limbs is considered smaller. Otherwise, the
     * limbs are compared from the most significant limb down to the least
     * significant limb until a difference is found.
     *
     * @tparam BigInt_Left_T Type of the left-hand operand.
     * @tparam BigInt_Right_T Type of the right-hand operand.
     *
     * @return True if @p left is less than or equal to @p right;
     *         otherwise, false.
     */
    template <typename BigInt_Left_T, typename BigInt_Right_T>
    QENTEM_NOINLINE static bool IsLessOrEqual(const BigInt_Left_T &left, const BigInt_Right_T &right) noexcept {
        if (left.Index() != right.Index()) {
            return (left.Index() < right.Index());
        }

        SizeT32 index = left.Index();

        while (index != 0) {
            if (left.Storage()[index] == right.Storage()[index]) {
                --index;
                continue;
            }

            return (left.Storage()[index] < right.Storage()[index]);
        }

        return (left.Storage()[index] <= right.Storage()[index]);
    }

    /**
     * @brief Compares BigInt with a limb-sized integer for greater-than.
     * @param left    The BigInt instance (left operand).
     * @param number The limb-sized integer value (right operand).
     * @return True if BigInt is greater than number.
     *
     * True if BigInt has more than one limb or the value is greater than number.
     */
    QENTEM_INLINE friend bool operator>(const BigInt &left, const Number_T number) noexcept {
        // If any higher limb is used, BigInt is greater.
        return ((left.index_ != 0) || (left.storage_[0] > number));
    }

    /**
     * @brief Compares a limb-sized integer with a BigInt for greater-than.
     * @param number The limb-sized integer value (left operand).
     * @param right    The BigInt instance (right operand).
     * @return True if number is greater than BigInt.
     */
    QENTEM_INLINE friend bool operator>(const Number_T number, const BigInt &right) noexcept {
        // Reuse less-than operator
        return (right < number);
    }

    /**
     * @brief Checks whether a BigInt value is greater than another.
     *
     * Compares the number of used limbs first. If the limb counts differ,
     * the value with more used limbs is considered greater. Otherwise, the
     * limbs are compared from the most significant limb down to the least
     * significant limb until a difference is found.
     *
     * @param left Left-hand BigInt operand.
     * @param right Right-hand BigInt operand.
     *
     * @return True if @p left is greater than @p right; otherwise, false.
     */
    QENTEM_NOINLINE friend bool operator>(const BigInt &left, const BigInt &right) noexcept {
        return IsGreater(left, right);
    }

    /**
     * @brief Checks whether a BigInt value is greater than another.
     *
     * Compares the number of used limbs first. If the limb counts differ,
     * the value with more used limbs is considered greater. Otherwise, the
     * limbs are compared from the most significant limb down to the least
     * significant limb until a difference is found.
     *
     * @tparam BigInt_Left_T Type of the left-hand operand.
     * @tparam BigInt_Right_T Type of the right-hand operand.
     *
     * @return True if @p left is greater than @p right; otherwise, false.
     */
    template <typename BigInt_Left_T, typename BigInt_Right_T>
    QENTEM_NOINLINE static bool IsGreater(const BigInt_Left_T &left, const BigInt_Right_T &right) noexcept {
        if (left.Index() != right.Index()) {
            return (left.Index() > right.Index());
        }

        SizeT32 index = left.Index();

        while (index != 0) {
            if (left.Storage()[index] == right.Storage()[index]) {
                --index;
                continue;
            }

            return (left.Storage()[index] > right.Storage()[index]);
        }

        return (left.Storage()[index] > right.Storage()[index]);
    }

    /**
     * @brief Compares BigInt with a limb-sized integer for greater-than-or-equal.
     * @param left    The BigInt instance (left operand).
     * @param number The limb-sized integer value (right operand).
     * @return True if BigInt is greater than or equal to number.
     */
    QENTEM_INLINE friend bool operator>=(const BigInt &left, const Number_T number) noexcept {
        // If any higher limb is used, BigInt is greater, or equal if single limb equals number.
        return ((left.index_ != 0) || (left.storage_[0] >= number));
    }

    /**
     * @brief Compares a limb-sized integer with a BigInt for greater-than-or-equal.
     * @param number The limb-sized integer value (left operand).
     * @param right    The BigInt instance (right operand).
     * @return True if number is greater than or equal to BigInt.
     */
    QENTEM_INLINE friend bool operator>=(const Number_T number, const BigInt &right) noexcept {
        // Reuse less-than-or-equal operator
        return (right <= number);
    }

    /**
     * @brief Checks whether a BigInt value is greater than or equal to another.
     *
     * Compares the number of used limbs first. If the limb counts differ,
     * the value with more used limbs is considered greater. Otherwise, the
     * limbs are compared from the most significant limb down to the least
     * significant limb until a difference is found.
     *
     * @param left Left-hand BigInt operand.
     * @param right Right-hand BigInt operand.
     *
     * @return True if @p left is greater than or equal to @p right;
     *         otherwise, false.
     */
    QENTEM_NOINLINE friend bool operator>=(const BigInt &left, const BigInt &right) noexcept {
        return IsGreaterOrEqual(left, right);
    }

    /**
     * @brief Checks whether a BigInt value is greater than or equal to another.
     *
     * Compares the number of used limbs first. If the limb counts differ,
     * the value with more used limbs is considered greater. Otherwise, the
     * limbs are compared from the most significant limb down to the least
     * significant limb until a difference is found.
     *
     * @tparam BigInt_Left_T Type of the left-hand operand.
     * @tparam BigInt_Right_T Type of the right-hand operand.
     *
     * @return True if @p left is greater than or equal to @p right;
     *         otherwise, false.
     */
    template <typename BigInt_Left_T, typename BigInt_Right_T>
    QENTEM_NOINLINE static bool IsGreaterOrEqual(const BigInt_Left_T &left, const BigInt_Right_T &right) noexcept {
        if (left.Index() != right.Index()) {
            return (left.Index() > right.Index());
        }

        SizeT32 index = left.Index();

        while (index != 0) {
            if (left.Storage()[index] == right.Storage()[index]) {
                --index;
                continue;
            }

            return (left.Storage()[index] > right.Storage()[index]);
        }

        return (left.Storage()[index] >= right.Storage()[index]);
    }

    /**
     * @brief Compares BigInt with a limb-sized integer for equality.
     * @param left    The BigInt instance (left operand).
     * @param number The limb-sized integer value (right operand).
     * @return True if BigInt equals number and uses only a single limb.
     */
    QENTEM_INLINE friend bool operator==(const BigInt &left, const Number_T number) noexcept {
        // Only equal if BigInt fits in one limb and matches number.
        return ((left.index_ == 0) && (left.storage_[0] == number));
    }

    /**
     * @brief Compares a limb-sized integer with a BigInt for equality.
     * @param number The limb-sized integer value (left operand).
     * @param right    The BigInt instance (right operand).
     * @return True if number equals BigInt.
     */
    QENTEM_INLINE friend bool operator==(const Number_T number, const BigInt &right) noexcept {
        // Delegate to BigInt == number
        return (right == number);
    }

    /**
     * @brief Checks whether two BigInt values are equal.
     *
     * Compares the number of used limbs first. If the limb counts differ,
     * the values are considered unequal. Otherwise, all limbs are compared
     * from the most significant limb down to the least significant limb.
     *
     * @param left Left-hand BigInt operand.
     * @param right Right-hand BigInt operand.
     *
     * @return True if the values are equal; otherwise, false.
     */
    QENTEM_NOINLINE friend bool operator==(const BigInt &left, const BigInt &right) noexcept {
        return IsEqual(left, right);
    }

    /**
     * @brief Checks whether two BigInt values are equal.
     *
     * Compares the number of used limbs first. If the limb counts differ,
     * the values are considered unequal. Otherwise, all limbs are compared
     * from the most significant limb down to the least significant limb.
     *
     * @tparam BigInt_Left_T Type of the left-hand operand.
     * @tparam BigInt_Right_T Type of the right-hand operand.
     *
     * @return True if the values are equal; otherwise, false.
     */
    template <typename BigInt_Left_T, typename BigInt_Right_T>
    QENTEM_NOINLINE static bool IsEqual(const BigInt_Left_T &left, const BigInt_Right_T &right) noexcept {
        if (left.Index() != right.Index()) {
            return false;
        }

        SizeT32 index = left.Index();

        while (index != 0) {
            if (left.Storage()[index] != right.Storage()[index]) {
                return false;
            }

            --index;
        }

        return (left.Storage()[0] == right.Storage()[0]);
    }

    /**
     * @brief Compares BigInt with a limb-sized integer for inequality.
     * @param left    The BigInt instance (left operand).
     * @param number The limb-sized integer value (right operand).
     * @return True if BigInt is not equal to number or has more than one limb.
     */
    QENTEM_INLINE friend bool operator!=(const BigInt &left, const Number_T number) noexcept {
        // Not equal if higher limbs are used or value does not match number.
        return ((left.index_ != 0) || (left.storage_[0] != number));
    }

    /**
     * @brief Compares a limb-sized integer with a BigInt for inequality.
     * @param number The limb-sized integer value (left operand).
     * @param right    The BigInt instance (right operand).
     * @return True if number is not equal to BigInt.
     */
    QENTEM_INLINE friend bool operator!=(const Number_T number, const BigInt &right) noexcept {
        // Delegate to BigInt != number
        return (right != number);
    }

    /**
     * @brief Checks whether two BigInt values are not equal.
     *
     * Compares the number of used limbs first. If the limb counts differ,
     * the values are considered unequal. Otherwise, all limbs are compared
     * from the most significant limb down to the least significant limb.
     *
     * @param left Left-hand BigInt operand.
     * @param right Right-hand BigInt operand.
     *
     * @return True if the values are not equal; otherwise, false.
     */
    QENTEM_NOINLINE friend bool operator!=(const BigInt &left, const BigInt &right) noexcept {
        return IsNotEqual(left, right);
    }

    /**
     * @brief Checks whether two BigInt values are not equal.
     *
     * Compares the number of used limbs first. If the limb counts differ,
     * the values are considered unequal. Otherwise, all limbs are compared
     * from the most significant limb down to the least significant limb.
     *
     * @tparam BigInt_Left_T Type of the left-hand operand.
     * @tparam BigInt_Right_T Type of the right-hand operand.
     *
     * @return True if the values are not equal; otherwise, false.
     */
    template <typename BigInt_Left_T, typename BigInt_Right_T>
    QENTEM_NOINLINE static bool IsNotEqual(const BigInt_Left_T &left, const BigInt_Right_T &right) noexcept {
        if (left.Index() != right.Index()) {
            return true;
        }

        SizeT32 index = left.Index();

        while (index != 0) {
            if (left.Storage()[index] != right.Storage()[index]) {
                return true;
            }

            --index;
        }

        return (left.Storage()[index] != right.Storage()[index]);
    }

    /**
     * @brief Shifts this BigInt left by the specified number of bits.
     * @param number Number of bits to shift.
     */
    QENTEM_INLINE void operator<<=(const SizeT32 number) noexcept {
        ShiftLeft(number);
    }

    /**
     * @brief Shifts this BigInt right by the specified number of bits.
     * @param number Number of bits to shift.
     */
    QENTEM_INLINE void operator>>=(const SizeT32 number) noexcept {
        ShiftRight(number);
    }

    /**
     * @brief Bitwise OR assignment with a built-in integer.
     * @tparam N_Number_T Integer type; the supplied value must be nonnegative.
     * @param number Nonnegative integer value to OR with.
     */
    template <typename N_Number_T>
    QENTEM_INLINE void operator|=(const N_Number_T number) noexcept {
        doOperation<BigIntOperation::Or>(number);
    }

    /**
     * @brief ORs the overlapping active limbs of another BigInt into this value.
     *
     * Each limb in the overlapping active range is combined with bitwise OR.
     * Limbs in this object above the source's active range remain unchanged.
     * This function does not extend this object's active range when the source
     * has more active limbs; source limbs beyond this object's current active
     * index are therefore not copied into the result.
     *
     * @tparam BigInt_T Type of the source BigInt.
     * @param bint Source value whose overlapping limbs are ORed into this value.
     *
     * @note The operation modifies the current object.
     */
    template <typename BigInt_T>
    void Or(const BigInt_T &bint) noexcept {
        SizeT32 index = (Index() <= bint.Index() ? Index() : bint.Index());

        while (index > 0) {
            Storage()[index] |= bint.Storage()[index];
            --index;
        }

        Storage()[0] |= bint.Storage()[0];
    }

    /**
     * @brief Bitwise AND assignment with a built-in integer.
     * @tparam N_Number_T Integer type; the supplied value must be nonnegative.
     * @param number Nonnegative integer value to AND with.
     */
    template <typename N_Number_T>
    QENTEM_INLINE void operator&=(const N_Number_T number) noexcept {
        doOperation<BigIntOperation::And>(number);
    }

    /**
     * @brief Performs a bitwise AND operation with another BigInt type.
     *
     * Updates this BigInt in place by applying a bitwise AND between each
     * corresponding storage element of this object and @p bint.
     *
     * Any storage elements beyond the highest valid index of @p bint are cleared,
     * since they cannot contribute to the result. After the operation, leading
     * zero storage elements are removed by adjusting the internal index.
     *
     * @tparam BigInt_T A BigInt.
     * @param bint The value to AND with this BigInt.
     *
     * @note The operation modifies the current object.
     * @note The result is normalized by trimming leading zero storage elements.
     */
    template <typename BigInt_T>
    void And(const BigInt_T &bint) noexcept {
        SizeT32 index = (Index() <= bint.Index() ? Index() : bint.Index());

        while (index_ > index) {
            Storage()[index_] = 0;
            --index_;
        }

        while (index > 0) {
            Storage()[index] &= bint.Storage()[index];
            --index;
        }

        Storage()[0] &= bint.Storage()[0];

        while ((index_ > 0) && (Storage()[index_] == 0)) {
            --index_;
        }
    }

    /**
     * @brief Adds a built-in integer to this BigInt (in place).
     * @tparam N_Number_T Integer type; the supplied value must be nonnegative.
     * @param number Nonnegative integer value to add.
     */
    template <typename N_Number_T>
    QENTEM_INLINE void operator+=(const N_Number_T number) noexcept {
        doOperation<BigIntOperation::Add>(number);
    }

    /**
     * @brief Adds another BigInt to this BigInt.
     * @param bint The BigInt value to add.
     *
     * Equivalent to calling Add(const BigInt &).
     */
    QENTEM_INLINE void operator+=(const BigInt &bint) noexcept {
        Add(bint);
    }

    /**
     * @brief Subtracts a built-in integer from this BigInt (in place).
     * @tparam N_Number_T Integer type; the supplied value must be nonnegative.
     * @param number Nonnegative integer value to subtract.
     */
    template <typename N_Number_T>
    QENTEM_INLINE void operator-=(const N_Number_T number) noexcept {
        doOperation<BigIntOperation::Subtract>(number);
    }

    /**
     * @brief Subtracts another BigInt from this BigInt.
     * @param bint The BigInt value to subtract.
     *
     * Equivalent to calling Subtract(const BigInt &).
     */
    QENTEM_INLINE void operator-=(const BigInt &bint) noexcept {
        Subtract(bint);
    }

    /**
     * @brief Multiplies this BigInt by a limb-sized integer, in place.
     * @param number Multiplier.
     */
    QENTEM_INLINE void operator*=(const Number_T number) noexcept {
        Multiply(number);
    }

    /**
     * @brief Divides this BigInt by a limb-sized integer, in place.
     * @param number Nonzero divisor.
     * @pre @p number must not be zero.
     */
    QENTEM_INLINE void operator/=(const Number_T number) noexcept {
        Divide(number);
    }

    /**
     * @brief Adds a built-in integer value to this BigInt, starting at a given limb index.
     * @param[in] number Value to add.
     * @param[in] index Starting limb index (default: zero).
     *
     * Adds @p number at the selected limb and propagates carry toward higher
     * limbs. Carry beyond the final storage limb is discarded. The active
     * index is updated when the result extends the current value.
     *
     * @pre @p index must not exceed MaxIndex().
     */
    void Add(Number_T number, SizeT32 index = 0) noexcept {
        // Propagate the addition and any carry across limbs

#if defined(QENTEM_DEBUG) && !defined(_WIN32)
        if (index > MaxIndex()) {
            __builtin_trap();
        }
#endif

        do {
            const Number_T tmp = Storage()[index];
            Storage()[index] += number;

            // If no overflow occurred, addition is complete
            if ((Storage()[index] >= tmp) || (index == MaxIndex())) {
                break;
            }

            ++index;

            // Overflow occurred: set number to 1 to propagate carry
            number = Number_T{1};
        } while (true);

        // update the highest used limb index if necessary
        if ((index >= Index()) && (number != 0)) {
            while ((Storage()[index] == 0) && (index != 0)) {
                --index;
            }

            SetIndex(index);
        }
    }

    /**
     * @brief Adds another BigInt to this BigInt.
     * @param[in] bint Value to add.
     *
     * Adds corresponding limbs from least to most significant, then propagates
     * any remaining carry through the higher limbs.
     *
     * Carry beyond the fixed storage capacity is discarded. The active index
     * is normalized after the addition.
     */
    QENTEM_NOINLINE void Add(const BigInt &bint) noexcept {
        SizeT32  index = 0;
        Number_T carry = 0;

        do {
            Number_T      &left      = Storage()[index];
            const Number_T right     = bint.Storage()[index];
            const Number_T sum       = static_cast<Number_T>(left + right);
            Number_T       tmp_carry = static_cast<Number_T>(sum < left);

            left = static_cast<Number_T>(sum + carry);
            tmp_carry |= static_cast<Number_T>(left < sum);

            carry = tmp_carry;

            ++index;
        } while (index <= bint.Index());

        --index;

        while ((carry != 0) && (index < MaxIndex())) {
            ++index;
            ++Storage()[index];
            carry = static_cast<Number_T>(Storage()[index] == 0);
        }

        if (index > Index()) {
            SetIndex(index);
        }

        Normalize();
    }

    /**
     * @brief Adds another BigInt-like value to this BigInt.
     * @tparam BigInt_T Type of the source value.
     * @param[in] bint Value to add; its capacity may differ.
     *
     * Adds corresponding limbs up to this BigInt's storage capacity, then
     * propagates any remaining carry through the higher limbs.
     *
     * The source limb width must match this BigInt's limb width. Source limbs
     * beyond this BigInt's storage capacity and carry beyond its capacity
     * are discarded. The active index is normalized after the addition.
     */
    template <typename BigInt_T>
    QENTEM_NOINLINE void AddBigInt(const BigInt_T &bint) noexcept {
        static_assert(sizeof(typename BigInt_T::NumberType) == sizeof(Number_T));

        SizeT32  index = 0;
        Number_T carry = 0;

        do {
            Number_T      &left      = Storage()[index];
            const Number_T right     = bint.Storage()[index];
            const Number_T sum       = static_cast<Number_T>(left + right);
            Number_T       tmp_carry = static_cast<Number_T>(sum < left);

            left = static_cast<Number_T>(sum + carry);
            tmp_carry |= static_cast<Number_T>(left < sum);

            carry = tmp_carry;

            ++index;
        } while ((index <= bint.Index()) && (index <= MaxIndex()));

        --index;

        while ((carry != 0) && (index < MaxIndex())) {
            ++index;
            ++(Storage()[index]);
            carry = static_cast<Number_T>(Storage()[index] == 0);
        }

        if (index > Index()) {
            SetIndex(index);
        }

        Normalize();
    }

    /**
     * @brief Subtracts a built-in integer value from this BigInt, starting at a given limb index.
     * @param[in] number Value to subtract.
     * @param[in] index Starting limb index (default: zero).
     *
     * Subtracts @p number from the selected limb and propagates borrow toward
     * higher limbs. Underflow beyond the final storage limb wraps within the
     * fixed storage width. The active index is reduced when high limbs become
     * zero.
     *
     * @pre @p index must not exceed MaxIndex().
     */
    void Subtract(Number_T number, SizeT32 index = 0) noexcept {
#if defined(QENTEM_DEBUG) && !defined(_WIN32)
        if (index > MaxIndex()) {
            __builtin_trap();
        }
#endif

        // Propagate the subtraction and any borrow across limbs
        do {
            const Number_T tmp = storage_[index];
            storage_[index] -= number;

            // If no underflow occurred, subtraction is complete
            if (storage_[index] <= tmp) {
                break;
            }

            if (index == MaxIndex()) {
                index_ = MaxIndex();
                break;
            }

            ++index;

            // Underflow occurred: set number to 1 to propagate borrow
            number = Number_T{1};
        } while (true);

        // If borrow exceeded highest limb, set index_ to the max index

        // Otherwise, trim trailing zero limbs if any
        if (index >= index_) {
            while ((index_ != 0) && (storage_[index_] == 0)) {
                --index_;
            }
        }
    }

    /**
     * @brief Subtracts another BigInt from this BigInt.
     * @param[in] bint Value to subtract.
     *
     * Performs limb-by-limb subtraction from least to most significant,
     * propagating any remaining borrow through the higher limbs.
     *
     * If the subtraction underflows, the result wraps around within the
     * fixed storage width of this BigInt. The active index is normalized.
     */
    QENTEM_NOINLINE void Subtract(const BigInt &bint) noexcept {
        SizeT32  index  = 0;
        Number_T borrow = 0;

        do {
            Number_T      &left       = Storage()[index];
            const Number_T right      = bint.Storage()[index];
            const Number_T diff       = static_cast<Number_T>(left - right);
            Number_T       tmp_borrow = static_cast<Number_T>(diff > left);

            left = static_cast<Number_T>(diff - borrow);
            tmp_borrow |= static_cast<Number_T>(left > diff);

            borrow = tmp_borrow;

            ++index;
        } while (index <= bint.Index());

        --index;

        while ((borrow != 0) && (index < MaxIndex())) {
            ++index;

            Number_T      &left     = Storage()[index];
            const Number_T old_left = left;

            --left;
            borrow = static_cast<Number_T>(old_left == 0);
        }

        if (borrow != 0) {
            SetIndex(MaxIndex());
        } else if (index > Index()) {
            SetIndex(index);
        }

        Normalize();
    }

    /**
     * @brief Subtracts another BigInt-like value from this BigInt.
     * @tparam BigInt_T Type of the source value.
     * @param[in] bint Value to subtract; its capacity may differ.
     *
     * Subtracts corresponding limbs up to this BigInt's storage capacity,
     * then propagates any remaining borrow through the higher limbs.
     *
     * The source limb width must match this BigInt's limb width. Source limbs
     * beyond this BigInt's storage capacity are ignored. If the subtraction
     * underflows, the result wraps around within this BigInt's fixed storage
     * width. The active index is normalized.
     */
    template <typename BigInt_T>
    QENTEM_NOINLINE void SubtractBigInt(const BigInt_T &bint) noexcept {
        static_assert(sizeof(typename BigInt_T::NumberType) == sizeof(Number_T));

        SizeT32  index  = 0;
        Number_T borrow = 0;

        do {
            Number_T      &left       = Storage()[index];
            const Number_T right      = bint.Storage()[index];
            const Number_T diff       = static_cast<Number_T>(left - right);
            Number_T       tmp_borrow = static_cast<Number_T>(diff > left);

            left = static_cast<Number_T>(diff - borrow);
            tmp_borrow |= static_cast<Number_T>(left > diff);

            borrow = tmp_borrow;

            ++index;
        } while ((index <= bint.Index()) && (index <= MaxIndex()));

        --index;

        while ((borrow != 0) && (index < MaxIndex())) {
            ++index;

            Number_T      &left     = Storage()[index];
            const Number_T old_left = left;

            --left;
            borrow = static_cast<Number_T>(old_left == 0);
        }

        if (borrow != 0) {
            SetIndex(MaxIndex());
        } else if (index > Index()) {
            SetIndex(index);
        }

        Normalize();
    }

    /**
     * @brief Multiplies this BigInt by one limb value, in place.
     * @param[in] multiplier Limb-sized multiplier.
     *
     * Processes limbs from least to most significant. Each full limb product
     * is combined with the carry from the preceding limb before advancing,
     * avoiding a separate BigInt::Add() call for every partial product.
     * The 64-bit backend uses a fused multiply-and-carry sequence where the
     * target provides one; other limb widths use portable carry detection.
     * Bits beyond the fixed storage capacity are discarded.
     */
    void Multiply(Number_T multiplier) noexcept {
        const SizeT32 last_index = index_;
        Number_T      carry      = 0;
        SizeT32       index      = 0;

        do {
            if constexpr (BitWidth() == 64U) {
                carry = DoubleWidthArithmetic<Number_T, 64U>::MultiplyAdd(storage_[index], multiplier, carry);
            } else {
                const Number_T high =
                    DoubleWidthArithmetic<Number_T, BitWidth()>::Multiply(storage_[index], multiplier);
                const Number_T low = storage_[index];

                storage_[index] = static_cast<Number_T>(low + carry);
                carry           = static_cast<Number_T>(high + static_cast<Number_T>(storage_[index] < low));
            }

            ++index;
        } while (index <= last_index);

        if ((carry != 0) && (last_index < MaxIndex())) {
            index_           = (last_index + 1U);
            storage_[index_] = carry;
        } else {
            index_ = last_index;
        }

        Normalize();
    }

    /**
     * @brief Multiplies this BigInt by another BigInt and writes the product.
     *
     * Performs limb-wise long multiplication, accumulating each partial
     * product at destination offset @c i + j. The operand with fewer active
     * limbs is used as the outer loop to reduce loop overhead.
     *
     * The destination must have enough capacity for the complete product.
     * If it is too small, product limbs beyond its capacity are discarded.
     *
     * @tparam BigInt_T Type of the destination BigInt.
     * @param[out] result Receives the product and is cleared before calculation.
     * @param[in] bint Right-hand multiplicand.
     */
    template <typename BigInt_T>
    void Multiply(BigInt_T &result, const BigInt &bint) const noexcept {
        const Number_T *storage_a;
        const Number_T *storage_b;
        SizeT32         max_index_a;
        SizeT32         max_index_b;

        result.Clear();

        // Use a consistent operand ordering for the multiplication loops.
        if (Index() >= bint.Index()) {
            storage_a   = Storage();
            max_index_a = Index();

            storage_b   = bint.Storage();
            max_index_b = bint.Index();
        } else {
            storage_a   = bint.Storage();
            max_index_a = bint.Index();

            storage_b   = Storage();
            max_index_b = Index();
        }

        SizeT32 index_a = 0;
        while (index_a <= max_index_a) {
            SizeT32 index_b = 0;

            while (index_b <= max_index_b) {
                Number_T number_a = storage_a[index_a];

                const Number_T carry =
                    DoubleWidthArithmetic<Number_T, BitWidth()>::Multiply(number_a, storage_b[index_b]);

                SizeT32 current_index = (index_a + index_b);

                result.Add(number_a, current_index);
                ++current_index;

                if (current_index <= result.MaxIndex()) {
                    result.Add(carry, current_index);

                    ++index_b;

                    continue;
                }

                // Remaining products can only contribute to higher limbs,
                // which are outside the destination range.
                break;
            }

            ++index_a;
        }
    }

    /**
     * @brief Squares this BigInt and writes the result to another BigInt.
     *
     * Computes the diagonal products once and doubles each off-diagonal
     * product, using the symmetry @c a[i] * a[j] == a[j] * a[i]. For limb
     * base @c B = 2^BitWidth(), the result is:
     *
     * @code
     * sum(a[i] * a[i] * B^(2*i))
     *   + 2 * sum(a[i] * a[j] * B^(i+j)), for i > j
     * @endcode
     *
     * The destination must have enough capacity for the complete square.
     * Any result limbs beyond its capacity are discarded.
     *
     * @tparam BigInt_T Type of the destination BigInt.
     * @param[out] result Receives the square and is cleared before calculation.
     */
    template <typename BigInt_T>
    void Square(BigInt_T &result) const noexcept {
        const SizeT32 max_index = Index();
        SizeT32       index_a   = 0;

        result.Clear();

        while (index_a <= max_index) {
            Number_T       number_a = storage_[index_a];
            const Number_T carry    = DoubleWidthArithmetic<Number_T, BitWidth()>::Square(number_a);

            SizeT32 diag_index = (index_a << 1U);

            if (diag_index <= result.MaxIndex()) {
                // Diagonal term: a[i]² at offset (2 * i).
                result.Add(number_a, diag_index);
                ++diag_index;

                if (diag_index <= result.MaxIndex()) {
                    result.Add(carry, diag_index);
                }
            }

            if (diag_index <= result.MaxIndex()) {
                SizeT32 index_b = (index_a + 1U);

                while (index_b <= max_index) {
                    number_a = storage_[index_a];

                    const Number_T cross_carry =
                        DoubleWidthArithmetic<Number_T, BitWidth()>::Multiply(number_a, storage_[index_b]);

                    SizeT32 current_index = (index_a + index_b);
                    // Off-diagonal term added twice: 2 * a[i] * a[j] at offset (i + j).

                    if (current_index <= result.MaxIndex()) {
                        result.Add(number_a, current_index);
                        result.Add(number_a, current_index);

                        ++current_index;

                        if (current_index <= result.MaxIndex()) {
                            result.Add(cross_carry, current_index);
                            result.Add(cross_carry, current_index);
                            ++index_b;
                            continue;
                        }
                    }

                    // Remaining products can only contribute to higher limbs,
                    // which are outside the destination range.
                    break;
                }
            }

            ++index_a;
        }
    }

    /**
     * @brief Divides this BigInt by one limb value, in place.
     *
     * Performs long division from the most-significant active limb to the
     * least-significant limb. The quotient replaces the current value and
     * the final remainder is returned.
     *
     * @param divisor Nonzero limb-sized divisor.
     * @return Remainder of the division; always less than @p divisor.
     *
     * @pre @p divisor must not be zero.
     */
    Number_T Divide(const Number_T divisor) noexcept {
        // Start from the highest limb
        const SizeT32  initial_shift = ((BitWidth() - 1U) - Platform::FindLastBit(divisor));
        SizeT32        index         = index_;
        const Number_T tmp           = storage_[index_];

        // Divide the highest limb and get the initial remainder
        storage_[index_]   = (tmp / divisor);
        Number_T remainder = (tmp % divisor);

        // Process all lower limbs, propagating remainder as needed
        while (index != 0) {
            --index;
            DoubleWidthArithmetic<Number_T, BitWidth()>::Divide(remainder, storage_[index], divisor, initial_shift);
        }

        // Update the number of used limbs if highest limb is now zero
        index_ -= static_cast<SizeT32>((index_ != 0) && (storage_[index_] == 0));

        // Return the final remainder
        return remainder;
    }

    /**
     * @brief Divides this BigInt by another BigInt, producing a quotient and remainder.
     *
     * The original value is divided by @p divisor. The quotient replaces the
     * current value and the remainder is written to the output parameter.
     *
     * @param[out] remainder Receives the remainder; its previous value is discarded.
     * @param[in] divisor Nonzero divisor.
     *
     * @note The current BigInt is modified and becomes the quotient.
     * @note The destination type of @p remainder must be large enough for the
     *       remainder value.
     * @pre @p divisor must not be zero.
     * @post If the original dividend is @c n and the divisor is @c d, then
     *       @c n == quotient * d + remainder and @c remainder < d.
     *
     * @par Special cases
     * - If the dividend is smaller than the divisor, the quotient is zero
     *   and the remainder is the original dividend.
     * - If the dividend equals the divisor, the quotient is one and the
     *   remainder is zero.
     */
    template <typename BigInt_Remainder_T, typename BigInt_Divisor_T>
    void Divide(BigInt_Remainder_T &remainder, const BigInt_Divisor_T &divisor) noexcept {
        if (IsLess(divisor, *this)) {
            BigInt dividend{*this};
            BigInt residual{};

            BigInt_Remainder_T &estimate{remainder};

            BigInt<Number_T, TotalBitWidth() + BitWidth()> product{};

            SizeT32 divisor_highest_bit  = Platform::FindLastBit(divisor.Storage()[divisor.Index()]);
            bool divisor_is_power_of_two = (divisor.Storage()[divisor.Index()] == (Number_T{1} << divisor_highest_bit));
            bool undershot               = true;

            if (divisor_is_power_of_two) {
                residual.SetIndex(divisor.Index());
                residual.Storage()[divisor.Index()] = divisor.Storage()[divisor.Index()];

                divisor_is_power_of_two = IsEqual(residual, divisor);
            }

            estimate.Copy(*this);
            residual.Copy(*this);

            Clear();

            while (true) {
                SizeT32 current_highest_bit = estimate.FindLastBit();
                estimate.ShiftRight(divisor.Index() * divisor.BitWidth());

                if (!divisor_is_power_of_two) {
                    estimate.Divide(divisor.Storage()[divisor.Index()]);
                } else {
                    estimate.ShiftRight(divisor_highest_bit);
                }

                estimate.Multiply(product, divisor);

                const SizeT32 product_highest_bit = product.FindLastBit();

                if (product_highest_bit < current_highest_bit) {
                    current_highest_bit -= product_highest_bit;

                    estimate <<= current_highest_bit;
                    product <<= current_highest_bit;
                }

                if (undershot) {
                    AddBigInt(estimate);
                } else {
                    SubtractBigInt(estimate);
                }

                if (IsGreaterOrEqual(residual, product)) {
                    residual.SubtractBigInt(product);

                    // if (IsLess(residual, divisor)) {
                    if (!undershot && residual.IsNotZero()) {
                        *this -= Number_T{1};
                    }

                    break;
                    // }

                    // estimate.Copy(residual);
                    // undershot = true;
                }
                // else {
                product.SubtractBigInt(residual);

                if (IsLess(product, divisor)) {
                    if (undershot) {
                        *this -= Number_T{1};
                    }

                    break;
                }

                estimate.Copy(product);
                residual.Copy(product);
                undershot = !undershot;
                //  }
            }

            remainder.Copy(dividend);
            Multiply(product, divisor);
            remainder.SubtractBigInt(product);
        } else if (IsEqual(*this, divisor)) {
            remainder.Clear();
            Clear();
            Storage()[0] = Number_T{1};
        } else {
            remainder.Copy(*this);
            Clear();
        }
    }

    /**
     * @brief Computes the Barrett reciprocal for a nonzero modulus.
     *
     * Computes @c mu = floor(B^(2k) / modulus), where @c B is the limb base
     * ( @c 2^BitWidth() ) and @c k is the number of active modulus limbs.
     * The reciprocal can then be reused by Barrett reductions for that same
     * modulus.
     *
     * @param[out] mu Receives the computed reciprocal.
     * @param[in] modulus Nonzero modulus used to compute the reciprocal.
     * @pre @p modulus must not be zero.
     */
    static void ComputeBarrettMu(BigInt &mu, const BigInt &modulus) noexcept {
        using BiggerBigInt = BigInt<Number_T, (TotalBitWidth() * 2U)>;

        BiggerBigInt remainder{};
        BiggerBigInt numerator{};
        BiggerBigInt expanded_modulus{};

        expanded_modulus.Copy(modulus);

        const SizeT32 index = ((modulus.Index() + 1U) * 2U);

        numerator.SetIndex(index);
        numerator.Storage()[index] = Number_T{1};
        numerator.Divide(remainder, expanded_modulus);

        mu.Copy(numerator);
    }

    /**
     * @brief Reduces the current value modulo a modulus using Barrett reduction.
     *
     * The current value is replaced with its remainder modulo @p modulus.
     * The reciprocal must have been computed for that same modulus by
     * ComputeBarrettMu().
     *
     * @code
     * BigInt mu{};
     * BigInt::ComputeBarrettMu(mu, modulus);
     * value.ReduceBarrett(modulus, mu);
     * @endcode
     *
     * Let @c b = 2^BitWidth() and let @c k be the number of active limbs in
     * the modulus. The reduction uses:
     *
     * @code
     * q1 = floor(x / b^(k - 1))
     * q2 = q1 * mu
     * q3 = floor(q2 / b^(k + 1))
     * r1 = x mod b^(k + 1)
     * r2 = (q3 * modulus) mod b^(k + 1)
     * r  = r1 - r2
     *
     * if (r < 0) r += b^(k + 1)
     * while (r >= modulus) r -= modulus
     * @endcode
     *
     * @param[in] modulus Nonzero modulus used for the reduction.
     * @param[in] mu Precomputed Barrett reciprocal for exactly this modulus.
     *
     * @pre @p modulus must not be zero.
     * @pre @p mu must be the reciprocal computed for @p modulus.
     * @pre The input value must be less than @c b^(2k), where @c b is the
     *      limb base and @c k is the number of active modulus limbs.
     */
    template <typename BigInt_T>
    void ReduceBarrett(const BigInt_T &modulus, const BigInt_T &mu) noexcept {
        if (IsGreater(*this, modulus)) {
            using BiggerBigInt = BigInt<Number_T, (TotalBitWidth() + BitWidth())>;
            // using BiggerBigInt = BigInt<Number_T, (TotalBitWidth() * 2U)>;

            BigInt        q1{};
            BiggerBigInt  q2{};
            BigInt       &r1{q1};
            BiggerBigInt &r2{q2};
            BigInt        b_k{};

            const SizeT32 k    = (modulus.Index() + 1U);
            const SizeT32 k_p1 = (k + 1U);

            b_k.SetIndex(k_p1);
            b_k.Storage()[k_p1] = Number_T{1};
            b_k.Subtract(Number_T{1});

            // q1.Copy(*this);
            // q1.ShiftRight(modulus.Index() * BitWidth());
            q1.CopyRange(*this, modulus.Index(), ((Index() + 1) - modulus.Index()));

            q1.Multiply(q2, mu);
            q2.ShiftRight(k_p1 * BitWidth());

            r1.Copy(*this);
            r1.And(b_k);

            Copy(q2); // q2.Multiply(r2, modulus);
            Multiply(q2, modulus);
            // &r2 = q2
            r2.And(b_k);

            if (IsGreaterOrEqual(r1, r2)) {
                r1.SubtractBigInt(r2);
                Copy(r1);
            } else {
                b_k.Clear();
                b_k.SetIndex(k_p1);
                b_k.Storage()[k_p1] = Number_T{1};

                r2.SubtractBigInt(r1);
                b_k.SubtractBigInt(r2);
                Copy(b_k);
            }

            while (IsGreaterOrEqual(*this, modulus)) {
                SubtractBigInt(modulus);
            }
        } else if (IsEqual(*this, modulus)) {
            *this = Number_T{0};
        }
    }

    /**
     * @brief Computes modular exponentiation using Barrett reduction.
     *
     * Replaces the current value with:
     *
     *     this = (this^exponent) mod modulus
     *
     * The exponent is processed using the binary square-and-multiply algorithm.
     * All modular reductions are performed using Barrett reduction. A Barrett
     * reciprocal is computed once from the supplied modulus and reused
     * throughout the exponentiation, avoiding repeated division operations and
     * keeping all arithmetic within the modular domain.
     *
     * @param[in,out] exponent Exponent, consumed by repeated right shifts.
     * @param[in] modulus Nonzero modulus used for reduction.
     *
     * @note The current value is the base and is replaced by the result.
     * @note A zero exponent leaves the current value set to one; no final
     *       reduction is performed in that case.
     * @note Barrett reduction requires:
     *
     *           0 ≤ x < b^(2k)
     *
     *       where b is the limb base and k is the number of limbs in the
     *       modulus.
     *
     * @pre @p modulus must not be zero.
     * @warning The exponent is consumed during processing. Copy it first if
     *          its original value must be preserved.
     */
    void ModExpBarrett(BigInt &exponent, const BigInt &modulus) {
        // using BiggerBigInt = BigInt<Number_T, (TotalBitWidth() + BitWidth())>;
        using BiggerBigInt = BigInt<Number_T, (TotalBitWidth() * 2U)>;

        BiggerBigInt base{};

        base.Copy(*this);
        *this = Number_T{1}; // result

        if (exponent.IsNotZero()) {
            BiggerBigInt product{};

            BigInt mu{};
            ComputeBarrettMu(mu, modulus);

            // base = base % modulus;
            base.ReduceBarrett(modulus, mu);

            while (true) {
                if ((exponent.Storage()[0] & Number_T{1}) != 0) {
                    // result = (result * base) % modulus;
                    Multiply(product, base); // product = result * base

                    product.ReduceBarrett(modulus, mu); // result  = product % modulus
                    Copy(product);
                }

                if (exponent != Number_T{1}) {
                    exponent.ShiftRight(1U);

                    // base = (base * base) % modulus;
                    base.Square(product); // product = (base * base)

                    product.ReduceBarrett(modulus, mu); // base = product % modulus
                    base.Copy(product);

                    continue;
                }

                break;
            }
        }
    }

    /**
     * @brief Computes modular exponentiation.
     *
     * Replaces the current value with:
     *
     *     this = (this^exponent) mod modulus
     *
     * The exponent is processed using the binary square-and-multiply algorithm.
     * Intermediate multiplication results are reduced modulo the supplied
     * modulus to keep all operations within the modular domain. A temporary
     * wider BigInt type is used internally to hold multiplication results
     * prior to reduction.
     *
     * @param[in,out] exponent Exponent, consumed by repeated right shifts.
     * @param[in] modulus Nonzero modulus used for reduction.
     *
     * @note The current value is the base and is replaced by the result.
     * @note A zero exponent leaves the current value set to one; no final
     *       reduction is performed in that case.
     * @pre @p modulus must not be zero.
     * @warning The exponent is consumed during processing. Copy it first if
     *          its original value must be preserved.
     */
    void ModExp(BigInt &exponent, const BigInt &modulus) noexcept {
        // using BiggerBigInt = BigInt<Number_T, (TotalBitWidth() + BitWidth())>;
        using BiggerBigInt = BigInt<Number_T, (TotalBitWidth() * 2U)>;

        BiggerBigInt base{};

        base.Copy(*this);
        *this = Number_T{1}; // result

        if (exponent.IsNotZero()) {
            BiggerBigInt product{};
            BiggerBigInt remainder{};

            // base = base % modulus;
            base.Divide(remainder, modulus);
            base.Copy(remainder);

            while (true) {
                if ((exponent.Storage()[0] & Number_T{1}) != 0) {
                    // result = (result * base) % modulus;
                    Multiply(product, base);            // product = result * base
                    product.Divide(remainder, modulus); // result  = product % modulus
                    Copy(remainder);
                }

                if (exponent != Number_T{1}) {
                    exponent.ShiftRight(1U);

                    // base = (base * base) % modulus;
                    base.Square(product); // product = (base * base)

                    product.Divide(base, modulus); // base = product % modulus

                    continue;
                }

                break;
            }
        }
    }

    /**
     * @brief Computes modular multiplication.
     *
     * Replaces the current value with:
     *
     *     this = (this * right) mod modulus
     *
     * A temporary wider BigInt type is used internally to hold the
     * multiplication result before modular reduction.
     *
     * @param[in] right Right-hand multiplicand.
     * @param[in] modulus Nonzero modulus used for reduction.
     *
     * @pre @p modulus must not be zero.
     */
    void ModMul(const BigInt &right, const BigInt &modulus) noexcept {
        using BiggerBigInt = BigInt<Number_T, (TotalBitWidth() * 2U)>;
        BiggerBigInt product{};
        BiggerBigInt remainder{};

        Multiply(product, right);

        product.Divide(remainder, modulus);

        Copy(remainder);
    }

    /**
     * @brief Computes modular multiplication using Barrett reduction.
     *
     * Replaces the current value with:
     *
     *     this = (this * right) mod modulus
     *
     * The multiplication is performed using a temporary wider BigInt type
     * to preserve the full product before reduction.
     *
     * @param[in] right Right-hand multiplicand.
     * @param[in] modulus Nonzero modulus used for reduction.
     * @param[in] mu Barrett reciprocal computed for exactly this modulus.
     *
     * @pre @p modulus must not be zero.
     * @pre @p mu must correspond to @p modulus.
     * @pre The full product must be less than @c b^(2k), where @c b is the
     *      limb base and @c k is the number of active modulus limbs.
     */
    void ModMulBarrett(const BigInt &right, const BigInt &modulus, const BigInt &mu) noexcept {
        using BiggerBigInt = BigInt<Number_T, (TotalBitWidth() * 2U)>;
        BiggerBigInt product{};

        Multiply(product, right);

        product.ReduceBarrett(modulus, mu);

        Copy(product);
    }

    /**
     * @brief Computes the greatest common divisor (GCD) using the Euclidean algorithm.
     *
     * Repeatedly applies:
     *
     * @code
     * remainder = a % b;
     * a = b;
     * b = remainder;
     * @endcode
     *
     * until the right-hand operand becomes zero. At that point, the current
     * value contains the greatest common divisor of the original operands.
     *
     * @param[out] remainder Scratch BigInt for intermediate remainders. Its
     *                       previous value is overwritten.
     * @param[in,out] right Second operand; replaced by successive remainders.
     *
     * @note The current value and @p right are modified. On completion, the
     *       current value contains the GCD and @p right is zero.
     */
    void GCD(BigInt &remainder, BigInt &right) noexcept {
        // Iterative Euclidean algorithm.

        // tmp = a % b;
        // a    = b;
        // b    = tmp;

        remainder.Clear();

        while (right.IsNotZero()) {
            Divide(remainder, right);

            Copy(right);
            right.Copy(remainder);
        }
    }

    /**
     * @brief Computes the greatest common divisor (GCD) using the Euclidean algorithm.
     *
     * A temporary remainder value is allocated internally.
     *
     * @param[in,out] right Right-hand operand; replaced by successive
     *                      remainders during the computation.
     *
     * @note On completion, the current value contains the GCD and @p right
     *       is zero.
     */
    void GCD(BigInt &right) noexcept {
        BigInt remainder{};

        GCD(remainder, right);
    }

    /**
     * @brief Computes the least common multiple (LCM).
     *
     * Computes:
     *
     * @code
     * lcm(a, b) = (a * b) / gcd(a, b)
     * @endcode
     *
     * A temporary wider BigInt is used to preserve the full multiplication
     * result before division.
     *
     * @param[in,out] right Right-hand operand. It is consumed by the GCD
     *                      calculation when the current value is nonzero.
     *
     * @note If the current value is nonzero, both operands are modified, the
     *       current value becomes the LCM, and @p right becomes zero.
     * @note If the current value is zero, this function returns without
     *       modifying @p right; the current value remains zero.
     */
    void LCM(BigInt &right) noexcept {
        using BiggerBigInt = BigInt<Number_T, (TotalBitWidth() * 2U)>;

        BiggerBigInt product{};
        BigInt       remainder{};

        if (IsNotZero()) {
            // (a * b) / GCD(a, b).
            Multiply(product, right);

            GCD(remainder, right);

            remainder.Clear();
            product.Divide(remainder, *this);

            Copy(product);
        }
    }

    /**
     * @brief Computes the modular multiplicative inverse of this value.
     *
     * Computes a value x such that:
     *
     * @code
     * (*this * x) mod modulus = 1
     * @endcode
     *
     * using the Extended Euclidean Algorithm.
     *
     * If an inverse exists, the current value is replaced with the modular
     * inverse in the range [0, modulus).
     *
     * The inverse exists only when:
     *
     * @code
     * gcd(*this, modulus) = 1
     * @endcode
     *
     * @param modulus Modulus used for the modular inverse computation.
     *
     * @return true if a modular inverse exists and the current value was
     *         replaced with it; otherwise false.
     *
     * @note This function operates in-place.
     *
     * @note On success, the current value contains the modular inverse.
     *
     * @note For a nonzero modulus, if no inverse exists, the current value is
     *       left containing the GCD of the original value and the modulus.
     * @note If the modulus is zero, the function returns false without
     *       attempting the computation.
     *
     * @pre @p modulus must be nonzero for an inverse to be defined.
     * @note An inverse exists exactly when the original value and modulus
     *       are coprime.
     */
    bool ModInverse(const BigInt &modulus) noexcept {
        using BiggerBigInt = BigInt<Number_T, (TotalBitWidth() * 2U)>;

        BiggerBigInt product{};
        BigInt       quotient{};
        BigInt       mod{modulus};
        BigInt       remainder{};

        SignedBigInt<BigInt> tmp{Number_T{0}, false};

        SignedBigInt<BigInt> x0{Number_T{1}, false};
        SignedBigInt<BigInt> x1{Number_T{0}, false};

        if (modulus.IsNotZero()) {
            while (mod.IsNotZero()) {
                quotient.Copy(*this);
                quotient.Divide(remainder, mod);

                Copy(mod);
                mod.Copy(remainder);

                quotient.Multiply(product, x1.Value);

                tmp.Value.Copy(x1.Value);
                tmp.Negative = x1.Negative;

                if (x1.Negative != x0.Negative) {
                    x1.Value.Copy(product);
                    x1.Value.AddBigInt(x0.Value);
                    x1.Negative = x0.Negative;
                } else if (IsLess(x0.Value, product)) {
                    product.SubtractBigInt(x0.Value);
                    x1.Value.Copy(product);
                    x1.Negative = !(x1.Negative);
                } else if (IsNotEqual(x0.Value, product)) {
                    x1.Value.Copy(x0.Value);
                    x1.Value.SubtractBigInt(product);
                }
                // else {
                //     // Unreachable
                //     x1.Value.Clear();
                //     x1.Negative = false;
                // }

                x0.Value.Copy(tmp.Value);
                x0.Negative = tmp.Negative;
            }

            if (*this == Number_T{1}) {
                if (x0.Negative) {
                    // 0 < |x0| < modulus
                    Copy(modulus);
                    SubtractBigInt(x0.Value);
                } else {
                    Copy(x0.Value);
                }

                return true;
            }
        }

        return false;
    }

    /**
     * @brief Computes the extended greatest common divisor (Extended GCD).
     *
     * Applies the Extended Euclidean Algorithm to compute the greatest common
     * divisor of the current value and @p right while also producing the
     * corresponding Bézout coefficients.
     *
     * Given the original input values:
     *
     * @code
     * a = original value of *this
     * b = original value of right
     * @endcode
     *
     * the function computes coefficients @p X and @p Y such that:
     *
     * @code
     * a * X + b * Y = gcd(a, b)
     * @endcode
     *
     * Since BigInt stores only unsigned magnitudes, the Bézout coefficients are
     * returned through SignedBigInt objects containing a magnitude and a sign flag.
     *
     * Internally, the algorithm maintains the coefficient sequences:
     *
     * @code
     * (s0, s1) = (1, 0)
     * (t0, t1) = (0, 1)
     * @endcode
     *
     * and repeatedly performs:
     *
     * @code
     * q = a / b
     *
     * (a, b)   = (b, a % b)
     * (s0, s1) = (s1, s0 - q * s1)
     * (t0, t1) = (t1, t0 - q * t1)
     * @endcode
     *
     * until the second operand becomes zero.
     *
     * A wider temporary BigInt type is used internally to accommodate
     * intermediate products generated while evaluating:
     *
     * @code
     * q * s1
     * q * t1
     * @endcode
     *
     * Upon completion:
     *
     * @code
     * (*this) = gcd(a, b)
     * right   = 0
     * X       = s0
     * Y       = t0
     * @endcode
     *
     * and the Bézout identity holds:
     *
     * @code
     * a * X + b * Y = gcd(a, b)
     * @endcode
     *
     * @param[in,out] right Right-hand operand; replaced by successive
     *                      remainders and zeroed on completion.
     * @param[out] X Receives the signed Bézout coefficient for the original
     *               value of the current object.
     * @param[out] Y Receives the signed Bézout coefficient for the original
     *               value of @p right.
     *
     * @note Both operands are modified.
     *
     * @note The Bézout coefficients correspond to the original input values,
     *       not the modified values remaining after the function returns.
     *
     * @note The current value becomes the computed GCD.
     *
     * @note The returned coefficients may be negative.
     *
     * @post
     * @code
     * right == 0
     * (*this) == gcd(a, b)
     *
     * a * X + b * Y == (*this)
     * @endcode
     *
     * @warning If both input values are zero, the GCD is mathematically
     *          undefined. The function returns:
     *
     * @code
     * gcd = 0
     * X   = 1
     * Y   = 0
     * @endcode
     *
     *          This result follows the algorithm's initialization state and
     *          does not represent a unique mathematical solution.
     */
    void ExtendedGCD(BigInt &right, SignedBigInt<BigInt> &X, SignedBigInt<BigInt> &Y) noexcept {
        using BiggerBigInt = BigInt<Number_T, (TotalBitWidth() * 2U)>;

        BiggerBigInt product{};
        BigInt       quotient{};
        BigInt       remainder{};

        SignedBigInt<BigInt> tmp{Number_T{0}, false};

        SignedBigInt<BigInt> &s0{X};
        SignedBigInt<BigInt>  s1{Number_T{0}, false};

        SignedBigInt<BigInt> &t0{Y};
        SignedBigInt<BigInt>  t1{Number_T{1}, false};

        s0.Value    = Number_T{1};
        s0.Negative = false;
        t0.Value    = Number_T{0};
        t0.Negative = false;

        while (right.IsNotZero()) {
            // q = a / b
            quotient.Copy(*this);
            quotient.Divide(remainder, right);

            // (a,b) = (b, a%b)
            Copy(right);
            right.Copy(remainder);

            // tmp_s = s1;
            // s1    = s0 - quotient * s1;
            // s0    = tmp_s;

            // (s0,s1) = (s1, s0 - q*s1)
            quotient.Multiply(product, s1.Value);

            tmp.Value.Copy(s1.Value);
            tmp.Negative = s1.Negative;

            //  s0 - p
            if (s1.Negative != s0.Negative) {
                s1.Value.Copy(product);
                s1.Value.AddBigInt(s0.Value);
                s1.Negative = s0.Negative;
            } else if (IsLess(s0.Value, product)) {
                product.SubtractBigInt(s0.Value);
                s1.Value.Copy(product);
                s1.Negative = !(s1.Negative);
            } else if (IsNotEqual(s0.Value, product)) {
                s1.Value.Copy(s0.Value);
                s1.Value.SubtractBigInt(product);
            }
            // else {
            //     // Unreachable
            //     s1.Value.Clear();
            //     s1.Negative = false;
            // }

            s0.Value.Copy(tmp.Value);
            s0.Negative = tmp.Negative;

            // (t0,t1) = (t1, t0 - q*t1)
            quotient.Multiply(product, t1.Value);

            tmp.Value.Copy(t1.Value);
            tmp.Negative = t1.Negative;

            //  t0 - p
            if (t1.Negative != t0.Negative) {
                t1.Value.Copy(product);
                t1.Value.AddBigInt(t0.Value);
                t1.Negative = t0.Negative;
            } else if (IsLess(t0.Value, product)) {
                product.SubtractBigInt(t0.Value);
                t1.Value.Copy(product);
                t1.Negative = !(t1.Negative);
            } else if (IsNotEqual(t0.Value, product)) {
                t1.Value.Copy(t0.Value);
                t1.Value.SubtractBigInt(product);
            } else {
                t1.Value.Clear();
                t1.Negative = false;
            }

            t0.Value.Copy(tmp.Value);
            t0.Negative = tmp.Negative;
        }
    }

    /**
     * @brief Shifts this BigInt right by a specified number of bits.
     * @param offset Number of bit positions to shift.
     *
     * Bits move toward the least-significant end. Bits shifted out of the
     * value are discarded, and unused high zero limbs are removed.
     */
    void ShiftRight(SizeT32 offset) noexcept {
        // If shifting more than one limb, move limb contents down
        if (offset >= BitWidth()) {
            SizeT32 move = (offset / BitWidth()); // Number of limbs to shift
            offset -= (move * BitWidth());        // Remaining bits to shift within a limb

            if (move <= index_) {
                // Move remaining limbs down
                SizeT32 index = 0;
                SizeT32 next  = (index + move);

                do {
                    storage_[index] = storage_[next];
                    ++index;
                    ++next;
                } while (next <= index_);

                // Zero out shifted-off high limbs
                do {
                    storage_[index_] = 0;
                    --index_;
                    --move;
                } while (move != 0);
            } else {
                // If shifting more limbs than currently used, result is zero
                Clear();
                return;
            }
        }

        // If any remaining bits to shift, do a partial shift in each limb
        if (offset != 0) {
            SizeT32       index      = 0;
            const SizeT32 shift_size = (BitWidth() - offset);

            // Shift first limb
            storage_[0] >>= offset;

            // For each following limb, shift in bits from higher limb
            while (index < index_) {
                storage_[index] |= (storage_[index + 1U] << shift_size);
                ++index;
                storage_[index] >>= offset;
            }

            // Trim highest limb if it became zero
            index_ -= (SizeT32((index_ != 0) && (storage_[index_] == 0)));
        }
    }

    /**
     * @brief Shifts this BigInt left by a specified number of bits.
     * @param offset Number of bit positions to shift.
     *
     * Bits move toward the most-significant end. The active limb range grows
     * when capacity is available. Bits shifted beyond the fixed storage
     * capacity are discarded; the result becomes zero only when all set bits
     * are shifted out of the available range.
     */
    void ShiftLeft(SizeT32 offset) noexcept {
        // If shifting by one or more full limbs, move the data up
        if (offset >= BitWidth()) {
            SizeT32 move = (offset / BitWidth()); // Number of limbs to shift
            offset -= (move * BitWidth());        // Remaining bits to shift within a limb

            SizeT32 index = index_;
            index += move;

            // If the shift would exceed storage, clear the value
            if (index > MaxIndex()) {
                const SizeT32 diff = (index - MaxIndex());

                if (diff <= index_) {
                    index_ -= diff;
                    index = MaxIndex();
                } else {
                    Clear();
                    return;
                }
            }

            // Move each limb up by 'move' positions, starting from the top
            storage_[index_ + move] = storage_[index_];

            while (index_ != 0) {
                --index_;
                storage_[index_ + move] = storage_[index_];
            }

            // Zero out the new lower limbs
            do {
                --move;
                storage_[move] = 0;
            } while (move != 0);

            // Update the highest used limb index
            while ((storage_[index] == 0) && (index != 0)) {
                --index;
            }

            index_ = index;
        }

        // If any remaining bits to shift, do a partial shift in each limb
        if (offset != 0) {
            SizeT32        index      = index_;
            const SizeT32  shift_size = (BitWidth() - offset);
            const Number_T carry      = (storage_[index] >> shift_size);

            // Shift the highest limb left
            storage_[index] <<= offset;

            // If carry bits spilled over, extend limb count and add carry
            if (index_ != MaxIndex() && (carry != 0)) {
                ++index_;
                storage_[index_] = 0;
                storage_[index_] |= carry;
            }

            // For each lower limb, propagate bits from the lower limb up
            while (index != 0) {
                storage_[index] |= (storage_[index - 1U] >> shift_size);
                --index;
                storage_[index] <<= offset;
            }
        }
    }

    /**
     * @brief Finds the index of the least significant set bit.
     * @return The bit position of the least significant set bit (starting from 0).
     *
     * @note This function requires the value to be non-zero.
     */
    QENTEM_INLINE SizeT32 FindFirstBit() const noexcept {
        SizeT32 index = 0;

        // Skip zero limbs from the least significant end
        while ((storage_[index] == 0) && (index < index_)) {
            ++index;
        }

        // Use a platform-specific method to find the least significant set bit
        // within the first non-zero limb
        return (Platform::FindFirstBit(storage_[index]) + (index * BitWidth()));
    }

    /**
     * @brief Finds the bit index of the most-significant set bit.
     * @return Zero-based position of the highest set bit.
     *
     * Uses the highest active limb to determine the bit position.
     * @pre The BigInt value must be nonzero.
     */
    QENTEM_INLINE SizeT32 FindLastBit() const noexcept {
        // Bit index is (limb index * bits per limb) + offset within limb
        return (Platform::FindLastBit(storage_[index_]) + SizeT32(index_ * BitWidth()));
    }

    /**
     * @brief Normalizes the BigInt by updating the highest active limb index.
     *
     * Removes leading zero limbs from the most significant end and ensures
     * index_ points to the highest non-zero limb. A zero value is represented
     * with index_ equal to 0.
     */
    QENTEM_INLINE void Normalize() noexcept {
        while ((storage_[index_] == 0) && (index_ > 0)) {
            --index_;
        }
    }

    ////////////////////////////////////////////////////
    /**
     * @brief Returns the value of the least significant limb as a built-in integer.
     * @return The lowest limb value.
     *
     * This does not convert the full BigInt to a built-in type; it just returns storage_[0].
     */
    QENTEM_INLINE Number_T Number() const noexcept {
        return storage_[0];
    }

    /**
     * @brief Sets this BigInt to zero.
     *
     * Clears the previously active limbs and resets the active index to zero.
     * Storage above the previous active range is not required to be cleared.
     */
    QENTEM_INLINE void Clear() noexcept {
        // Zero out all used limbs from highest down to zero
        while (index_ != 0) {
            storage_[index_] = 0;
            --index_;
        }

        storage_[0] = 0;
    }

    /**
     * @brief Returns the current highest limb index in use.
     * @return The highest non-zero limb index.
     */
    QENTEM_INLINE SizeT32 Index() const noexcept {
        return index_;
    }

    /**
     * @brief Returns the maximum valid limb index for this BigInt.
     * @return The maximum index into the storage array.
     *
     * Calculated as (TotalBitWidth / bits per limb) - 1.
     */
    QENTEM_INLINE static constexpr SizeT32 MaxIndex() noexcept {
        return ((TotalBitWidth() / BitWidth()) - 1U);
    }

    /**
     * @brief Returns the number of bits in each limb.
     * @return Bits per limb (e.g., 64 for uint64_t).
     */
    QENTEM_INLINE static constexpr SizeT32 BitWidth() noexcept {
        return (ByteWidth() * 8U);
    }

    /**
     * @brief Returns the total bit width of this BigInt.
     * @return Storage capacity in bits, rounded up to a full limb.
     *
     * If Width_T is not an exact multiple of BitWidth(), rounds up to the next full limb.
     */
    QENTEM_INLINE static constexpr SizeT32 TotalBitWidth() noexcept {
        // If Width_T is a multiple of BitWidth(), just return Width_T.
        // Otherwise, add another limb to cover the excess bits.
        return (((BitWidth() * (Width_T / BitWidth())) == Width_T)
                    ? Width_T
                    : ((BitWidth() * (Width_T / BitWidth())) + BitWidth()));

        // Note: In C++, (X / Y) * Y may not equal X due to integer division truncation.
    }

    /**
     * @brief Returns the size of the limb type in bytes.
     * @return Size of Number_T in bytes.
     */
    QENTEM_INLINE static constexpr SizeT32 ByteWidth() noexcept {
        return sizeof(Number_T);
    }

    /**
     * @brief Checks if this BigInt uses more than one limb.
     * @return True if any higher limb is non-zero.
     */
    QENTEM_INLINE bool IsMultiLimb() const noexcept {
        return (index_ != 0);
    }

    /**
     * @brief Checks if this BigInt value is zero.
     * @return True if value is zero.
     */
    QENTEM_INLINE bool IsZero() const noexcept {
        return (*this == 0);
    }

    /**
     * @brief Checks if this BigInt is not zero.
     * @return True if value is not zero.
     */
    QENTEM_INLINE bool IsNotZero() const noexcept {
        return (*this != 0);
    }

    /**
     * @brief Sets the active highest-limb index without normalizing storage.
     * @param index New highest active limb index; must not exceed MaxIndex().
     *
     * This function only changes the index. It does not initialize limbs,
     * clear inactive storage, or verify that the selected highest limb is
     * nonzero. The caller is responsible for maintaining the storage invariant.
     */
    QENTEM_INLINE void SetIndex(SizeT32 index) noexcept {
        index_ = index;
    }

    /**
     * @brief Returns mutable access to the limb storage.
     * @return Pointer to the first limb in little-endian limb order.
     *
     * Direct writes can invalidate the active-index invariant. Use SetIndex()
     * when extending the active range, then Normalize() when high active limbs
     * may be zero.
     */
    QENTEM_INLINE Number_T *Storage() noexcept {
        return storage_;
    }

    /**
     * @brief Returns read-only access to the limb storage.
     * @return Pointer to the first limb in little-endian limb order.
     */
    QENTEM_INLINE const Number_T *Storage() const noexcept {
        return storage_;
    }

    /**
     * @brief Copies another BigInt value into this object.
     * @tparam BigInt_T Type of the source BigInt.
     * @param src Source value to copy.
     *
     * Copies as many active source limbs as fit in this object's capacity,
     * clears any previously active destination limbs not overwritten, and
     * updates the active index. If the source is wider than the destination,
     * the most-significant excess limbs are discarded.
     */
    template <typename BigInt_T>
    void Copy(const BigInt_T &src) noexcept {
        SizeT32 index = 0;

        // Zero out any extra limbs from previous state
        while (index_ > src.Index()) {
            storage_[index_] = 0;
            --index_;
        }

        // Copy each used limb from source
        while ((index <= src.Index()) && (index <= MaxIndex())) {
            storage_[index] = src.Storage()[index];
            ++index;
        }

        index_ = index;
        --index_;
    }

    /**
     * @brief Copies an available range of source limbs to the start of this value.
     *
     * Copies up to @p count limbs beginning at source limb @p index and places
     * the copied limbs at destination limb zero onward. Copying stops when the
     * source active range or destination capacity is reached. Previously active
     * destination limbs beyond the copied range are cleared.
     *
     * Example: source limbs [11, 22, 33, 44, 55] and CopyRange(src, 2, 3)
     * produce destination limbs [33, 44, 55].
     *
     * @tparam BigInt_T Type of the source BigInt.
     * @param[in] src Source value.
     * @param[in] index First source limb to copy.
     * @param[in] count Maximum number of limbs to copy.
     *
     * @note This function does not normalize the copied range; the caller
     *       should call Normalize() if the last copied limb may be zero.
     */
    template <typename BigInt_T>
    void CopyRange(const BigInt_T &src, SizeT32 index, const SizeT32 count) noexcept {
        const SizeT32 end_index = (count + index);
        SizeT32       offset    = 0;

        if (index <= src.Index()) {
            while ((index < end_index) && (offset <= MaxIndex())) {
                storage_[offset] = src.Storage()[index];
                ++offset;
                ++index;
            }
        }

        const SizeT32 new_index = ((offset != 0) ? (offset - 1) : 0);

        while (offset <= index_) {
            storage_[offset] = 0;
            ++offset;
        }

        index_ = new_index;
    }

  protected:
    /**
     * @brief Internal helper to perform an arithmetic or bitwise operation on this BigInt and a built-in integer.
     * @tparam Operation The operation to perform (Set, Or, And, Add, Subtract).
     * @param number The value to use in the operation.
     *
     * Used by assignment and compound operators for efficient, in-place modification.
     */
    template <BigIntOperation Operation>
    QENTEM_INLINE void doOperation(Number_T number) noexcept {
        switch (Operation) {
            case BigIntOperation::Set: {
                // Assign a new value to this BigInt, clearing all higher limbs.
                storage_[0] = number;
                index_      = 0;
                break;
            }

            case BigIntOperation::Or: {
                // Bitwise OR with the lowest limb only.
                storage_[0] |= number;
                break;
            }

            case BigIntOperation::And: {
                // Bitwise AND with the lowest limb only; higher limbs are cleared.
                storage_[0] &= number;
                index_ = 0;
                break;
            }

            case BigIntOperation::Add: {
                // Add the number to this BigInt.
                Add(number);
                break;
            }

            case BigIntOperation::Subtract: {
                // Subtract the number from this BigInt.
                Subtract(number);
                break;
            }
        }
    }

    /**
     * @brief Internal helper to perform an arithmetic or bitwise operation on this BigInt and a (possibly wider)
     * integer type.
     * @tparam Operation The operation to perform (Set, Or, And, Add, Subtract).
     * @tparam N_Number_T Nonnegative integer input type, possibly wider than a limb.
     * @param number Nonnegative value to use in the operation.
     *
     * Handles wide integer input by operating on each limb-sized chunk.
     * Used by assignment and compound operators for in-place modification.
     */
    template <BigIntOperation Operation, typename N_Number_T>
    void doOperation(N_Number_T number) noexcept {
        // True if N_Number_T is wider than one limb.
        constexpr bool is_bigger_size = (((sizeof(N_Number_T) * 8U) / BitWidth()) > 1U);

        // First, operate on the lowest limb.
        switch (Operation) {
            case BigIntOperation::Set: {
                // Assign lowest limb, clear higher limbs
                storage_[0] = static_cast<Number_T>(number);
                index_      = 0;
                break;
            }

            case BigIntOperation::Or: {
                // Bitwise OR with the lowest limb only
                storage_[0] |= static_cast<Number_T>(number);
                break;
            }

            case BigIntOperation::And: {
                // Bitwise AND with the lowest limb, clear higher limbs
                storage_[0] &= static_cast<Number_T>(number);
                index_ = 0;
                break;
            }

            case BigIntOperation::Add: {
                // Add to the lowest limb
                Add(static_cast<Number_T>(number));
                break;
            }

            case BigIntOperation::Subtract: {
                // Subtract from the lowest limb
                Subtract(static_cast<Number_T>(number));
                break;
            }
        }

        // If the input is wider than a single limb, operate on all higher limb chunks
        if constexpr (is_bigger_size) {
            SizeT32 index = 1U;
            number >>= BitWidth();

            while (number != 0) {
                switch (Operation) {
                    case BigIntOperation::Set: {
                        // Assign higher limb
                        storage_[index] = static_cast<Number_T>(number);
                        ++index_;
                        break;
                    }

                    case BigIntOperation::Or: {
                        // Bitwise OR with higher limb
                        storage_[index] |= static_cast<Number_T>(number);
                        // Update index_ if we've touched a new higher limb
                        if (index > index_) {
                            index_ = index;
                        }

                        break;
                    }

                    case BigIntOperation::And: {
                        // Bitwise AND with higher limb
                        storage_[index] &= static_cast<Number_T>(number);
                        // Only keep index_ high if this limb is nonzero
                        if (storage_[index] != 0) {
                            index_ = index;
                        }

                        break;
                    }

                    case BigIntOperation::Add: {
                        // Add to higher limb
                        Add(static_cast<Number_T>(number), index);
                        break;
                    }

                    case BigIntOperation::Subtract: {
                        // Subtract from higher limb
                        Subtract(static_cast<Number_T>(number), index);
                        break;
                    }
                }

                number >>= BitWidth();
                ++index;
            }
        }
    }

    /**
     * @brief Fixed-capacity limb storage, in least-significant-limb-first order.
     *
     * Each element stores one Number_T-sized chunk. The array contains
     * MaxIndex() + 1 limbs and therefore covers TotalBitWidth() bits.
     */
    Number_T storage_[MaxIndex() + Number_T{1}];

    /**
     * @brief Highest active limb index; zero also represents the zero value.
     */
    SizeT32 index_{0};
};

/**
 * @brief Implements double-width arithmetic for 8-bit limbs.
 *
 * A native 16-bit integer is used to hold the combined dividend and the full
 * product of two 8-bit limbs.
 *
 * @tparam Number_T Unsigned 8-bit limb type.
 */
template <typename Number_T>
struct DoubleWidthArithmetic<Number_T, 8U> {
    /**
     * @brief Divides a combined 16-bit value (dividend_high:dividend_low) by divisor.
     * @param[in,out] dividend_high The high 8 bits, replaced with the new high (remainder).
     * @param[in,out] dividend_low  The low 8 bits, replaced with the new low (quotient).
     * @param divisor Nonzero divisor.
     * @pre @p dividend_high must be less than @p divisor so the quotient fits
     *      in one limb.
     * @note The final normalization-shift argument is unused by this backend.
     */
    QENTEM_INLINE static void Divide(Number_T &dividend_high, Number_T &dividend_low, const Number_T divisor,
                                     SizeT32) noexcept {
        SizeT16 dividend16{dividend_high}; // Pack high byte
        dividend16 <<= shift_;             // Shift up by 8 bits
        dividend16 |= dividend_low;        // Pack in low byte

        const SizeT16 tmp = dividend16;

        dividend16    = static_cast<Number_T>(tmp / divisor); // New quotient in low
        dividend_high = static_cast<Number_T>(tmp % divisor); // New remainder in high
        dividend_low  = static_cast<Number_T>(dividend16);
    }

    /**
     * @brief Multiplies two 8-bit values as if they were 16 bits, updates number with lower 8 bits.
     * @param[in,out] number      The left operand, replaced with the low 8 bits of the result.
     * @param         multiplier  The right operand.
     * @return The upper 8 bits (carry) of the result.
     *
     * Used for multi-limb multiplication.
     */
    QENTEM_INLINE static Number_T Multiply(Number_T &number, const Number_T multiplier) noexcept {
        SizeT16 number16{number};                         // Promote to 16 bits
        number16 *= multiplier;                           // Perform 16-bit multiplication
        number = static_cast<Number_T>(number16);         // Store the low 8 bits in 'number'
        return static_cast<Number_T>(number16 >> shift_); // Return upper 8 bits as carry
    }

    /**
     * @brief Squares an 8-bit limb and returns the upper half of the product.
     * @param[in,out] number Limb to square; replaced by the low 8 product bits.
     * @return High 8 bits of the 16-bit square.
     */
    QENTEM_INLINE static Number_T Square(Number_T &number) noexcept {
        return Multiply(number, number);
    }

  private:
    static constexpr SizeT32 shift_ = 8U; ///< Number of bits per limb.
};

/**
 * @brief Implements double-width arithmetic for 16-bit limbs.
 *
 * A native 32-bit integer is used to hold the combined dividend and the full
 * product of two 16-bit limbs.
 *
 * @tparam Number_T Unsigned 16-bit limb type.
 */
template <typename Number_T>
struct DoubleWidthArithmetic<Number_T, 16U> {
    /**
     * @brief Divides a combined 32-bit value (dividend_high:dividend_low) by divisor.
     * @param[in,out] dividend_high The high 16 bits, replaced with new high (remainder).
     * @param[in,out] dividend_low  The low 16 bits, replaced with new low (quotient).
     * @param divisor Nonzero divisor.
     * @pre @p dividend_high must be less than @p divisor so the quotient fits
     *      in one limb.
     * @note The final normalization-shift argument is unused by this backend.
     */
    QENTEM_INLINE static void Divide(Number_T &dividend_high, Number_T &dividend_low, const Number_T divisor,
                                     SizeT32) noexcept {
        SizeT32 dividend32{dividend_high}; // Pack high 16 bits
        dividend32 <<= shift_;             // Shift to high word
        dividend32 |= dividend_low;        // Add in low 16 bits

        const SizeT32 tmp = dividend32;

        dividend32    = static_cast<Number_T>(tmp / divisor); // New quotient in low
        dividend_high = static_cast<Number_T>(tmp % divisor); // New remainder in high
        dividend_low  = static_cast<Number_T>(dividend32);
    }

    /**
     * @brief Multiplies two 16-bit values as if they were 32 bits, updates number with lower 16 bits.
     * @param[in,out] number      The left operand, replaced with the low 16 bits of the result.
     * @param         multiplier  The right operand.
     * @return The upper 16 bits (carry) of the result.
     *
     * Used for multi-limb multiplication.
     */
    QENTEM_INLINE static Number_T Multiply(Number_T &number, const Number_T multiplier) noexcept {
        SizeT32 number32{number};                         // Promote to 32 bits
        number32 *= multiplier;                           // 32-bit multiplication
        number = static_cast<Number_T>(number32);         // Store low 16 bits
        return static_cast<Number_T>(number32 >> shift_); // Return high 16 bits as carry
    }

    /**
     * @brief Squares a 16-bit limb and returns the upper half of the product.
     * @param[in,out] number Limb to square; replaced by the low 16 product bits.
     * @return High 16 bits of the 32-bit square.
     */
    QENTEM_INLINE static Number_T Square(Number_T &number) noexcept {
        return Multiply(number, number);
    }

  private:
    static constexpr SizeT32 shift_ = 16U; ///< Number of bits per limb.
};
////////////////////////////////////////////////////
/**
 * @brief Implements double-width arithmetic for 32-bit limbs.
 *
 * On targets with 64-bit pointer width, a native 64-bit integer is used for
 * the combined dividend and full product. On 32-bit targets, the implementation
 * delegates to half-limb fallback routines so it does not depend on a native
 * 64-bit intermediate operation.
 *
 * @tparam Number_T Unsigned 32-bit limb type.
 */
template <typename Number_T>
struct DoubleWidthArithmetic<Number_T, 32U> {
    /**
     * @brief Divides a two-limb 64-bit dividend by a 32-bit divisor.
     *
     * On targets with 64-bit pointer width, the limbs are combined into a
     * native 64-bit value and divided directly. On 32-bit targets, a half-limb
     * fallback performs the division without relying on native 64-bit division.
     *
     * @param[in,out] dividend_high High 32-bit dividend limb; replaced by the remainder.
     * @param[in,out] dividend_low Low 32-bit dividend limb; replaced by the quotient.
     * @param[in] divisor Nonzero 32-bit divisor.
     * @param[in] initial_shift Normalization shift forwarded to the 32-bit fallback.
     * @pre @p divisor must be nonzero.
     * @pre @p dividend_high must be less than @p divisor so the quotient fits
     *      in one 32-bit limb.
     */
    QENTEM_INLINE static void Divide(Number_T &dividend_high, Number_T &dividend_low, const Number_T divisor,
                                     const SizeT32 initial_shift) noexcept {
        if constexpr (!QentemConfig::Has64BitPointers) {
            DoubleWidthArithmetic<Number_T, 64>::Divide(dividend_high, dividend_low, divisor, initial_shift);
            return;
        } else {
            SizeT64 dividend64{dividend_high}; // Pack high 32 bits
            dividend64 <<= shift_;             // Shift to high dword
            dividend64 |= dividend_low;        // Add in low 32 bits

            const SizeT64 tmp = dividend64;

            dividend64    = static_cast<Number_T>(tmp / divisor); // New quotient in low
            dividend_high = static_cast<Number_T>(tmp % divisor); // New remainder in high
            dividend_low  = static_cast<Number_T>(dividend64);
        }
    }

    /**
     * @brief Multiplies two 32-bit values as if they were 64 bits, updates number with lower 32 bits.
     * @param[in,out] number      The left operand, replaced with the low 32 bits of the result.
     * @param         multiplier  The right operand.
     * @return The upper 32 bits (carry) of the result.
     *
     * Used for multi-limb multiplication.
     */
    QENTEM_INLINE static Number_T Multiply(Number_T &number, const Number_T multiplier) noexcept {
        if constexpr (!QentemConfig::Has64BitPointers) {
            return DoubleWidthArithmetic<Number_T, 64>::Multiply(number, multiplier);
        } else {
            SizeT64 number64{number};                         // Promote to 64 bits
            number64 *= multiplier;                           // 64-bit multiplication
            number = static_cast<Number_T>(number64);         // Store low 32 bits
            return static_cast<Number_T>(number64 >> shift_); // Return high 32 bits as carry
        }
    }

    /**
     * @brief Squares a 32-bit limb and returns the upper half of the result.
     *
     * On return, @p number contains the low 32 bits and the return value
     * contains the high 32 bits of the 64-bit square. A 32-bit target uses
     * the half-limb fallback; a target with 64-bit pointer width uses the
     * 64-bit intermediate multiplication path.
     *
     * @param[in,out] number Limb to square; replaced by the low 32 product bits.
     * @return High 32 bits of the square.
     */
    QENTEM_INLINE static Number_T Square(Number_T &number) noexcept {
        if constexpr (!QentemConfig::Has64BitPointers) {
            return DoubleWidthArithmetic<Number_T, 64>::Square(number);
        } else {
            return Multiply(number, number);
        }
    }

  private:
    static constexpr SizeT32 shift_ = 32U; ///< Number of bits per limb.
};
////////////////////////////////////////////////////
/**
 * @brief Double-width arithmetic backend for 64-bit limbs.
 *
 * This specialization provides 128-bit intermediate multiplication and
 * 128-by-64-bit division for BigInt operations without requiring a compiler
 * 128-bit integer type. On GCC and Clang x86-64, multiplication and division
 * use the baseline MULQ and DIVQ instructions. On GCC and Clang AArch64,
 * multiplication uses MUL and UMULH while division uses the portable
 * fallback. RV64 builds with the M or Zmmul extension use MUL and MULHU;
 * division uses the portable fallback. Other targets use the portable
 * half-limb arithmetic.
 *
 * The architecture-specific paths are selected at compile time. The x86-64
 * and AArch64 paths use baseline instructions; the RV64 path is compiled only
 * when the target enables the M or Zmmul extension. No BMI2 support is needed.
 *
 * @tparam Number_T Unsigned 64-bit limb type.
 */
template <typename Number_T>
struct DoubleWidthArithmetic<Number_T, 64U> {
#if defined(__x86_64__) && (defined(__GNUC__) || defined(__clang__))
    /**
     * @brief Performs division of a 128-bit integer by a 64-bit divisor.
     *
     * Divides the 128-bit dividend formed by @p dividend_high:@p dividend_low
     * using the native x86-64 DIVQ instruction.
     *
     * Stores the 64-bit quotient in @p dividend_low and the remainder in
     * @p dividend_high.
     *
     * Unlike the software implementation, hardware division requires no
     * divisor normalization or quotient estimation.
     *
     * @note Requires x86-64 architecture.
     * @param[in,out] dividend_high The upper half of the dividend; replaced
     *                              with the remainder.
     * @param[in,out] dividend_low The lower half of the dividend; replaced
     *                             with the quotient.
     * @param[in] divisor Nonzero 64-bit divisor.
     *
     * @pre @p divisor must be nonzero.
     * @pre @p dividend_high must be less than @p divisor so the quotient
     *      fits in 64 bits.
     * @note The final normalization-shift argument is ignored by DIVQ.
     */
    static void DivideX86(Number_T &dividend_high, Number_T &dividend_low, const Number_T divisor,
                          const SizeT32) noexcept {
        Number_T quotient;
        Number_T remainder;

        __asm__("divq %2"
                : "=&a"(quotient), "=&d"(remainder)
                : "rm"(divisor), "0"(dividend_low), "1"(dividend_high)
                : "cc");

        dividend_low  = static_cast<Number_T>(quotient);
        dividend_high = static_cast<Number_T>(remainder);
    }

    /**
     * @brief Performs 128-bit multiplication using two 64-bit operands.
     *
     * Multiplies @p number by @p multiplier using the native x86-64 MULQ
     * instruction, storing the lower 64 bits of the result in @p number
     * and returning the upper 64 bits.
     *
     * MULQ uses RAX as the implicit first operand and stores the full
     * 128-bit product in RDX:RAX.
     *
     * @param[in,out] number The left operand. Replaced with the lower 64 bits of the result.
     * @param multiplier The right operand.
     * @return The upper 64 bits of the result.
     */
    static Number_T MultiplyX86(Number_T &number, Number_T multiplier) noexcept {
        Number_T low;
        Number_T high;

        __asm__("mulq %[multiplier]" : "=&a"(low), "=&d"(high) : "0"(number), [multiplier] "rm"(multiplier) : "cc");

        number = static_cast<Number_T>(low);

        return static_cast<Number_T>(high);
    }
#endif

#if defined(__aarch64__) && (defined(__GNUC__) || defined(__clang__))
    /**
     * @brief Performs 128-bit multiplication using two 64-bit operands.
     *
     * Multiplies @p number by @p multiplier using the native AArch64 MUL
     * and UMULH instructions, storing the lower 64 bits of the result
     * in @p number and returning the upper 64 bits.
     *
     * MUL calculates the lower half, while UMULH calculates the upper
     * half of the 128-bit product.
     *
     * @param[in,out] number The left operand. Replaced with the lower 64 bits of the result.
     * @param multiplier The right operand.
     * @return The upper 64 bits of the result.
     */
    static Number_T MultiplyARM64(Number_T &number, Number_T multiplier) noexcept {
        Number_T low;
        Number_T high;

        const Number_T a = number;
        const Number_T b = multiplier;

        __asm__("mul   %0, %2, %3\n\t"
                "umulh %1, %2, %3"
                : "=&r"(low), "=&r"(high)
                : "r"(a), "r"(b));

        number = static_cast<Number_T>(low);

        return static_cast<Number_T>(high);
    }
#endif

#if defined(__riscv) && defined(__riscv_xlen) && (__riscv_xlen == 64) && defined(__riscv_mul) &&                       \
    (defined(__GNUC__) || defined(__clang__))

    /**
     * @brief Performs 128-bit multiplication using two 64-bit operands.
     *
     * Multiplies @p number by @p multiplier using the RV64 MULHU and MUL
     * instructions, storing the lower 64 bits of the product in @p number
     * and returning the upper 64 bits. The high-half instruction is issued
     * first, as recommended by the RISC-V ISA for implementations that can
     * fuse the pair.
     *
     * @note Requires RV64 with the M or Zmmul extension.
     * @param[in,out] number Left operand; replaced by the low 64 product bits.
     * @param[in] multiplier Right operand.
     * @return High 64 bits of the 128-bit product.
     */
    static Number_T MultiplyRISCV64(Number_T &number, Number_T multiplier) noexcept {
        const Number_T a = number;
        Number_T       low;
        Number_T       high;

        __asm__("mulhu %1, %2, %3\n\t"
                "mul   %0, %2, %3"
                : "=&r"(low), "=&r"(high)
                : "r"(a), "r"(multiplier));

        number = low;
        return high;
    }
#endif

    /**
     * @brief Performs division of a 128-bit integer by a 64-bit divisor.
     *
     * Given dividend_high:dividend_low (forming a 128-bit integer), divides by @p divisor,
     * updating dividend_low with the quotient and dividend_high with the remainder.
     *
     * This function is used by BigInt long-division routines when a double-width dividend
     * must be divided using only native-width arithmetic.
     *
     * @param[in,out] dividend_high The upper half of the dividend and resulting remainder.
     * @param[in,out] dividend_low  The lower half of the dividend and resulting quotient.
     * @param divisor Nonzero 64-bit divisor.
     * @param initial_shift Number of leading-zero positions used to normalize
     *                      the divisor for the quotient-estimation algorithm.
     *
     * @pre @p divisor must be nonzero.
     * @pre @p dividend_high must be less than @p divisor so the quotient fits
     *      in one limb.
     *
     * Algorithm overview:
     *   1. Normalize the divisor and dividend.
     *   2. Estimate and correct quotient digits.
     *   3. Accumulate the quotient into the lower half.
     *   4. Restore the remainder to its original scale.
     *   5. Handle carry and overflow corrections.
     */
    static void DivideFallback(Number_T &dividend_high, Number_T &dividend_low, const Number_T divisor,
                               const SizeT32 initial_shift) noexcept {
        // Preserve the remainder from the initial low-limb division.
        Number_T tmp         = dividend_low;
        dividend_low         = (tmp / divisor);
        const Number_T carry = (tmp % divisor);

        // Normalize the divisor so its highest bit is set.
        const Number_T divisor_shifted = (divisor << initial_shift);

        // Split the normalized divisor into most- and least-significant halves.
        const Number_T divisor_low  = (divisor_shifted >> shift_); // Most significant half
        const Number_T divisor_high = (divisor_shifted & mask_);   // Least significant half

        // Normalize the upper dividend limb.
        dividend_high <<= initial_shift;

        // Estimate the first quotient digit using the most-significant half
        // of the normalized divisor.
        Number_T quotient = (dividend_high / divisor_low);
        dividend_high %= divisor_low;
        Number_T remainder = (quotient * divisor_high);

        dividend_high <<= shift_;

        // Correct an overestimated quotient digit.
        if (dividend_high < remainder) {
            --quotient;

            if ((remainder - dividend_high) > divisor_shifted) {
                --quotient;
                remainder -= divisor_shifted;
            }

            remainder -= divisor_shifted;
        }

        // Number_T tmp = static_cast<Number_T>(dividend_high < remainder);
        // quotient -= tmp;

        // Number_T tmp2 = (static_cast<Number_T>((remainder - dividend_high) > divisor_shifted) & tmp);
        // quotient -= tmp2;
        // remainder -= (divisor_shifted & (static_cast<Number_T>(0) - tmp2));
        // remainder -= (divisor_shifted & (static_cast<Number_T>(0) - tmp));

        dividend_high -= remainder;

        // Store the first quotient digit.
        quotient <<= shift_;
        dividend_low += quotient;

        // Estimate the second quotient digit.
        tmp           = dividend_high;
        quotient      = (tmp / divisor_low);
        dividend_high = (tmp % divisor_low);
        remainder     = (quotient * divisor_high);

        dividend_high <<= shift_;

        // Correct an overestimated quotient digit.
        if (dividend_high < remainder) {
            --quotient;

            if ((remainder - dividend_high) > divisor_shifted) {
                --quotient;
                remainder -= divisor_shifted;
            }

            remainder -= divisor_shifted;
        }

        // tmp = static_cast<Number_T>(dividend_high < remainder);
        // quotient -= tmp;

        // tmp2 = (static_cast<Number_T>((remainder - dividend_high) > divisor_shifted) & tmp);
        // quotient -= tmp2;
        // remainder -= (divisor_shifted & (static_cast<Number_T>(0) - tmp2));
        // remainder -= (divisor_shifted & (static_cast<Number_T>(0) - tmp));

        dividend_high -= remainder;

        // Store the second quotient digit.
        dividend_low += quotient;

        // Restore the remainder to its original scale.
        dividend_high >>= initial_shift;

        // Reintegrate the remainder from the initial low-limb division.
        const Number_T original_dividend_high = dividend_high;
        dividend_high += carry;

        // The sum wrapped past 2^64, which can only happen when divisor > 2^63.
        // The true remainder is (wrapped + 2^64) - divisor; because it is below
        // divisor, one wrapping subtraction produces the correct remainder.
        if (original_dividend_high > dividend_high) {
            dividend_high -= divisor;
            ++dividend_low;
        }

        // tmp = static_cast<Number_T>(original_dividend_high > dividend_high);

        // dividend_high -= (divisor & (static_cast<Number_T>(0) - tmp));
        // dividend_low += tmp;

        // Final correction if the remainder is still larger than the divisor.
        if (dividend_high >= divisor) {
            dividend_high -= divisor;
            ++dividend_low;
        }

        // tmp = static_cast<Number_T>(dividend_high >= divisor);
        // dividend_high -= (divisor & (static_cast<Number_T>(0) - tmp));
        // dividend_low += tmp;
    }

    /**
     * @brief Multiplies two 64-bit limbs and adds an incoming carry.
     *
     * Computes @p number * @p multiplier + @p carry as a 128-bit value.
     * The low half replaces @p number and the high half is returned. GCC/Clang
     * x86-64 uses MULQ followed by ADDQ/ADCQ; AArch64 uses MUL/UMULH followed
     * by ADDS/ADC. Other targets combine the selected multiplication backend
     * with portable carry detection.
     *
     * @param[in,out] number Left operand; replaced by the low 64 result bits.
     * @param[in] multiplier Right operand.
     * @param[in] carry Carry-in from the previous limb product.
     * @return High 64 bits of the multiply-accumulate result.
     */
    static Number_T MultiplyAdd(Number_T &number, Number_T multiplier, Number_T carry) noexcept {
#if defined(__x86_64__) && (defined(__GNUC__) || defined(__clang__))
        Number_T low;
        Number_T high;

        __asm__("mulq %[multiplier]\n\t"
                "addq %[carry], %%rax\n\t"
                "adcq $0, %%rdx"
                : "=&a"(low), "=&d"(high)
                : "0"(number), [multiplier] "rm"(multiplier), [carry] "rm"(carry)
                : "cc");

        number = low;
        return high;
#elif defined(__aarch64__) && (defined(__GNUC__) || defined(__clang__))
        const Number_T a = number;
        Number_T       low;
        Number_T       high;

        __asm__("mul   %0, %2, %3\n\t"
                "umulh %1, %2, %3\n\t"
                "adds  %0, %0, %4\n\t"
                "adc   %1, %1, xzr"
                : "=&r"(low), "=&r"(high)
                : "r"(a), "r"(multiplier), "r"(carry)
                : "cc");

        number = low;
        return high;
#else
        const Number_T high = Multiply(number, multiplier);
        const Number_T low  = number;

        number = static_cast<Number_T>(low + carry);
        return static_cast<Number_T>(high + static_cast<Number_T>(number < low));
#endif
    }

    /**
     * @brief Multiplies two 64-bit limbs using half-limb arithmetic.
     *
     * Computes the full 128-bit product without a native 128-bit integer type.
     * Each operand is split into two half-width parts; the partial products and
     * their carries are combined to reconstruct the result.
     *
     * On return, @p number contains the low 64 bits and the return value is
     * the high 64 bits.
     *
     * @param[in,out] number Left operand; replaced by the low product half.
     * @param[in] multiplier Right operand.
     * @return High 64 bits of the product.
     */
    static Number_T MultiplyFallback(Number_T &number, Number_T multiplier) noexcept {
        // Split operands into low and high parts
        const Number_T number_low     = (number & mask_);
        Number_T       number_high    = number;
        Number_T       multiplier_low = (multiplier & mask_);

        // Multiply low parts; store in 'number' (the low half bits)
        number = (number_low * multiplier_low);

        // Compute cross products and accumulate their carries
        number_high >>= shift_;
        multiplier_low *= number_high;        // Cross: number_high * multiplier_low
        multiplier_low += (number >> shift_); // Add upper half of current low product
        number &= mask_;                      // Mask out the lower part

        // Prepare for next cross product
        multiplier >>= shift_;
        number_high *= multiplier;                 // Cross: number_high * multiplier_high
        number_high += (multiplier_low >> shift_); // Add cross-product carry

        multiplier_low &= mask_;                     // Keep only low part
        multiplier_low += (number_low * multiplier); // Cross: number_low * multiplier_high

        // Reassemble: store cross products into result
        number |= (multiplier_low << shift_);
        multiplier_low >>= shift_;
        number_high += multiplier_low;

        return number_high; // Return upper 64 bits
    }

    /**
     * @brief Squares a limb value and returns the upper half of the result.
     *
     * Computes the full double-width square of the supplied value using a
     * specialized algorithm that exploits operand symmetry, requiring fewer
     * half-width multiplications than the general multiplication routine.
     *
     * On return:
     *
     *     number  = lower half of the square
     *     return  = upper half of the square
     *
     * @param[in,out] number Value to square. Replaced with the lower half
     *                       of the result.
     *
     * @return Upper half of the square result.
     */
    static Number_T SquareFallback(Number_T &number) noexcept {
        Number_T       result2 = (number & mask_);
        const Number_T high    = (number >> shift_);

        number = (result2 * result2);
        result2 *= high;

        Number_T result1 = (result2 & mask_);
        result2 >>= shift_;

        result1 += result1;
        result1 += (number >> shift_);

        result2 += result2;
        result2 += (result1 >> shift_);
        result2 += (high * high);

        result1 &= mask_;
        result1 <<= shift_;
        number &= mask_;
        number |= result1;

        return result2;
    }

    /**
     * @brief Divides a two-limb 128-bit value by a 64-bit divisor.
     *
     * Selects DIVQ on GCC/Clang x86-64 and the portable division algorithm
     * on other targets.
     *
     * @param[in,out] dividend_high High dividend limb; replaced by the remainder.
     * @param[in,out] dividend_low Low dividend limb; replaced by the quotient.
     * @param[in] divisor Nonzero divisor.
     * @param[in] initial_shift Normalization shift used by the fallback backend;
     *                          ignored by the x86-64 DIVQ backend.
     * @pre @p divisor must be nonzero.
     * @pre @p dividend_high must be less than @p divisor so the quotient fits
     *      in one 64-bit limb.
     */
    QENTEM_INLINE static void Divide(Number_T &dividend_high, Number_T &dividend_low, const Number_T divisor,
                                     const SizeT32 initial_shift) noexcept {
#if (defined(__x86_64__) && (defined(__GNUC__) || defined(__clang__)))
        DivideX86(dividend_high, dividend_low, divisor, initial_shift);
#else
        DivideFallback(dividend_high, dividend_low, divisor, initial_shift);
#endif
    }

    /**
     * @brief Multiplies two 64-bit limbs using the best compiled backend.
     *
     * Selects MUL plus UMULH on GCC/Clang AArch64, MULQ on GCC/Clang x86-64,
     * MUL plus MULHU on supported GCC/Clang RV64 targets, or the portable
     * half-limb implementation on other targets.
     *
     * @param[in,out] number Left operand; replaced by the low 64 product bits.
     * @param[in] multiplier Right operand.
     * @return High 64 bits of the 128-bit product.
     */
    static Number_T Multiply(Number_T &number, Number_T multiplier) noexcept {
#if defined(__aarch64__) && (defined(__GNUC__) || defined(__clang__))
        return MultiplyARM64(number, multiplier);
#elif defined(__x86_64__) && (defined(__GNUC__) || defined(__clang__))
        return MultiplyX86(number, multiplier);
#elif defined(__riscv) && defined(__riscv_xlen) && (__riscv_xlen == 64) && defined(__riscv_mul) &&                     \
    (defined(__GNUC__) || defined(__clang__))
        return MultiplyRISCV64(number, multiplier);
#else
        return MultiplyFallback(number, multiplier);
#endif
    }

    /**
     * @brief Squares a 64-bit limb using the selected multiplication backend.
     *
     * AArch64, x86-64, and supported RV64 builds use their native double-width
     * multiplication paths. Other targets use the specialized half-limb
     * squaring algorithm.
     *
     * @param[in,out] number Operand to square; replaced by the low 64 bits.
     * @return High 64 bits of the 128-bit square.
     */
    static Number_T Square(Number_T &number) noexcept {
#if defined(__aarch64__) && (defined(__GNUC__) || defined(__clang__))
        return MultiplyARM64(number, number);
#elif defined(__x86_64__) && (defined(__GNUC__) || defined(__clang__))
        return MultiplyX86(number, number);
#elif defined(__riscv) && defined(__riscv_xlen) && (__riscv_xlen == 64) && defined(__riscv_mul) &&                     \
    (defined(__GNUC__) || defined(__clang__))
        return MultiplyRISCV64(number, number);
#else
        return SquareFallback(number);
#endif
    }

  private:
    static constexpr SizeT32  width_ = (sizeof(Number_T) * 8U);    ///< Total bits in a limb.
    static constexpr SizeT32  shift_ = (width_ >> 1U);             ///< Shift for half-width partitioning.
    static constexpr Number_T mask_  = (~(Number_T{0}) >> shift_); ///< Mask for extracting lower half.
};

} // namespace Qentem

#endif
