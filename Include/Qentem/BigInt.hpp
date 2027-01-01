/**
 * @file BigInt.hpp
 * @brief Fixed-capacity, multi-precision unsigned integer arithmetic.
 *
 * This header defines Qentem::BigInt, a compile-time-sized unsigned
 * multi-precision integer. Each instance has a fixed storage capacity
 * specified in bits and rounded up to a whole number of limbs.
 *
 * Limbs are stored with the least-significant limb at index zero,
 * followed by increasingly significant limbs.
 *
 * The implementation provides arithmetic, comparison, bitwise,
 * bit-shift, division, and modular-arithmetic operations. Multiplication
 * is available in full-width, low-truncated, and high-truncated forms,
 * using double-width multiply-accumulate operations supplied by the
 * limb arithmetic backend.
 *
 * Number-theoretic operations include GCD, Extended GCD, LCM, and
 * modular inversion. Modular arithmetic includes Barrett reciprocal
 * computation, Barrett reduction, modular multiplication, and
 * modular exponentiation.
 *
 * Selected operations use the @c FS suffix to indicate fixed-size
 * processing. These operations process all allocated limbs, covering
 * the complete storage capacity, rather than relying on the active limb
 * index to determine their processing range.
 *
 * The @c FS suffix describes the processing width only. It does not
 * imply constant-time execution or provide any side-channel resistance
 * guarantee.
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
 * - Addition, subtraction, multiplication, and squaring
 * - Full-width, low-truncated, and high-truncated multiplication
 * - Division with quotient and remainder calculation
 * - Comparisons, bitwise operations, and bit shifts
 * - GCD, Extended GCD, LCM, and modular multiplicative inverse
 * - Modular multiplication and binary modular exponentiation
 * - Barrett reciprocal computation and Barrett reduction
 * - Fixed-width arithmetic helpers for modular and divstep operations
 * - Optimized limb arithmetic with portable fallback implementations
 *
 * @note BigInt is unsigned. A signed representation can be implemented
 *       separately using a magnitude and sign, as in SignedBigInt.
 * @note Generated code and execution characteristics may vary depending
 *       on the compiler, optimization settings, target architecture,
 *       and microarchitecture.
 *
 * @warning BigInt does not provide a constant-time API or general
 *          side-channel resistance. Processing all limbs in an FS
 *          operation does not guarantee constant-time behavior.
 *          Branches, memory accesses, and generated instructions may
 *          still depend on operand values.
 *
 *          Do not assume any operation is suitable for secret-dependent
 *          cryptographic operations without a separate security review
 *          and verification for each supported compiler and target.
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
 * particular limb width. The backends provide limb multiplication, high-half
 * multiplication, single-product multiply-accumulate, square-accumulate, and
 * two-limb-by-one-limb division. BigInt combines these primitives for higher-
 * level operations that accumulate multiple products. Limb multiplication
 * writes the low half through its first argument and returns the high half.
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
    BigInt_T Value{};    ///< Magnitude of the represented value.
    bool     Negative{}; ///< True when the represented value is negative.

    /**
     * @brief Clears the negative flag when the magnitude is zero.
     *
     * Maintains the canonical signed-magnitude representation in which zero
     * is never negative.
     */
    QENTEM_INLINE void NormalizeSign() noexcept {
        Negative &= Value.IsNotZero();
    }

    /**
     * @brief Reverses the sign of the represented value.
     *
     * The magnitude is unchanged. A zero magnitude remains nonnegative.
     */
    QENTEM_INLINE void Negate() noexcept {
        Negative = !Negative;
        NormalizeSign();
    }

  private:
    /**
     * @brief Adds or subtracts another signed integer.
     *
     * Performs signed addition or subtraction using the magnitudes and signs
     * of the two operands.
     *
     * When @p subtract is false, computes:
     *
     * @code
     * *this = *this + other
     * @endcode
     *
     * When @p subtract is true, computes:
     *
     * @code
     * *this = *this - other
     * @endcode
     *
     * The operation adds the magnitudes when their effective signs match.
     * Otherwise, it subtracts the smaller magnitude from the larger and
     * assigns the sign of the operand with the larger magnitude.
     *
     * Magnitude arithmetic uses the destination's storage capacity.
     * Any overflow beyond that capacity is discarded.
     *
     * @tparam OtherBigInt_T Magnitude type of the other signed integer.
     *
     * @param[in] other Signed integer operand.
     * @param[in] subtract If true, subtracts @p other; otherwise, adds it.
     *
     * @pre Both magnitude types must use the same limb width.
     * @pre The destination capacity must be at least as large as the
     *      source capacity.
     *
     * @note The result sign is normalized after the operation.
     * @note No overflow status is returned.
     */
    template <typename OtherBigInt_T>
    QENTEM_INLINE void AddOrSubtract(const SignedBigInt<OtherBigInt_T> &other, bool subtract) noexcept {
        static_assert(BigInt_T::ByteWidth() == OtherBigInt_T::ByteWidth());
        static_assert(BigInt_T::TotalBitWidth() >= OtherBigInt_T::TotalBitWidth(),
                      "Destination BigInt must be at least as wide as the source.");

        // Subtraction logically reverses the right operand's sign.
        const bool other_negative = (other.Negative != subtract);

        if (Negative == other_negative) {
            // Same signs: add magnitudes.
            Value.Add(other.Value);
        } else if (BigInt_T::IsLess(Value, other.Value)) {
            // Different signs, right magnitude is larger.
            Value.SubtractFrom(other.Value);
            Negative = other_negative;
        } else {
            // Different signs, left magnitude is larger or equal.
            Value.Subtract(other.Value);
        }

        NormalizeSign();
    }

  public:
    /**
     * @brief Adds another signed-magnitude value.
     *
     * Adds magnitudes when the signs match and subtracts the smaller magnitude
     * from the larger magnitude when the signs differ. The resulting sign is
     * normalized so zero is never negative.
     *
     * @tparam OtherBigInt_T Magnitude type of the right-hand value.
     * @param[in] other Signed value to add.
     *
     * @pre Both magnitude types must use the same limb width.
     * @pre This magnitude must have at least the capacity of the other value.
     *
     * Overflow beyond this magnitude's fixed capacity is discarded.
     */
    template <typename OtherBigInt_T>
    QENTEM_INLINE void Add(const SignedBigInt<OtherBigInt_T> &other) noexcept {
        AddOrSubtract(other, false);
    }

    /**
     * @brief Subtracts another signed-magnitude value.
     *
     * Subtracts @p other by reversing its effective sign and applying signed
     * magnitude addition. The resulting sign is normalized so zero is never
     * negative.
     *
     * @tparam OtherBigInt_T Magnitude type of the right-hand value.
     * @param[in] other Signed value to subtract.
     *
     * @pre Both magnitude types must use the same limb width.
     * @pre This magnitude must have at least the capacity of the other value.
     *
     * Overflow beyond this magnitude's fixed capacity is discarded.
     */
    template <typename OtherBigInt_T>
    QENTEM_INLINE void Subtract(const SignedBigInt<OtherBigInt_T> &other) noexcept {
        AddOrSubtract(other, true);
    }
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
 * that capacity. Product operations accept a separate destination: Multiply()
 * writes as many low product limbs as fit, MultiplyLow() writes a caller-
 * selected low portion, and MultiplyHigh() writes the portion above a selected
 * number of discarded low limbs. Full-product operations such as Square()
 * require a destination wide enough for the complete result.
 *
 * The ordinary arithmetic functions use the active index and may have
 * data-dependent control flow. Functions with an @c FS suffix generally
 * process the entire storage capacity and leave the active index unchanged.
 * Their documented storage and aliasing preconditions still apply.
 *
 * @tparam Number_T Unsigned limb type. The double-width backend supports
 *                  8-, 16-, 32-, and 64-bit limbs.
 * @tparam Width_T  Requested capacity in bits, rounded up to a whole number
 *                  of limbs.
 *
 * @example
 * @code
 * // 256-bit unsigned integer using 64-bit limbs.
 * BigInt<uint64_t, 256U> value{};
 * @endcode
 */
template <typename Number_T, SizeT32 Width_T>
struct BigInt {
    /// Unsigned integer type used for each storage limb.
    using NumberType = Number_T;
    static_assert(Number_T(-1) > Number_T(0), "Number_T must be unsigned");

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
     * @param[in] number Nonnegative integer value to initialize with.
     *
     * @pre The value must fit within TotalBitWidth().
     */
    template <typename N_Number_T>
    BigInt(const N_Number_T number) noexcept : index_{0} {
        static_assert(N_Number_T(-1) > N_Number_T(0), "N_Number_T must be unsigned");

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
     * @param[in] number Nonnegative integer value to assign.
     * @return Reference to this BigInt.
     *
     * Unused higher limbs are cleared.
     *
     * @pre The value must fit within TotalBitWidth().
     */
    QENTEM_INLINE BigInt &operator=(SizeT8 number) noexcept {
        return set(number);
    }

    // Same as operator=(SizeT8), with overloads for unsigned short.
    QENTEM_INLINE BigInt &operator=(SizeT16 number) noexcept {
        return set(number);
    }

    // Same as operator=(SizeT8), with overloads for unsigned int.
    QENTEM_INLINE BigInt &operator=(SizeT32 number) noexcept {
        return set(number);
    }

    // Same as operator=(SizeT8), with overloads for unsigned long.
    QENTEM_INLINE BigInt &operator=(unsigned long number) noexcept {
        return set(number);
    }

    // Same as operator=(SizeT8), with overloads for unsigned long long.
    QENTEM_INLINE BigInt &operator=(unsigned long long number) noexcept {
        return set(number);
    }

    /**
     * @brief Copy assignment operator.
     *
     * Copies the value of another BigInt into this object.
     *
     * @param[in] src Source BigInt.
     * @return Reference to this BigInt.
     */
    BigInt &operator=(const BigInt &src) noexcept {
        if (this != &src) {
            Copy(src);
        }

        return *this;
    }

    /**
     * @brief Copy assignment operator for another BigInt type.
     *
     * Copies the value of another BigInt into this object. The source may
     * have a different storage capacity; excess source limbs are discarded
     * when the source is wider than the destination.
     *
     * @tparam BigInt_T Source BigInt type.
     * @param[in] src Source BigInt.
     * @return Reference to this BigInt.
     *
     * @pre Both types must use the same limb width.
     */
    template <typename BigInt_T>
    BigInt &operator=(const BigInt_T &src) noexcept {
        static_assert(BigInt_T::ByteWidth() == ByteWidth());

        Copy(src);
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
        return ((left.index_ == 0) && (left.Storage()[0] < number));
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
     * @pre Both operands must use the same limb width. Their capacities may differ.
     * @pre Both operands must have normalized active indices.
     *
     * @return True if @p left is less than @p right; otherwise, false.
     */
    template <typename BigInt_Left_T, typename BigInt_Right_T>
    QENTEM_NOINLINE static bool IsLess(const BigInt_Left_T &left, const BigInt_Right_T &right) noexcept {
        static_assert(BigInt_Left_T::ByteWidth() == BigInt_Right_T::ByteWidth());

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
        return ((left.Index() == 0) && (left.Storage()[0] <= number));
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
     * @pre Both operands must use the same limb width. Their capacities may differ.
     * @pre Both operands must have normalized active indices.
     *
     * @return True if @p left is less than or equal to @p right;
     *         otherwise, false.
     */
    template <typename BigInt_Left_T, typename BigInt_Right_T>
    QENTEM_NOINLINE static bool IsLessOrEqual(const BigInt_Left_T &left, const BigInt_Right_T &right) noexcept {
        static_assert(BigInt_Left_T::ByteWidth() == BigInt_Right_T::ByteWidth());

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
        return ((left.Index() != 0) || (left.Storage()[0] > number));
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
     * @pre Both operands must use the same limb width. Their capacities may differ.
     * @pre Both operands must have normalized active indices.
     *
     * @return True if @p left is greater than @p right; otherwise, false.
     */
    template <typename BigInt_Left_T, typename BigInt_Right_T>
    QENTEM_NOINLINE static bool IsGreater(const BigInt_Left_T &left, const BigInt_Right_T &right) noexcept {
        static_assert(BigInt_Left_T::ByteWidth() == BigInt_Right_T::ByteWidth());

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
        return ((left.Index() != 0) || (left.storage_[0] >= number));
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
     * @pre Both operands must use the same limb width. Their capacities may differ.
     * @pre Both operands must have normalized active indices.
     *
     * @return True if @p left is greater than or equal to @p right;
     *         otherwise, false.
     */
    template <typename BigInt_Left_T, typename BigInt_Right_T>
    QENTEM_NOINLINE static bool IsGreaterOrEqual(const BigInt_Left_T &left, const BigInt_Right_T &right) noexcept {
        static_assert(BigInt_Left_T::ByteWidth() == BigInt_Right_T::ByteWidth());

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
        return ((left.Index() == 0) && (left.Storage()[0] == number));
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
     * @pre Both operands must use the same limb width. Their capacities may differ.
     * @pre Both operands must have normalized active indices.
     *
     * @return True if the values are equal; otherwise, false.
     */
    template <typename BigInt_Left_T, typename BigInt_Right_T>
    QENTEM_NOINLINE static bool IsEqual(const BigInt_Left_T &left, const BigInt_Right_T &right) noexcept {
        static_assert(BigInt_Left_T::ByteWidth() == BigInt_Right_T::ByteWidth());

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
        return ((left.Index() != 0) || (left.Storage()[0] != number));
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
     * @pre Both operands must use the same limb width. Their capacities may differ.
     * @pre Both operands must have normalized active indices.
     *
     * @return True if the values are not equal; otherwise, false.
     */
    template <typename BigInt_Left_T, typename BigInt_Right_T>
    QENTEM_NOINLINE static bool IsNotEqual(const BigInt_Left_T &left, const BigInt_Right_T &right) noexcept {
        static_assert(BigInt_Left_T::ByteWidth() == BigInt_Right_T::ByteWidth());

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
        static_assert(N_Number_T(-1) > N_Number_T(0), "N_Number_T must be unsigned");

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
     * @pre The source and destination must use the same limb width.
     * @pre Both operands must have normalized active indices.
     *
     * @note The operation modifies the current object. The destination's
     *       active index is preserved.
     */
    template <typename BigInt_T>
    void Or(const BigInt_T &bint) noexcept {
        static_assert(BigInt_T::ByteWidth() == ByteWidth());

        SizeT32 index = ((Index() <= bint.Index()) ? Index() : bint.Index());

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
        static_assert(N_Number_T(-1) > N_Number_T(0), "N_Number_T must be unsigned");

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
     * @pre The source and destination must use the same limb width.
     * @pre Both operands must have normalized active indices.
     *
     * @note The operation modifies the current object and normalizes the
     *       result after clearing limbs that cannot contribute.
     */
    template <typename BigInt_T>
    void And(const BigInt_T &bint) noexcept {
        static_assert(BigInt_T::ByteWidth() == ByteWidth());

        SizeT32 index = ((Index() <= bint.Index()) ? Index() : bint.Index());

        while (index_ > index) {
            Storage()[index_] = 0;
            --index_;
        }

        while (index > 0) {
            Storage()[index] &= bint.Storage()[index];
            --index;
        }

        Storage()[0] &= bint.Storage()[0];

        Normalize();
    }

    /**
     * @brief Adds a built-in integer to this BigInt (in place).
     * @tparam N_Number_T Integer type; the supplied value must be nonnegative.
     * @param number Nonnegative integer value to add.
     */
    template <typename N_Number_T>
    QENTEM_INLINE void operator+=(const N_Number_T number) noexcept {
        static_assert(N_Number_T(-1) > N_Number_T(0), "N_Number_T must be unsigned");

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
        static_assert(N_Number_T(-1) > N_Number_T(0), "N_Number_T must be unsigned");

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
    QENTEM_INLINE void Add(SizeT8 number, SizeT32 index = 0) noexcept {
        addNumber(number, index);
    }

    // Same as Add(SizeT8, index), with overloads for unsigned short.
    QENTEM_INLINE void Add(SizeT16 number, SizeT32 index = 0) noexcept {
        addNumber(number, index);
    }

    // Same as Add(SizeT8, index), with overloads for unsigned int.
    QENTEM_INLINE void Add(SizeT32 number, SizeT32 index = 0) noexcept {
        addNumber(number, index);
    }

    // Same as Add(SizeT8, index), with overloads for unsigned long.
    QENTEM_INLINE void Add(unsigned long number, SizeT32 index = 0) noexcept {
        addNumber(number, index);
    }

    // Same as Add(SizeT8, index), with overloads for unsigned long long.
    QENTEM_INLINE void Add(unsigned long long number, SizeT32 index = 0) noexcept {
        addNumber(number, index);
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
    void Add(const BigInt &bint) noexcept {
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
            ++(Storage()[index]);
            carry = static_cast<Number_T>(Storage()[index] == 0);
        }

        if (index > Index()) {
            SetIndex(index);
        }

        Normalize();
    }

    /**
     * @brief Adds another BigInt across the complete fixed storage width.
     *
     * Computes the sum across all allocated limbs, storing the result
     * modulo the storage capacity.
     *
     * The carry beyond the highest storage limb is returned separately.
     * It represents the overflow bit discarded from the stored result.
     *
     * Every destination limb is processed, regardless of the active indices.
     *
     * @param[in] bint Addend with the same limb type and storage capacity.
     * @return Carry beyond the highest storage limb, either zero or one.
     *
     * @pre Both objects must have fully initialized fixed-width storage.
     *
     * @note The active indices are neither read nor updated.
     * @note @p bint may alias @c *this.
     * @note Afterward, call SetIndex(MaxIndex()) followed by Normalize()
     *       before using the result with active-index operations.
     */
    QENTEM_NOINLINE Number_T AddFS(const BigInt &bint) noexcept {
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
        } while (index <= MaxIndex());

        return carry;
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
    QENTEM_NOINLINE void Add(const BigInt_T &bint) noexcept {
        static_assert(BigInt_T::ByteWidth() == ByteWidth());

        constexpr SizeT32 MAX_INDEX = ((MaxIndex() <= BigInt_T::MaxIndex()) ? MaxIndex() : BigInt_T::MaxIndex());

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
        } while ((index <= bint.Index()) && (index <= MAX_INDEX));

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
     * @brief Adds a BigInt-like value across the complete destination width.
     *
     * Adds corresponding limbs across the storage shared by both operands.
     * If the destination has additional limbs, any remaining carry is
     * propagated through those limbs.
     *
     * If the source has more limbs than the destination, source limbs
     * beyond the destination capacity are ignored.
     *
     * Every destination limb is processed, regardless of the active indices.
     *
     * @tparam BigInt_T Source BigInt type.
     * @param[in] bint Addend, which may have a different storage capacity.
     * @return Carry beyond the highest destination limb, either zero or one.
     *
     * @pre Both types must use the same limb width.
     * @pre Both objects must have fully initialized fixed-width storage.
     *
     * @note The active indices are neither read nor updated.
     * @note Self-aliasing is supported when both operands refer to the
     *       same BigInt object.
     * @note The returned carry does not account for source limbs discarded
     *       beyond the destination capacity.
     * @note Afterward, call SetIndex(MaxIndex()) followed by Normalize()
     *       before using the result with active-index operations.
     */
    template <typename BigInt_T>
    QENTEM_NOINLINE Number_T AddFS(const BigInt_T &bint) noexcept {
        static_assert(BigInt_T::ByteWidth() == ByteWidth());

        constexpr SizeT32 MAX_INDEX = ((MaxIndex() <= BigInt_T::MaxIndex()) ? MaxIndex() : BigInt_T::MaxIndex());

        Number_T carry = 0;
        SizeT32  index = 0;

        // Process the overlapping capacity.
        do {
            Number_T      &left       = Storage()[index];
            const Number_T right      = bint.Storage()[index];
            const Number_T sum        = static_cast<Number_T>(left + right);
            Number_T       next_carry = static_cast<Number_T>(sum < left);

            left = static_cast<Number_T>(sum + carry);
            next_carry |= static_cast<Number_T>(left < sum);

            carry = next_carry;

            ++index;
        } while (index <= MAX_INDEX);

        // Propagate into destination-only limbs.
        if constexpr (MaxIndex() > MAX_INDEX) {
            do {
                Number_T &left = Storage()[index];

                const Number_T sum = static_cast<Number_T>(left + carry);
                carry              = static_cast<Number_T>(sum < left);

                left = sum;

                ++index;
            } while (index <= MaxIndex());
        }

        return carry;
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
    QENTEM_INLINE void Subtract(SizeT8 number, SizeT32 index = 0) noexcept {
        subtractNumber(number, index);
    }

    // Same as Subtract(SizeT8, index), with overloads for unsigned short.
    QENTEM_INLINE void Subtract(SizeT16 number, SizeT32 index = 0) noexcept {
        subtractNumber(number, index);
    }

    // Same as Subtract(SizeT8, index), with overloads for unsigned int.
    QENTEM_INLINE void Subtract(SizeT32 number, SizeT32 index = 0) noexcept {
        subtractNumber(number, index);
    }

    // Same as Subtract(SizeT8, index), with overloads for unsigned long.
    QENTEM_INLINE void Subtract(unsigned long number, SizeT32 index = 0) noexcept {
        subtractNumber(number, index);
    }

    // Same as Subtract(SizeT8, index), with overloads for unsigned long long.
    QENTEM_INLINE void Subtract(unsigned long long number, SizeT32 index = 0) noexcept {
        subtractNumber(number, index);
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
    void Subtract(const BigInt &bint) noexcept {
        SizeT32  index  = 0;
        Number_T borrow = 0;

        do {
            Number_T      &left  = Storage()[index];
            const Number_T right = bint.Storage()[index];

            const Number_T diff = static_cast<Number_T>(left - right);
            const Number_T b1   = static_cast<Number_T>(left < right);

            left = static_cast<Number_T>(diff - borrow);

            const Number_T b2 = static_cast<Number_T>(diff < borrow);
            borrow            = static_cast<Number_T>(b1 | b2);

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

        if (index > Index()) {
            SetIndex(index);
        }

        Normalize();
    }

    /**
     * @brief Subtracts another BigInt across the complete fixed storage width.
     *
     * Computes the difference across all allocated limbs, storing the result
     * modulo the storage capacity.
     *
     * The borrow beyond the highest storage limb is returned separately.
     * It indicates whether the subtraction underflowed.
     *
     * Every destination limb is processed, regardless of the active indices.
     *
     * @param[in] bint Subtrahend with the same limb type and storage capacity.
     * @return Borrow beyond the highest storage limb, either zero or one.
     *
     * @pre Both objects must have fully initialized fixed-width storage.
     *
     * @note The active indices are neither read nor updated.
     * @note @p bint may alias @c *this.
     * @note Afterward, call SetIndex(MaxIndex()) followed by Normalize()
     *       before using the result with active-index operations.
     */
    QENTEM_NOINLINE Number_T SubtractFS(const BigInt &bint) noexcept {
        SizeT32  index  = 0;
        Number_T borrow = 0;

        do {
            Number_T      &left  = Storage()[index];
            const Number_T right = bint.Storage()[index];

            const Number_T diff = static_cast<Number_T>(left - right);
            const Number_T b1   = static_cast<Number_T>(left < right);

            left = static_cast<Number_T>(diff - borrow);

            const Number_T b2 = static_cast<Number_T>(diff < borrow);
            borrow            = static_cast<Number_T>(b1 | b2);

            ++index;
        } while (index <= MaxIndex());

        return borrow;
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
    QENTEM_NOINLINE void Subtract(const BigInt_T &bint) noexcept {
        static_assert(BigInt_T::ByteWidth() == ByteWidth());

        constexpr SizeT32 MAX_INDEX = ((MaxIndex() <= BigInt_T::MaxIndex()) ? MaxIndex() : BigInt_T::MaxIndex());

        SizeT32  index  = 0;
        Number_T borrow = 0;

        do {
            Number_T      &left  = Storage()[index];
            const Number_T right = bint.Storage()[index];
            const Number_T diff  = static_cast<Number_T>(left - right);
            const Number_T b1    = static_cast<Number_T>(left < right);

            left = static_cast<Number_T>(diff - borrow);

            const Number_T b2 = static_cast<Number_T>(diff < borrow);
            borrow            = static_cast<Number_T>(b1 | b2);

            ++index;
        } while ((index <= bint.Index()) && (index <= MAX_INDEX));

        --index;

        while ((borrow != 0) && (index < MaxIndex())) {
            ++index;

            Number_T      &left     = Storage()[index];
            const Number_T old_left = left;

            --left;
            borrow = static_cast<Number_T>(old_left == 0);
        }

        if (index > Index()) {
            SetIndex(index);
        }

        Normalize();
    }

    /**
     * @brief Subtracts another BigInt-like value across the complete destination width.
     *
     * Subtracts the source limbs from the corresponding destination limbs.
     * Any borrow remaining after the last destination limb is returned
     * separately.
     *
     * If the source has fewer limbs, the remaining destination limbs are
     * processed using only the propagated borrow.
     *
     * If the source has more limbs, limbs beyond the destination capacity
     * are ignored.
     *
     * @tparam BigInt_T Source BigInt type.
     * @param[in] bint Subtrahend, which may have a different storage capacity.
     * @return Borrow beyond the highest destination limb, either zero or one.
     *
     * @pre Both types must use the same limb width.
     * @pre Both objects must have fully initialized fixed-width storage.
     *
     * @note The active indices are neither read nor updated.
     * @note Self-aliasing is supported when both operands refer to the
     *       same BigInt object.
     * @note The returned borrow does not account for source limbs discarded
     *       beyond the destination capacity.
     * @note Afterward, call SetIndex(MaxIndex()) followed by Normalize()
     *       before using the result with active-index operations.
     */
    template <typename BigInt_T>
    QENTEM_NOINLINE Number_T SubtractFS(const BigInt_T &bint) noexcept {
        static_assert(BigInt_T::ByteWidth() == ByteWidth());

        constexpr SizeT32 MAX_INDEX = ((MaxIndex() <= BigInt_T::MaxIndex()) ? MaxIndex() : BigInt_T::MaxIndex());

        Number_T borrow = 0;
        SizeT32  index  = 0;

        do {
            Number_T      &left        = Storage()[index];
            const Number_T right       = bint.Storage()[index];
            const Number_T diff        = static_cast<Number_T>(left - right);
            const Number_T next_borrow = static_cast<Number_T>((left < right) | (diff < borrow));

            left   = static_cast<Number_T>(diff - borrow);
            borrow = next_borrow;

            ++index;
        } while (index <= MAX_INDEX);

        if constexpr (MaxIndex() > MAX_INDEX) {
            do {
                Number_T      &left        = Storage()[index];
                const Number_T next_borrow = static_cast<Number_T>(left < borrow);

                left   = static_cast<Number_T>(left - borrow);
                borrow = next_borrow;

                ++index;
            } while (index <= MaxIndex());
        }

        return borrow;
    }

    /**
     * @brief Subtracts a value only when the subtraction does not underflow.
     *
     * Computes the subtraction across the complete destination storage width.
     * If the subtraction underflows, the original value is restored.
     * Otherwise, the difference is retained.
     *
     * @code
     * if (*this >= bint) {
     *     *this -= bint;
     * } else {
     *     // The original value is preserved.
     * }
     * @endcode
     *
     * @tparam BigInt_T Subtrahend BigInt type.
     * @param[in] bint Value to subtract conditionally.
     * @return One if subtraction underflowed and the original value was
     *         restored; zero if the subtraction was applied.
     *
     * @pre Both types must use the same limb width.
     * @pre The destination capacity must be at least the source capacity.
     * @pre Both objects must have fully initialized fixed-width storage.
     *
     * @note Self-aliasing is supported when both operands refer to the
     *       same BigInt object.
     * @note The active index is neither read nor updated.
     * @note Fixed-width processing does not guarantee constant-time execution.
     * @note Afterward, call SetIndex(MaxIndex()) followed by Normalize()
     *       before using the result with active-index operations.
     */
    template <typename BigInt_T>
    QENTEM_NOINLINE Number_T SubtractConditionalFS(const BigInt_T &bint) noexcept {
        static_assert(BigInt_T::ByteWidth() == ByteWidth());
        static_assert(TotalBitWidth() >= BigInt_T::TotalBitWidth());

        // Subtract first. A borrow means the original value was too small.
        const Number_T borrow = SubtractFS(bint);

        // Restore the subtrahend only on underflow.
        volatile const Number_T restore = borrow;
        const Number_T          mask    = static_cast<Number_T>(Number_T{0} - restore);

        constexpr SizeT32 SOURCE_MAX_INDEX = BigInt_T::MaxIndex();

        Number_T carry = 0;
        SizeT32  index = 0;

        do {
            const Number_T left    = Storage()[index];
            const Number_T other   = static_cast<Number_T>(bint.Storage()[index] & mask);
            const Number_T sum     = static_cast<Number_T>(left + other);
            const Number_T carry_a = static_cast<Number_T>(sum < left);
            const Number_T result  = static_cast<Number_T>(sum + carry);
            const Number_T carry_b = static_cast<Number_T>(result < sum);

            Storage()[index] = result;
            carry            = static_cast<Number_T>(carry_a | carry_b);

            ++index;
        } while (index <= SOURCE_MAX_INDEX);

        if constexpr (MaxIndex() > SOURCE_MAX_INDEX) {
            do {
                const Number_T left   = Storage()[index];
                const Number_T result = static_cast<Number_T>(left + carry);

                Storage()[index] = result;
                carry            = static_cast<Number_T>(result < left);

                ++index;
            } while (index <= MaxIndex());
        }

        return borrow;
    }

    /**
     * @brief Replaces this value with a larger source value minus the current value.
     *
     * Computes @c *this = @p bint - @c *this. The source is read from its
     * least-significant limb upward, and the result is stored in this object.
     * The active index is extended to the source's active range and normalized.
     *
     * @tparam BigInt_T Type of the minuend.
     * @param[in] bint Minuend.
     *
     * @pre Both types must use the same limb width.
     * @pre This BigInt must have at least the storage capacity of @p bint.
     * @pre @p bint must be greater than or equal to the original value of
     *      @c *this, so the subtraction does not underflow.
     * @pre @p bint must not alias @c *this.
     */
    template <typename BigInt_T>
    QENTEM_NOINLINE void SubtractFrom(const BigInt_T &bint) noexcept {
        static_assert(BigInt_T::ByteWidth() == ByteWidth());
        static_assert(TotalBitWidth() >= BigInt_T::TotalBitWidth());

        const SizeT32 source_index = bint.Index();

        Number_T borrow = 0;
        SizeT32  index  = 0;

        do {
            const Number_T left  = bint.Storage()[index];
            const Number_T right = Storage()[index];
            const Number_T diff  = static_cast<Number_T>(left - right);

            const Number_T next_borrow = static_cast<Number_T>((left < right) | (diff < borrow));

            Storage()[index] = static_cast<Number_T>(diff - borrow);
            borrow           = next_borrow;

            ++index;
        } while (index <= source_index);

        // Precondition: bint >= *this, so the final borrow is zero.
        if (source_index > Index()) {
            SetIndex(source_index);
        }

        Normalize();
    }

    /**
     * @brief Subtracts this BigInt from another BigInt across the complete
     *        destination width.
     *
     * Replaces the current value with the difference between @p bint and
     * its original value.
     *
     * The subtraction processes the source capacity first, followed by
     * any remaining destination limbs to complete the operation.
     *
     * @tparam BigInt_T Minuend BigInt type.
     * @param[in] bint Minuend.
     * @return Borrow beyond the highest destination limb, zero when the
     *         preconditions are satisfied.
     *
     * @pre Both types must use the same limb width.
     * @pre The destination capacity must be at least the source capacity.
     * @pre @p bint must be greater than or equal to the original value of
     *      @c *this.
     * @pre Both objects must have fully initialized fixed-width storage.
     *
     * @note The active indices are neither read nor updated.
     * @note Self-aliasing is supported when both operands refer to the
     *       same BigInt object.
     * @note Afterward, call SetIndex(MaxIndex()) followed by Normalize()
     *       before using the result with active-index operations.
     */
    template <typename BigInt_T>
    QENTEM_NOINLINE Number_T SubtractFromFS(const BigInt_T &bint) noexcept {
        static_assert(BigInt_T::ByteWidth() == ByteWidth());
        static_assert(TotalBitWidth() >= BigInt_T::TotalBitWidth());

        constexpr SizeT32 SOURCE_MAX_INDEX = BigInt_T::MaxIndex();

        Number_T borrow = 0;
        SizeT32  index  = 0;

        // Process the complete source capacity.
        do {
            const Number_T left  = bint.Storage()[index];
            const Number_T right = Storage()[index];

            const Number_T diff        = static_cast<Number_T>(left - right);
            const Number_T next_borrow = static_cast<Number_T>((left < right) | (diff < borrow));

            Storage()[index] = static_cast<Number_T>(diff - borrow);

            borrow = next_borrow;

            ++index;
        } while (index <= SOURCE_MAX_INDEX);

        if constexpr (MaxIndex() > SOURCE_MAX_INDEX) {
            while (index <= MaxIndex()) {
                const Number_T right = Storage()[index];
                // Remaining destination limbs have a zero source limb.
                const Number_T next_borrow = static_cast<Number_T>((right != 0) | borrow);

                Storage()[index] = next_borrow;

                borrow = next_borrow;

                ++index;
            }
        }

        return borrow;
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
     * @brief Computes the requested low limbs of a product.
     *
     * Computes @c *this * @p bint and writes at most @p result_limb_count
     * least-significant limbs to @p result. The requested count is clamped to
     * the destination capacity and to the number of limbs that can contain
     * the product. The previous active destination value is cleared before
     * the new result is accumulated, and the result is normalized afterward.
     *
     * This is a variable-time, active-limb operation. It is intended for
     * truncated products such as the low portion used by Barrett reduction.
     *
     * @tparam BigInt_Result_T Destination BigInt type.
     * @tparam BigInt_Right_T Right-hand multiplicand type.
     * @param[out] result Receives the low product limbs.
     * @param[in] bint Right-hand multiplicand.
     * @param[in] result_limb_count Maximum number of low result limbs to write.
     *
     * @pre All types must use the same limb width.
     * @pre @p result must not alias either multiplicand.
     *
     * @note A count of zero clears @p result and produces zero.
     * @note Product bits above the requested output range are discarded.
     */
    template <typename BigInt_Result_T, typename BigInt_Right_T>
    QENTEM_NOINLINE void MultiplyLow(BigInt_Result_T &result, const BigInt_Right_T &bint,
                                     SizeT32 result_limb_count) const noexcept {
        static_assert(BigInt_Result_T::ByteWidth() == ByteWidth());
        static_assert(BigInt_Right_T::ByteWidth() == ByteWidth());

        const Number_T *storage_a;
        const Number_T *storage_b;

        SizeT32 max_index_a;
        SizeT32 max_index_b;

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

        Number_T *storage_result = result.Storage();

        constexpr SizeT32 MAX_INDEX_RESULT = BigInt_Result_T::MaxIndex();

        SizeT32 clear_index = result.Index();

        // Clear the previous active result before writing a possibly shorter one.
        result.Clear();

        if (result_limb_count != 0) {
            // Limit the requested output to the available destination capacity.
            if (result_limb_count > (MAX_INDEX_RESULT + 1U)) {
                result_limb_count = (MAX_INDEX_RESULT + 1U);
            }

            // Highest destination limb that can be written.
            SizeT32 max_output_index = (result_limb_count - 1U);

            // The product itself might be shorter than the requested output.
            const SizeT32 max_product_index = (max_index_a + max_index_b + 1U);

            if (max_output_index > max_product_index) {
                max_output_index = max_product_index;
            }

            // Clear any additional limbs needed by the new product.
            while (clear_index < max_output_index) {
                ++clear_index;
                storage_result[clear_index] = 0;
            }

            result.SetIndex(max_output_index);

            SizeT32 index_a = 0;

            while ((index_a <= max_index_a) && (index_a <= max_output_index)) {
                SizeT32 last_index_b = max_index_b;

                const SizeT32 available = (max_output_index - index_a);

                if (last_index_b > available) {
                    last_index_b = available;
                }

                Number_T carry   = 0;
                SizeT32  index_b = 0;

                while (index_b <= last_index_b) {
                    const SizeT32 result_index = (index_a + index_b);

                    Number_T low = storage_a[index_a];

                    carry = DoubleWidthArithmetic<Number_T, BitWidth()>::MultiplyAdd(
                        low, storage_b[index_b], storage_result[result_index], carry);

                    storage_result[result_index] = low;

                    ++index_b;
                }

                if ((last_index_b == max_index_b) && (carry != 0)) {
                    SizeT32 carry_index = (index_a + index_b);

                    while ((carry != 0) && (carry_index <= max_output_index)) {
                        Number_T &current = storage_result[carry_index];

                        const Number_T previous = current;

                        current = static_cast<Number_T>(previous + carry);
                        carry   = static_cast<Number_T>(current < previous);

                        ++carry_index;
                    }
                }

                ++index_a;
            }

            result.Normalize();
        }
    }

    /**
     * @brief Computes the product after discarding a specified number of low limbs.
     *
     * Multiplies the operands, discards the least-significant
     * @p skip_limb_count product limbs, and writes the remaining product
     * beginning at destination limb zero. The output is truncated if it
     * exceeds the destination capacity.
     *
     * For suitable skip counts, the routine first computes the retained
     * diagonals and uses a bound on omitted lower-product contributions to
     * decide whether that result is exact. If the bound is inconclusive, it
     * falls back to the exact truncated-product kernel. This optimization and
     * its fallback are variable-time.
     *
     * @tparam BigInt_Result_T Destination BigInt type.
     * @tparam BigInt_Right_T Right-hand multiplicand type.
     * @param[out] result Receives the retained high product limbs.
     * @param[in] bint Right-hand multiplicand.
     * @param[in] skip_limb_count Number of least-significant product limbs to discard.
     *
     * @pre All types must use the same limb width.
     * @pre @p skip_limb_count must not exceed the destination limb count;
     *      the exact fallback uses this bound for its temporary low-limb area.
     * @pre @p result must not alias either multiplicand.
     *
     * @note A skip count of zero requests the low product beginning at limb
     *       zero, subject to destination truncation.
     * @note The result is normalized before returning.
     */
    template <typename BigInt_Result_T, typename BigInt_Right_T>
    QENTEM_NOINLINE void MultiplyHigh(BigInt_Result_T &result, const BigInt_Right_T &bint,
                                      SizeT32 skip_limb_count) const noexcept {
        static_assert(BigInt_Result_T::ByteWidth() == ByteWidth());
        static_assert(BigInt_Right_T::ByteWidth() == ByteWidth());

        constexpr SizeT32 MAX_INDEX_RESULT = BigInt_Result_T::MaxIndex();
        constexpr SizeT32 RESULT_LIMBS     = (MAX_INDEX_RESULT + 1U);

        constexpr SizeT64 HALF_RADIX = (SizeT64{1} << (BitWidth() - 1U));

        const Number_T *storage_a = Storage();
        const Number_T *storage_b = bint.Storage();

        SizeT32 max_index_a = Index();
        SizeT32 max_index_b = bint.Index();

        Number_T *storage_result = result.Storage();

        // Use the longer operand as the outer loop.
        if (max_index_a < max_index_b) {
            const Number_T *temp_storage = storage_a;
            storage_a                    = storage_b;
            storage_b                    = temp_storage;

            const SizeT32 temp_index = max_index_a;
            max_index_a              = max_index_b;
            max_index_b              = temp_index;
        }

        // No low limbs are discarded when skip is zero.
        // The exact fallback handles this case as well.

        const SizeT64 ERROR_BOUND       = (static_cast<SizeT64>(skip_limb_count) * 2U) - 3U;
        const SizeT32 max_product_index = ((skip_limb_count + RESULT_LIMBS) - 1U);
        const bool    use_precise_high  = (skip_limb_count >= 2U) && (ERROR_BOUND < HALF_RADIX);

        if (use_precise_high) {
            // Clear the high result.
            {
                SizeT32 index = 0;

                do {
                    storage_result[index] = 0;
                    ++index;
                } while (index < RESULT_LIMBS);
            }

            result.SetIndex(MAX_INDEX_RESULT);

            Number_T guard = 0;

            // Calculate product diagonals starting at skip_limb_count - 1.
            {
                SizeT32 index_a = 0;

                while ((index_a <= max_index_a) && (index_a <= max_product_index)) {
                    const SizeT32 first_index_b =
                        (index_a < (skip_limb_count - 1U)) ? (skip_limb_count - 1U - index_a) : 0U;

                    SizeT32 last_index_b = max_index_b;

                    const SizeT32 available = (max_product_index - index_a);

                    if (last_index_b > available) {
                        last_index_b = available;
                    }

                    if (first_index_b <= last_index_b) {
                        Number_T carry   = 0;
                        SizeT32  index_b = first_index_b;

                        while (index_b <= last_index_b) {
                            const SizeT32 high_index = (index_a + index_b - (skip_limb_count - 1U));

                            Number_T &current = (high_index == 0U) ? guard : storage_result[high_index - 1U];
                            Number_T  low     = storage_a[index_a];

                            carry = DoubleWidthArithmetic<Number_T, BitWidth()>::MultiplyAdd(low, storage_b[index_b],
                                                                                             current, carry);

                            current = low;

                            ++index_b;
                        }

                        if ((last_index_b == max_index_b) && (carry != 0)) {
                            SizeT32 carry_index = (index_a + index_b - (skip_limb_count - 1U));

                            while ((carry != 0) && (carry_index <= RESULT_LIMBS)) {
                                Number_T &current = storage_result[carry_index - 1U];

                                const Number_T previous = current;

                                current = static_cast<Number_T>(previous + carry);
                                carry   = static_cast<Number_T>(current < previous);

                                ++carry_index;
                            }
                        }
                    }

                    ++index_a;
                }
            }

            // Add the high halves of the diagonal skip_limb_count - 2.
            {
                SizeT32 index_a = 0;

                while (index_a < (skip_limb_count - 1U)) {
                    const SizeT32 index_b = (skip_limb_count - 2U - index_a);

                    if ((index_a <= max_index_a) && (index_b <= max_index_b)) {
                        const Number_T high = DoubleWidthArithmetic<Number_T, BitWidth()>::MultiplyHigh(
                            storage_a[index_a], storage_b[index_b]);

                        const Number_T previous = guard;

                        guard = static_cast<Number_T>(guard + high);

                        Number_T carry       = static_cast<Number_T>(guard < previous);
                        SizeT32  carry_index = 0;

                        while ((carry != 0) && (carry_index < RESULT_LIMBS)) {
                            Number_T &current = storage_result[carry_index];

                            const Number_T previous_result = current;

                            current = static_cast<Number_T>(current + carry);
                            carry   = static_cast<Number_T>(current < previous_result);

                            ++carry_index;
                        }
                    }

                    ++index_a;
                }
            }

            // The omitted lower contribution is bounded by ERROR_BOUND.
            const Number_T max_limb    = static_cast<Number_T>(-1);
            const Number_T guard_limit = static_cast<Number_T>(max_limb - static_cast<Number_T>(ERROR_BOUND - 1U));

            if (guard > guard_limit) {
                multiplyHighExact(result, bint, skip_limb_count);
            } else {
                result.Normalize();
            }
        } else {
            multiplyHighExact(result, bint, skip_limb_count);
        }
    }

    /**
     * @brief Accumulates two limb products and incoming carry limbs.
     *
     * Computes the three-limb sum of two limb products, an existing
     * accumulator, a low-limb carry, and a carry entering the middle limb.
     * The least-significant limb is written to @p low, the middle limb is
     * returned, and the most-significant limb is written to @p upper.
     * The result fits in three limbs for all unsigned limb inputs.
     *
     * @param[in] a First multiplicand of the first product.
     * @param[in] b Second multiplicand of the first product.
     * @param[in] c First multiplicand of the second product.
     * @param[in] d Second multiplicand of the second product.
     * @param[in] accumulator Existing low-limb value.
     * @param[in] carry Incoming carry in the low limb.
     * @param[in] carry_high Incoming carry in the middle limb.
     * @param[out] low Receives the least-significant result limb.
     * @param[out] upper Receives the most-significant result limb.
     * @return Middle result limb.
     *
     * @pre @p low and @p upper must refer to distinct variables.
     */
    QENTEM_INLINE static Number_T MultiplyAdd(Number_T a, Number_T b, Number_T c, Number_T d, Number_T accumulator,
                                              Number_T carry, Number_T carry_high, Number_T &low,
                                              Number_T &upper) noexcept {
        low             = a;
        Number_T middle = DoubleWidthArithmetic<Number_T, BitWidth()>::MultiplyAdd(low, b, accumulator, carry);

        Number_T       low_b  = c;
        const Number_T high_b = DoubleWidthArithmetic<Number_T, BitWidth()>::Multiply(low_b, d);

        const Number_T previous_low = low;
        low                         = static_cast<Number_T>(low + low_b);
        const Number_T low_carry    = static_cast<Number_T>(low < previous_low);

        upper = 0;
        {
            const Number_T previous = middle;
            middle                  = static_cast<Number_T>(middle + high_b);
            upper                   = static_cast<Number_T>(upper + static_cast<Number_T>(middle < previous));
        }
        {
            const Number_T previous = middle;
            middle                  = static_cast<Number_T>(middle + carry_high);
            upper                   = static_cast<Number_T>(upper + static_cast<Number_T>(middle < previous));
        }
        {
            const Number_T previous = middle;
            middle                  = static_cast<Number_T>(middle + low_carry);
            upper                   = static_cast<Number_T>(upper + static_cast<Number_T>(middle < previous));
        }

        return middle;
    }

    /**
     * @brief Multiplies this BigInt by another BigInt and stores the low product limbs.
     *
     * Computes the product and writes the least-significant limbs that fit
     * in @p result. Product limbs beyond the destination capacity are
     * discarded. The operation uses the operands' active ranges and is
     * variable-time. The destination is cleared before accumulation and
     * normalized afterward.
     *
     * @tparam BigInt_Result_T Destination BigInt type.
     * @tparam BigInt_Right_T Right-hand multiplicand type.
     * @param[out] result Receives the truncated product.
     * @param[in] bint Right-hand multiplicand.
     *
     * @pre All types must use the same limb width.
     * @pre @p result must not alias either multiplicand.
     */
    template <typename BigInt_Result_T, typename BigInt_Right_T>
    QENTEM_INLINE void Multiply(BigInt_Result_T &result, const BigInt_Right_T &bint) const noexcept {
        MultiplyLow(result, bint, (BigInt_Result_T::MaxIndex() + 1U));
    }

    /**
     * @brief Multiplies two BigInts using their complete fixed storage widths.
     *
     * Computes the complete product using every limb in both operands,
     * including limbs containing zero.
     *
     * The destination is cleared before multiplication. All multiplication
     * loops process the entire allocated storage capacity rather than
     * relying on the active indices.
     *
     * @tparam BigInt_Result_T Destination BigInt type.
     * @tparam BigInt_Right_T Right-hand operand type.
     * @param[out] result Receives the complete product.
     * @param[in] bint Right-hand multiplicand.
     *
     * @pre All types must use the same limb width.
     * @pre The destination capacity must be at least the sum of the
     *      operand capacities.
     * @pre Both operands must have fully initialized fixed-width storage.
     * @pre @p result must not alias either operand.
     *
     * @note No operand or destination active index is read or updated.
     * @note Afterward, call SetIndex(BigInt_Result_T::MaxIndex())
     *       followed by Normalize() on @p result before using it with
     *       active-index operations.
     *
     * @warning Fixed-width processing and fixed loop bounds do not
     *          guarantee constant-time execution on every compiler
     *          and target.
     */
    template <typename BigInt_Result_T, typename BigInt_Right_T>
    QENTEM_NOINLINE void MultiplyFS(BigInt_Result_T &result, const BigInt_Right_T &bint) const noexcept {
        static_assert(BigInt_Result_T::ByteWidth() == ByteWidth());
        static_assert(BigInt_Right_T::ByteWidth() == ByteWidth());
        static_assert(BigInt_Result_T::TotalBitWidth() >= (TotalBitWidth() + BigInt_Right_T::TotalBitWidth()));

        constexpr SizeT32 MAX_INDEX_A      = MaxIndex();
        constexpr SizeT32 MAX_INDEX_B      = BigInt_Right_T::MaxIndex();
        constexpr SizeT32 MAX_RESULT_INDEX = BigInt_Result_T::MaxIndex();

        const Number_T *storage_a = Storage();
        const Number_T *storage_b = bint.Storage();

        Number_T *storage_result = result.Storage();

        // Clear the entire destination using its allocated storage capacity.
        {
            SizeT32 index = 0;

            do {
                storage_result[index] = 0;
                ++index;
            } while (index <= MAX_RESULT_INDEX);
        }

        SizeT32 index_a = 0;

        do {
            Number_T carry   = 0;
            SizeT32  index_b = 0;

            do {
                const SizeT32 result_index = (index_a + index_b);
                Number_T      low          = storage_a[index_a];

                // a[i] * b[j] + result[i + j] + carry.
                // The low limb replaces 'low'; the returned high limb becomes
                // the carry for the next column. This combines the two carry
                // additions into one double-width multiply-accumulate.
                carry = DoubleWidthArithmetic<Number_T, BitWidth()>::MultiplyAdd(low, storage_b[index_b],
                                                                                 storage_result[result_index], carry);

                storage_result[result_index] = low;

                ++index_b;
            } while (index_b <= MAX_INDEX_B);

            // This limb is not written by any earlier row: earlier rows reach
            // at most index_a + MAX_INDEX_B. Assigning the carry is therefore
            // correct and does not require data-dependent carry propagation.
            storage_result[index_a + (MAX_INDEX_B + 1U)] = carry;

            ++index_a;
        } while (index_a <= MAX_INDEX_A);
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
     * The destination must have capacity for the complete square. The result
     * is cleared before calculation and normalized after all diagonal and
     * cross-product contributions have been accumulated.
     *
     * @tparam BigInt_T Type of the destination BigInt.
     * @param[out] result Receives the complete square.
     *
     * @pre The source and destination must use the same limb width.
     * @pre The destination capacity must be at least twice the source capacity.
     * @pre @p result must not alias @c *this.
     */
    template <typename BigInt_T>
    void Square(BigInt_T &result) const noexcept {
        static_assert(BigInt_T::ByteWidth() == ByteWidth());
        static_assert(BigInt_T::TotalBitWidth() >= (TotalBitWidth() * 2U));

        const SizeT32   max_index        = Index();
        const Number_T *storage          = Storage();
        const SizeT32   result_max_index = ((max_index << 1U) + 1U);

        Number_T *storage_result = result.Storage();

        SizeT32 clear_index = result.Index();

        // Clear all previously active limbs.
        result.Clear();

        // Clear any additional limbs needed by the new result.
        while (clear_index < result_max_index) {
            ++clear_index;
            storage_result[clear_index] = 0;
        }

        // Calculate the upper triangular cross-products.
        SizeT32 index_a = 0;

        while (index_a < max_index) {
            Number_T carry   = 0;
            SizeT32  index_b = (index_a + 1U);

            while (index_b <= max_index) {
                const SizeT32 current_index = (index_a + index_b);

                Number_T low = storage[index_a];

                carry = DoubleWidthArithmetic<Number_T, BitWidth()>::MultiplyAdd(low, storage[index_b],
                                                                                 storage_result[current_index], carry);

                storage_result[current_index] = low;

                ++index_b;
            }

            storage_result[index_a + max_index + 1U] = carry;

            ++index_a;
        }

        // Double the accumulated cross-products.
        {
            Number_T carry = 0;
            SizeT32  index = 0;

            do {
                const Number_T current = storage_result[index];

                storage_result[index] = static_cast<Number_T>((current << 1U) | carry);
                carry                 = static_cast<Number_T>(current >> (BitWidth() - 1U));

                ++index;
            } while (index <= result_max_index);
        }

        // Add diagonal squares.
        {
            Number_T carry = 0;
            SizeT32  index = 0;

            do {
                const SizeT32 diag_index = (index << 1U);

                Number_T low = storage[index];

                carry = DoubleWidthArithmetic<Number_T, BitWidth()>::SquareAdd(low, storage_result[diag_index], carry);

                storage_result[diag_index] = low;

                // Accumulate the high half.
                Number_T &result_high = storage_result[diag_index + 1U];

                const Number_T previous = result_high;

                result_high = static_cast<Number_T>(result_high + carry);
                carry       = static_cast<Number_T>(result_high < previous);

                ++index;
            } while (index <= max_index);
        }

        result.SetIndex(result_max_index);
        result.Normalize();
    }

    /**
     * @brief Squares this BigInt using its complete fixed storage width.
     *
     * Computes the complete square using every source limb, including
     * limbs containing zero.
     *
     * The implementation calculates diagonal products and doubled
     * off-diagonal products using the symmetry of multiplication.
     *
     * The destination is cleared before calculation. All loops process
     * the entire allocated storage capacities rather than the active index.
     *
     * @tparam BigInt_T Destination BigInt type.
     * @param[out] result Receives the complete square.
     *
     * @pre Source and destination must use the same limb width.
     * @pre The destination capacity must be at least twice the source capacity.
     * @pre The source must have fully initialized fixed-width storage.
     * @pre @p result must not alias @c *this.
     *
     * @note Neither active index is read or updated.
     * @note Afterward, call SetIndex(BigInt_T::MaxIndex()) followed by
     *       Normalize() on @p result before using it with active-index
     *       operations.
     *
     * @warning Fixed-width processing and fixed loop bounds do not
     *          guarantee constant-time execution on every compiler
     *          and target.
     */
    template <typename BigInt_T>
    QENTEM_NOINLINE void SquareFS(BigInt_T &result) const noexcept {
        static_assert(BigInt_T::ByteWidth() == ByteWidth());
        static_assert(BigInt_T::TotalBitWidth() >= (TotalBitWidth() * 2U));

        constexpr SizeT32 MAX_INDEX        = BigInt::MaxIndex();
        constexpr SizeT32 MAX_RESULT_INDEX = BigInt_T::MaxIndex();

        const Number_T *storage = Storage();

        Number_T *storage_result = result.Storage();

        // Clear the entire destination.
        {
            SizeT32 index = 0;

            do {
                storage_result[index] = 0;
                ++index;
            } while (index <= MAX_RESULT_INDEX);
        }

        // Calculate the upper triangular cross-products.
        SizeT32 index_a = 0;

        do {
            Number_T carry   = 0;
            SizeT32  index_b = (index_a + 1U);

            while (index_b <= MAX_INDEX) {
                const SizeT32 current_index = (index_a + index_b);

                Number_T low = storage[index_a];

                carry = DoubleWidthArithmetic<Number_T, BitWidth()>::MultiplyAdd(low, storage[index_b],
                                                                                 storage_result[current_index], carry);

                storage_result[current_index] = low;

                ++index_b;
            }

            storage_result[index_a + MAX_INDEX + 1U] = carry;

            ++index_a;
        } while (index_a <= MAX_INDEX);

        // Double the accumulated cross-products.
        {
            Number_T carry = 0;
            SizeT32  index = 0;

            do {
                const Number_T current = storage_result[index];

                storage_result[index] = static_cast<Number_T>((current << 1U) | carry);
                carry                 = static_cast<Number_T>(current >> (BitWidth() - 1U));

                ++index;
            } while (index <= MAX_RESULT_INDEX);
        }

        // Add diagonal squares.
        {
            Number_T carry = 0;
            SizeT32  index = 0;

            do {
                const SizeT32 diag_index = (index << 1U);

                Number_T low = storage[index];

                carry = DoubleWidthArithmetic<Number_T, BitWidth()>::SquareAdd(low, storage_result[diag_index], carry);

                storage_result[diag_index] = low;

                // Accumulate the high half.
                Number_T      &result_high = storage_result[diag_index + 1U];
                const Number_T previous    = result_high;

                result_high = static_cast<Number_T>(result_high + carry);
                carry       = static_cast<Number_T>(result_high < previous);

                ++index;
            } while (index <= MAX_INDEX);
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
     * @pre @p divisor must not be zero.
     * @pre The current object, @p remainder, and @p divisor must use the same
     *      limb width; @p remainder must have at least the capacity of
     *      @p divisor.
     * @pre The dividend and divisor must have normalized active indices.
     * @pre @p remainder must not alias the current object or @p divisor.
     *
     * @note The current object becomes the quotient and @p remainder receives
     *       the remainder.
     * @note @p divisor may alias the current object. A nonzero value divided
     *       by itself produces a quotient of one and a remainder of zero.
     *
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
        static_assert(BigInt_Remainder_T::ByteWidth() == BigInt_Divisor_T::ByteWidth());
        static_assert(BigInt_Remainder_T::TotalBitWidth() >= BigInt_Divisor_T::TotalBitWidth());

        using BiggerBigInt = BigInt<Number_T, (TotalBitWidth() + BitWidth())>;

        if (IsLess(divisor, *this)) {
            BiggerBigInt        product{};
            BigInt_Remainder_T *dividend{&remainder};
            BigInt              residual{};
            BigInt              estimate{};

            remainder.Copy(*this);

            SizeT32 divisor_highest_bit  = Platform::FindLastBit(divisor.Storage()[divisor.Index()]);
            bool divisor_is_power_of_two = (divisor.Storage()[divisor.Index()] == (Number_T{1} << divisor_highest_bit));
            bool undershot               = true;

            if (divisor_is_power_of_two) {
                estimate.SetIndex(divisor.Index());
                estimate.Storage()[divisor.Index()] = divisor.Storage()[divisor.Index()];

                divisor_is_power_of_two = IsEqual(estimate, divisor);

                estimate.Storage()[divisor.Index()] = 0;
                estimate.SetIndex(0);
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
                    estimate.ShiftRightLimb(divisor_highest_bit);
                }

                estimate.Multiply(product, divisor);

                const SizeT32 product_highest_bit = product.FindLastBit();

                if (product_highest_bit < current_highest_bit) {
                    current_highest_bit -= product_highest_bit;

                    estimate <<= current_highest_bit;
                    product <<= current_highest_bit;
                }

                if (undershot) {
                    Add(estimate);
                } else {
                    Subtract(estimate);
                }

                if (IsGreaterOrEqual(residual, product)) {
                    residual.Subtract(product);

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
                product.Subtract(residual);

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

            // Calculate the final remainder using full-width storage.
            Multiply(product, divisor);
            dividend->Subtract(product);
            // remainder is dividend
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
     * @tparam BigInt_Mu_T BigInt type used to store the reciprocal.
     * @param[out] mu Receives the computed reciprocal.
     * @param[in] modulus Nonzero modulus used to compute the reciprocal.
     *
     * @pre @p modulus must be nonzero and have a normalized active index.
     * @pre @p mu must use the same limb width as this BigInt.
     * @pre @p mu must have at least two additional limbs beyond this BigInt's
     *      capacity, as required by the storage-capacity constraint.
     *
     * @note The modulus is setup data. This routine uses ordinary division
     *       and has value-dependent execution time.
     */
    template <typename BigInt_Mu_T>
    static void ComputeBarrettMu(BigInt_Mu_T &mu, const BigInt &modulus) noexcept {
        static_assert(BigInt_Mu_T::ByteWidth() == ByteWidth());
        static_assert(BigInt_Mu_T::TotalBitWidth() >= (TotalBitWidth() + (BitWidth() * 2U)),
                      "Barrett reciprocal requires two additional limbs.");

        using BiggerBigInt = BigInt<Number_T, ((TotalBitWidth() * 2U) + BitWidth())>;

        BiggerBigInt remainder{};
        BiggerBigInt numerator{};

        const SizeT32 k     = (modulus.Index() + 1U);
        const SizeT32 index = (k * 2U);

        numerator.SetIndex(index);
        numerator.Storage()[index] = Number_T{1};

        numerator.Divide(remainder, modulus);

        mu.Copy(numerator);
    }

    /**
     * @brief Reduces the current value modulo a modulus using Barrett reduction.
     *
     * Replaces the current value with its remainder modulo @p modulus. The
     * reciprocal must have been computed for that exact modulus by
     * ComputeBarrettMu().
     *
     * For an input smaller than @c B^(2k), the standard Barrett reduction is
     * used directly. Wider inputs are reduced one limb at a time:
     *
     * @code
     * r = 0;
     * for (i = most_significant_limb; i >= 0; --i) {
     *     r = (r * B) + input[i];
     *     BarrettReduce(r);
     * }
     * @endcode
     *
     * @param[in] modulus Nonzero modulus used for the reduction.
     * @param[in] mu Precomputed Barrett reciprocal for exactly this modulus.
     *
     * @pre @p modulus must be nonzero and normalized.
     * @pre @p mu must be the reciprocal computed for @p modulus.
     * @pre The destination must have at least twice the modulus capacity.
     * @pre @p modulus and @p mu must not alias @c *this.
     *
     */
    template <typename BigInt_Modulus_T, typename BigInt_Mu_T>
    QENTEM_NOINLINE void ReduceBarrett(const BigInt_Modulus_T &modulus, const BigInt_Mu_T &mu) noexcept {
        static_assert(BigInt_Modulus_T::ByteWidth() == ByteWidth());
        static_assert(BigInt_Mu_T::ByteWidth() == ByteWidth());

        static_assert(TotalBitWidth() >= (BigInt_Modulus_T::TotalBitWidth() * 2U),
                      "Barrett input must be at least twice the modulus capacity.");

        static_assert(BigInt_Mu_T::TotalBitWidth() >= (BigInt_Modulus_T::TotalBitWidth() + (BitWidth() * 2U)),
                      "Barrett reciprocal requires two additional limbs.");

        using QBigInt = BigInt<Number_T, (BigInt_Modulus_T::TotalBitWidth() + BitWidth())>;

        if (modulus.IsNotZero()) {
            const SizeT32 k = (modulus.Index() + 1U);

            // This core is called only with a value smaller than B^(2k).
            // Keeping it in one place prevents the chunked path from recursing.
            auto reduce_core = [&modulus, &mu, k](BigInt &value) noexcept {
                if (IsGreater(value, modulus)) {
                    const SizeT32 k_p1 = (k + 1U);

                    QBigInt q1{};
                    QBigInt q3{};

                    // q1 = floor(x / B^(k - 1)).
                    q1.CopyRange(value, (k - 1U), (value.Index() - (k - 1U) + 1U));

                    // q3 = floor((q1 * mu) / B^(k + 1)).
                    q1.MultiplyHigh(q3, mu, k_p1);

                    // q1 = (q3 * modulus) mod B^(k + 1).
                    q3.MultiplyLow(q1, modulus, k_p1);

                    q1.SetIndex(k);
                    q1.Normalize();

                    // r1 = x mod B^(k + 1).
                    while (value.index_ >= k_p1) {
                        value.Storage()[value.index_] = 0;
                        --value.index_;
                    }

                    value.SetIndex(k);

                    // r = (r1 - r2) mod B^(k + 1).
                    value.Subtract(q1);

                    value.SetIndex(k);
                    value.Normalize();

                    // Barrett's error bound requires at most two corrections.
                    if (IsGreaterOrEqual(value, modulus)) {
                        value.Subtract(modulus);
                    }

                    if (IsGreaterOrEqual(value, modulus)) {
                        value.Subtract(modulus);
                    }

                    value.Normalize();
                } else if (IsEqual(value, modulus)) {
                    value.Clear();
                }
            };

            // A normalized value has index >= 2k exactly when it is outside
            // the range [0, B^(2k)). Reduce it from the most-significant limb.
            if (Index() >= (k * 2U)) {
                BigInt source{*this};

                Clear();

                SizeT32 source_index = source.Index();

                while (true) {
                    // Form (remainder * B) + next_limb by shifting one limb.
                    const SizeT32 old_index = Index();
                    SizeT32       index     = (old_index + 1U);

                    while (index != 0U) {
                        Storage()[index] = Storage()[index - 1U];
                        --index;
                    }

                    Storage()[0] = source.Storage()[source_index];
                    SetIndex(old_index + 1U);
                    Normalize();

                    reduce_core(*this);

                    if (source_index == 0U) {
                        break;
                    }

                    --source_index;
                }
            } else {
                reduce_core(*this);
            }
        }
    }

    /**
     * @brief Computes modular exponentiation using a precomputed Barrett reciprocal.
     *
     * Replaces the current value with @c this^exponent mod modulus. The
     * exponent is consumed from its least-significant limb.
     *
     * The base is first reduced with Barrett reduction. Subsequent products
     * and squares use a double-width temporary and the same reciprocal.
     *
     * @tparam BigInt_Mu_T BigInt type used to store the Barrett reciprocal.
     * @param[in,out] exponent Exponent, shifted right until its value is one.
     *                        A zero exponent remains zero.
     * @param[in] modulus Nonzero modulus used for the reduction.
     * @param[in] mu Barrett reciprocal computed for exactly @p modulus.
     *
     * @pre @p modulus must be nonzero and have a normalized active index.
     * @pre @p mu must use the same limb width, be nonzero, have a normalized
     *      active index, sufficient capacity, and correspond to exactly
     *      @p modulus.
     * @pre @p exponent must have a normalized active index.
     * @pre @p exponent must not alias the current object or @p modulus.
     * @pre @p exponent must not alias @p mu.
     *
     * @note The current value is the base and is replaced with the result. It
     *       may also be the same object as @p modulus; in that case the result
     *       replaces the modulus value.
     * @note A zero exponent produces @c 1 mod modulus (zero when modulus is
     *       one).
     * @warning This is variable-time arithmetic and is not suitable for
     *          secret exponents.
     */
    template <typename BigInt_Mu_T>
    void ModExpBarrett(BigInt &exponent, const BigInt &modulus, const BigInt_Mu_T &mu) noexcept {
        static_assert(BigInt_Mu_T::ByteWidth() == ByteWidth());
        static_assert(BigInt_Mu_T::TotalBitWidth() >= (TotalBitWidth() + (BitWidth() * 2U)),
                      "Barrett reciprocal requires two additional limbs.");

        using BiggerBigInt = BigInt<Number_T, (TotalBitWidth() * 2U)>;

        if (modulus.IsNotZero()) {
            if (exponent.IsNotZero()) {
                if (mu.IsNotZero()) {
                    BigInt       base{};
                    BigInt       result{};
                    BiggerBigInt product{};
                    BiggerBigInt reduced_base{};
                    bool         result_initialized = false;

                    // The wider temporary also permits chunked reduction when
                    // the original base exceeds B^(2k) for a narrow modulus.
                    reduced_base.Copy(*this);
                    reduced_base.ReduceBarrett(modulus, mu);
                    base.Copy(reduced_base);

                    // Right-to-left binary exponentiation. The first set bit
                    // copies base instead of multiplying 1 * base.
                    while (exponent.IsNotZero()) {
                        if ((exponent.Storage()[0] & Number_T{1}) != 0) {
                            if (result_initialized) {
                                result.Multiply(product, base);
                                product.ReduceBarrett(modulus, mu);
                                result.Copy(product);
                            } else {
                                result.Copy(base);
                                result_initialized = true;
                            }
                        }

                        // Preserve the historical consumed-exponent state:
                        // the final bit remains as one rather than shifting
                        // the caller's exponent all the way to zero.
                        if (exponent != Number_T{1}) {
                            exponent.ShiftRightLimb(1U);
                            base.Square(product);
                            product.ReduceBarrett(modulus, mu);
                            base.Copy(product);
                        } else {
                            break;
                        }
                    }

                    Copy(result);
                }
            } else {
                // Read the modulus before replacing the base because the two
                // arguments are allowed to refer to the same object.
                const bool modulus_is_one = (modulus == Number_T{1});

                *this = Number_T{1};

                if (modulus_is_one) {
                    Clear();
                }
            }
        }
    }

    /**
     * @brief Computes modular exponentiation using Barrett reduction.
     *
     * Computes the reciprocal once, then delegates to the overload accepting
     * a precomputed reciprocal. The only general BigInt division is in this
     * one-time reciprocal setup.
     *
     * @param[in,out] exponent Exponent, shifted right until its value is one.
     *                        A zero exponent remains zero.
     * @param[in] modulus Nonzero modulus used for the reduction.
     *
     * @pre @p modulus must be nonzero and have a normalized active index.
     * @pre @p exponent must have a normalized active index.
     * @pre @p exponent must not alias the current object or @p modulus.
     *
     * @note The current value is the base and is replaced with the result. It
     *       may also be the same object as @p modulus; in that case the result
     *       replaces the modulus value.
     * @note A zero exponent produces @c 1 mod modulus (zero when modulus is
     *       one).
     * @warning This is variable-time arithmetic and is not suitable for
     *          secret exponents.
     */
    void ModExpBarrett(BigInt &exponent, const BigInt &modulus) noexcept {
        using BarrettMu = BigInt<Number_T, (TotalBitWidth() + (BitWidth() * 2U))>;

        if (modulus.IsNotZero()) {
            if (exponent.IsNotZero()) {
                BarrettMu mu{};
                ComputeBarrettMu(mu, modulus);
                ModExpBarrett(exponent, modulus, mu);
            } else {
                // Read the modulus before replacing the base because the two
                // arguments are allowed to refer to the same object.
                const bool modulus_is_one = (modulus == Number_T{1});

                *this = Number_T{1};

                if (modulus_is_one) {
                    Clear();
                }
            }
        }
    }

    /**
     * @brief Computes modular exponentiation.
     *
     * Uses Barrett reduction with a reciprocal computed once for the supplied
     * modulus.
     *
     * @param[in,out] exponent Exponent, shifted right until its value is one.
     *                        A zero exponent remains zero.
     * @param[in] modulus Nonzero modulus used for the reduction.
     *
     * @pre @p modulus must be nonzero and have a normalized active index.
     * @pre @p exponent must have a normalized active index.
     * @pre @p exponent must not alias the current object or @p modulus.
     *
     * @note The current value is the base and is replaced with the result. It
     *       may also be the same object as @p modulus; in that case the result
     *       replaces the modulus value.
     * @note A zero exponent produces @c 1 mod modulus (zero when modulus is
     *       one).
     * @warning This is variable-time arithmetic and is not suitable for
     *          secret exponents.
     */
    void ModExp(BigInt &exponent, const BigInt &modulus) noexcept {
        ModExpBarrett(exponent, modulus);
    }

    /**
     * @brief Computes modular multiplication.
     *
     * Replaces the current value with:
     *
     * @code
     * *this = (*this * right) mod modulus
     * @endcode
     *
     * The complete product is calculated in a temporary BigInt with twice
     * the destination's storage capacity. The product is then divided by
     * @p modulus, and the remainder replaces the current value.
     *
     * @tparam BigInt_Modulus_T BigInt type used for the modulus.
     *
     * @param[in] right Right-hand multiplicand.
     * @param[in] modulus Nonzero modulus used for reduction.
     *
     * @pre @p modulus must use the same limb width as the current BigInt.
     * @pre The modulus storage capacity must not exceed the current
     *      BigInt's storage capacity.
     * @pre @p modulus must not alias @c *this, which receives the remainder.
     *
     * @note @p right may alias @c *this because the complete product is
     *       calculated in a separate temporary before the current value
     *       is modified.
     * @note A zero modulus causes the operation to be skipped, leaving
     *       the current value unchanged.
     * @note A modulus of one is valid and produces zero.
     */
    template <typename BigInt_Modulus_T>
    void ModMul(const BigInt &right, const BigInt_Modulus_T &modulus) noexcept {
        using BiggerBigInt = BigInt<Number_T, (TotalBitWidth() * 2U)>;

        if (modulus.IsNotZero()) {
            BiggerBigInt product{};

            Multiply(product, right);

            product.Divide(*this, modulus);
        }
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
     * @pre @p modulus and @p mu must be nonzero and have normalized active
     *      indices.
     * @pre @p modulus must use the same limb width and must not have greater
     *      storage capacity than the current BigInt.
     * @pre @p mu must use the same limb width, have at least two limbs more
     *      capacity than @p modulus, and correspond to exactly @p modulus.
     *
     * @note @p right may alias the current object because the full product is
     *       computed before the current value is replaced.
     * @note @p modulus may alias the current object; the current value is not
     *       replaced until the product has been reduced.
     * @note If either @p modulus or @p mu is zero, the operation is skipped
     *       and the current value remains unchanged.
     */
    template <typename BigInt_Modulus_T, typename BigInt_Mu_T>
    void ModMulBarrett(const BigInt &right, const BigInt_Modulus_T &modulus, const BigInt_Mu_T &mu) noexcept {
        static_assert(BigInt_Mu_T::ByteWidth() == ByteWidth());
        static_assert(BigInt_Mu_T::TotalBitWidth() >= (BigInt_Modulus_T::TotalBitWidth() + (BitWidth() * 2U)),
                      "Barrett reciprocal requires two additional limbs.");
        using BiggerBigInt = BigInt<Number_T, (TotalBitWidth() * 2U)>;

        static_assert(BiggerBigInt::TotalBitWidth() >= (BigInt_Modulus_T::TotalBitWidth() * 2U),
                      "The product temporary must be at least twice the modulus capacity.");

        if (modulus.IsNotZero() && mu.IsNotZero()) {
            BiggerBigInt product{};

            Multiply(product, right);
            product.ReduceBarrett(modulus, mu);

            Copy(product);
        }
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
     * @pre The current object, @p remainder, and @p right must be three
     *      distinct objects.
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
     * @pre @p right must not alias the current object.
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
     * @pre @p right must not alias the current object.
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
     * @brief Computes the modular multiplicative inverse.
     *
     * Computes @c x such that @c (*this * x) mod modulus == 1 using the
     * binary Extended GCD algorithm. The algorithm uses shifts, comparisons,
     * additions and subtractions instead of quotient/remainder operations.
     * Signed, double-width Bézout coefficients allow the method to support
     * both odd and even moduli.
     *
     * If an inverse exists, the current value is replaced with its canonical
     * representative in [0, modulus). Otherwise, the current value is replaced
     * with gcd(original_value, modulus), preserving the historical failure
     * behavior of this function.
     *
     * @param[in] modulus Modulus. A zero modulus returns false without changing
     *                    the current value.
     * @return True if an inverse exists; otherwise false.
     *
     * @pre @p modulus must not alias the current object.
     *
     * @note Modulus one produces the canonical residue zero and returns true.
     * @note Modulus zero returns false without modifying the current value.
     * @warning This routine is not suitable for secret cryptographic inputs.
     */
    bool ModInverse(const BigInt &modulus) noexcept {
        using BiggerBigInt = BigInt<Number_T, (TotalBitWidth() * 2U)>;

        bool invertible = false;

        if (modulus.IsNotZero()) {
            if (modulus == Number_T{1}) {
                Clear();
                invertible = true;
            } else if (IsZero()) {
                Copy(modulus);
            } else if (((Storage()[0] & Number_T{1}) == 0) && ((modulus.Storage()[0] & Number_T{1}) == 0)) {
                // Both inputs are even, so an inverse cannot exist. Compute
                // the GCD directly with Stein's algorithm and restore the
                // common power of two.
                BigInt gcd_left{*this};
                BigInt gcd_right{modulus};

                // Strip each operand's complete power of two in one shift.
                // Stein's algorithm then operates only on odd values. The
                // GCD contains the smaller of the two original powers of two.
                const SizeT32 left_twos   = gcd_left.FindFirstBit();
                const SizeT32 right_twos  = gcd_right.FindFirstBit();
                const SizeT32 common_twos = (left_twos < right_twos) ? left_twos : right_twos;

                gcd_left.ShiftRight(left_twos);
                gcd_right.ShiftRight(right_twos);

                while (gcd_left != gcd_right) {
                    if (IsGreaterOrEqual(gcd_left, gcd_right)) {
                        gcd_left.Subtract(gcd_right);
                        gcd_left.ShiftRight(gcd_left.FindFirstBit());
                    } else {
                        gcd_right.Subtract(gcd_left);
                        gcd_right.ShiftRight(gcd_right.FindFirstBit());
                    }
                }

                gcd_left.ShiftLeft(common_twos);
                Copy(gcd_left);
            } else {
                // Maintain:
                //   u = A * original + B * modulus
                //   v = C * original + D * modulus
                // The coefficients are signed because binary subtraction can
                // move them in either direction.
                BigInt original{*this};
                BigInt v{modulus};

                SignedBigInt<BiggerBigInt> a{Number_T{1}, false};
                SignedBigInt<BiggerBigInt> b{Number_T{0}, false};
                SignedBigInt<BiggerBigInt> c{Number_T{0}, false};
                SignedBigInt<BiggerBigInt> d{Number_T{1}, false};

                SignedBigInt<BiggerBigInt> modulus_term{};
                SignedBigInt<BiggerBigInt> original_term{};

                modulus_term.Value.Copy(modulus);
                original_term.Value.Copy(original);

                // When u is even, halve both coefficients. If either is odd,
                // use (A + modulus)/2 and (B - original)/2 so the identities
                // remain exact for every parity combination except the
                // both-even input case handled above.
                auto HalfCoefficients = [&](SignedBigInt<BiggerBigInt> &first,
                                            SignedBigInt<BiggerBigInt> &second) noexcept {
                    const bool both_even =
                        (((first.Value.Storage()[0] | second.Value.Storage()[0]) & Number_T{1}) == 0);

                    if (!both_even) {
                        first.Add(modulus_term);
                        second.Subtract(original_term);
                    }

                    first.Value.ShiftRightLimb(1U);
                    second.Value.ShiftRightLimb(1U);
                    first.NormalizeSign();
                    second.NormalizeSign();
                };

                while (IsNotZero() && v.IsNotZero() && (*this != Number_T{1}) && (v != Number_T{1})) {
                    if (IsNotZero() && ((Storage()[0] & Number_T{1}) == 0)) {
                        const SizeT32 shift = FindFirstBit();
                        ShiftRight(shift);

                        SizeT32 index = 0;
                        while (index < shift) {
                            HalfCoefficients(a, b);
                            ++index;
                        }
                    }

                    if (v.IsNotZero() && ((v.Storage()[0] & Number_T{1}) == 0)) {
                        const SizeT32 shift = v.FindFirstBit();
                        v.ShiftRight(shift);

                        SizeT32 index = 0;
                        while (index < shift) {
                            HalfCoefficients(c, d);
                            ++index;
                        }
                    }

                    if (IsNotZero() && v.IsNotZero() && (*this != Number_T{1}) && (v != Number_T{1})) {
                        if (IsGreaterOrEqual(*this, v)) {
                            Subtract(v);
                            a.Subtract(c);
                            b.Subtract(d);
                        } else {
                            v.Subtract(*this);
                            c.Subtract(a);
                            d.Subtract(b);
                        }
                    }
                }

                if ((*this == Number_T{1}) || (v == Number_T{1})) {
                    const SignedBigInt<BiggerBigInt> &coefficient = ((*this == Number_T{1}) ? a : c);

                    using RemainderBigInt = BigInt<Number_T, (TotalBitWidth() + BitWidth())>;

                    RemainderBigInt remainder{};

                    if (coefficient.Value.IsNotZero()) {
                        SizeT32 bit_index = coefficient.Value.FindLastBit();

                        while (true) {
                            remainder.ShiftLeftLimb(1U);

                            const SizeT32 source_limb = (bit_index >> BitWidthShift());
                            const SizeT32 source_bit  = (bit_index & (BitWidth() - 1U));

                            if (((coefficient.Value.Storage()[source_limb] >> source_bit) & Number_T{1}) != 0) {
                                remainder.Storage()[0] |= Number_T{1};
                            }

                            if (IsGreaterOrEqual(remainder, modulus)) {
                                remainder.Subtract(modulus);
                            }

                            if (bit_index == 0U) {
                                break;
                            }

                            --bit_index;
                        }
                    }

                    BigInt inverse{};
                    inverse.Copy(remainder);

                    if (coefficient.Negative && inverse.IsNotZero()) {
                        inverse.Negate(modulus);
                    }

                    Copy(inverse);
                    invertible = true;
                } else if (IsZero()) {
                    // The nonzero state is the GCD when the other state is 0.
                    Copy(v);
                }
            }
        }

        return invertible;
    }

    /**
     * @brief Computes the modular inverse using a fixed number of divsteps.
     *
     * Replaces the complete fixed-width contents of this BigInt with its
     * multiplicative inverse modulo @p modulus.
     *
     * If the original value and modulus are not coprime, the result storage
     * is set to zero. The function does not return a separate success status.
     *
     * @param[in] modulus Odd modulus greater than one.
     *
     * @pre @p modulus must be odd and greater than one.
     * @pre The original value and modulus must have fully initialized
     *      fixed-width storage.
     *
     * @note The original input may be greater than or equal to @p modulus.
     *       The input is interpreted as the complete unsigned fixed-width value.
     * @note @p modulus may alias @c *this. The input and modulus are copied
     *       into the divstep state before the result overwrites this storage.
     * @note The number of divsteps is determined by DivstepIterations()
     *       using the full storage width.
     * @note The active index is not updated. Afterward, call
     *       SetIndex(MaxIndex()) followed by Normalize() before using
     *       the result with active-index operations.
     *
     * @warning A fixed iteration count does not guarantee constant-time
     *          execution on every compiler and target.
     */
    QENTEM_NOINLINE void ModInverseFS(const BigInt &modulus) noexcept {
        using DivstepBigInt = BigInt<Number_T, (TotalBitWidth() + BitWidth())>;

        constexpr SizeT32 MAX_INDEX    = MaxIndex();
        constexpr SizeT32 FG_MAX_INDEX = DivstepBigInt::MaxIndex();

        // ------------------------------------------------------------
        // Initialize divstep state:
        //
        // f = modulus
        // g = original input
        // v = 0
        // r = 1
        // delta = 1
        // ------------------------------------------------------------

        DivstepBigInt f{};
        DivstepBigInt g{};

        BigInt v{};
        BigInt r{};

        {
            SizeT32 index = 0;

            do {
                v.Storage()[index] = 0;
                r.Storage()[index] = 0;
                ++index;
            } while (index <= v.MaxIndex());
        }

        SizeT32 index = 0;

        do {
            f.Storage()[index] = modulus.Storage()[index];
            g.Storage()[index] = Storage()[index];

            ++index;
        } while (index <= MAX_INDEX);

        r.Storage()[0] = Number_T{1};

        SizeT64I delta = SizeT64I{1};

        // ------------------------------------------------------------
        // Perform the fixed number of divsteps.
        // ------------------------------------------------------------
        {
            constexpr SizeT64 iterations = DivstepIterations();

            SizeT64 iteration = 0;

            BigInt scratch{};

            do {
                DivstepFS(delta, f, g, v, r, modulus, scratch);

                ++iteration;
            } while (iteration < iterations);
        }
        // ------------------------------------------------------------
        // Determine whether f is +1 or -1, and verify g == 0.
        // ------------------------------------------------------------

        Number_T one_diff       = static_cast<Number_T>(f.Storage()[0] ^ Number_T{1});
        Number_T minus_one_diff = static_cast<Number_T>(~(f.Storage()[0]));
        Number_T g_nonzero      = g.Storage()[0];

        index = 1;

        do {
            const Number_T f_limb = f.Storage()[index];
            const Number_T g_limb = g.Storage()[index];

            one_diff |= f_limb;
            minus_one_diff |= static_cast<Number_T>(~f_limb);
            g_nonzero |= g_limb;

            ++index;
        } while (index <= FG_MAX_INDEX);

        const Number_T f_is_one       = static_cast<Number_T>(one_diff == Number_T{0});
        const Number_T f_is_minus_one = static_cast<Number_T>(minus_one_diff == Number_T{0});

        // ------------------------------------------------------------
        // Correct the sign:
        //
        // f =  1: inverse =  v
        // f = -1: inverse = -v mod modulus
        // ------------------------------------------------------------

        v.NegateConditionalFS(modulus, f_is_minus_one);

        // ------------------------------------------------------------
        // Clear the result when no inverse exists and copy it back.
        // ------------------------------------------------------------

        {
            const Number_T          g_is_zero   = static_cast<Number_T>(g_nonzero == Number_T{0});
            const Number_T          success     = static_cast<Number_T>((f_is_one | f_is_minus_one) & g_is_zero);
            volatile const Number_T result_mask = static_cast<Number_T>(Number_T{0} - success);

            const Number_T mask = result_mask;

            index = 0;

            do {
                Storage()[index] = static_cast<Number_T>(v.Storage()[index] & mask);

                ++index;
            } while (index <= MAX_INDEX);
        }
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
     * @param[in,out] right Right-hand operand; replaced by successive
     *                      remainders and zeroed on completion.
     * @param[out] X Receives the signed Bézout coefficient for the original
     *               value of the current object.
     * @param[out] Y Receives the signed Bézout coefficient for the original
     *               value of @p right.
     *
     * @pre @p right must not alias the current object.
     * @pre @p X and @p Y must be distinct output objects.
     *
     * @note Both operands are modified.
     *
     * @note The Bézout coefficients correspond to the original input values,
     *       not the modified values remaining after the function returns.
     * @note The current value becomes the computed GCD.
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
     */
    void ExtendedGCD(BigInt &right, SignedBigInt<BigInt> &X, SignedBigInt<BigInt> &Y) noexcept {
        using BiggerBigInt = BigInt<Number_T, (TotalBitWidth() * 2U)>;

        SignedBigInt<BiggerBigInt> product{};
        BigInt                     remainder{};

        SignedBigInt<BigInt> s1{Number_T{0}, false};
        SignedBigInt<BigInt> t1{Number_T{1}, false};

        X.Value    = Number_T{1};
        X.Negative = false;

        Y.Value    = Number_T{0};
        Y.Negative = false;

        // current = previous - quotient * current
        auto UpdateCoefficient = [&](SignedBigInt<BigInt> &previous, SignedBigInt<BigInt> &current) noexcept {
            // *this currently contains the quotient.
            Multiply(product.Value, current.Value);

            // product = -(quotient * current)
            product.Negative = !(current.Negative);
            product.NormalizeSign();

            // product = previous - quotient * current
            product.Add(previous);

            // Rotate coefficients.
            previous.Value.Copy(current.Value);
            previous.Negative = current.Negative;

            current.Value.Copy(product.Value);
            current.Negative = product.Negative;
            current.NormalizeSign();
        };

        while (right.IsNotZero()) {
            // *this becomes quotient.
            Divide(remainder, right);

            // (X, s1) = (s1, X - quotient * s1)
            UpdateCoefficient(X, s1);

            // (Y, t1) = (t1, Y - quotient * t1)
            UpdateCoefficient(Y, t1);

            // Rotate Euclidean operands.
            Copy(right);
            right.Copy(remainder);
        }
    }

    /**
     * @brief Replaces a nonzero canonical residue with its modular negation.
     *
     * Computes @c *this = modulus - @c *this. Zero is left unchanged. The
     * active index is set from the modulus and normalized after subtraction.
     *
     * @param[in] modulus Nonzero modulus.
     *
     * @pre The original value must be less than @p modulus.
     * @pre @p modulus must not alias @c *this.
     */
    void Negate(const BigInt &modulus) noexcept {
        if (IsNotZero()) {
            const SizeT32 max_index_a = Index();
            const SizeT32 max_index   = modulus.Index();

            Number_T borrow = 0;
            SizeT32  index  = 0;

            do {
                const Number_T left        = modulus.Storage()[index];
                const Number_T right       = ((index <= max_index_a) ? Storage()[index] : Number_T{0});
                const Number_T diff        = static_cast<Number_T>(left - right);
                const Number_T next_borrow = static_cast<Number_T>((left < right) | (diff < borrow));

                Storage()[index] = static_cast<Number_T>(diff - borrow);
                borrow           = next_borrow;

                ++index;
            } while (index <= max_index);

            index_ = max_index;

            Normalize();
        }
    }

    /**
     * @brief Replaces this value with its modular negation.
     *
     * Computes:
     *
     * @code
     * *this = -*this mod modulus
     * @endcode
     *
     * For a nonzero input, the result is @p modulus minus the original value.
     * Zero is preserved as zero.
     *
     * Every storage limb is processed, without consulting the active index.
     *
     * @param[in] modulus Nonzero modulus.
     *
     * @pre The original value must be less than @p modulus.
     * @pre @p modulus must be nonzero.
     * @pre @p modulus must not alias @c *this.
     * @pre Both objects must have fully initialized fixed-width storage.
     *
     * @note The active index is not read or updated.
     * @note Afterward, call SetIndex(MaxIndex()) followed by Normalize()
     *       before using the result with active-index operations.
     * @note Fixed-width processing does not guarantee constant-time execution.
     */
    QENTEM_NOINLINE void NegateFS(const BigInt &modulus) noexcept {
        constexpr SizeT32 max_index = MaxIndex();

        // Determine whether the original value is zero.
        Number_T nonzero = 0;
        SizeT32  index   = 0;

        do {
            nonzero |= Storage()[index];
            ++index;
        } while (index <= max_index);

        // Produce either 0x00...00 or 0xFF...FF.
        volatile const Number_T apply = static_cast<Number_T>(nonzero != Number_T{0});

        const Number_T negate_mask = static_cast<Number_T>(Number_T{0} - apply);
        const Number_T keep_mask   = static_cast<Number_T>(~negate_mask);

        // Calculate modulus - value.
        Number_T borrow = 0;
        index           = 0;

        do {
            const Number_T left        = modulus.Storage()[index];
            const Number_T right       = Storage()[index];
            const Number_T diff        = static_cast<Number_T>(left - right);
            const Number_T next_borrow = static_cast<Number_T>((left < right) | (diff < borrow));
            const Number_T result      = static_cast<Number_T>(diff - borrow);

            Storage()[index] = static_cast<Number_T>((result & negate_mask) | (right & keep_mask));

            borrow = next_borrow;

            ++index;
        } while (index <= max_index);
    }

    /**
     * @brief Conditionally replaces this value with its modular negation.
     *
     * When @p condition is nonzero, computes:
     *
     * @code
     * *this = -*this mod modulus
     * @endcode
     *
     * When @p condition is zero, preserves the original value.
     * Zero remains zero in either case.
     *
     * The selection is mask-based and every storage limb is processed.
     *
     * @param[in] modulus Nonzero modulus.
     * @param[in] condition Selection condition. Zero disables negation;
     *                      any nonzero value enables it.
     *
     * @pre The original value must be less than @p modulus.
     * @pre @p modulus must be nonzero.
     * @pre @p modulus must not alias @c *this.
     * @pre Both objects must have fully initialized fixed-width storage.
     *
     * @note The active index is neither read nor updated.
     * @note Afterward, call SetIndex(MaxIndex()) followed by Normalize()
     *       before using the result with active-index operations.
     * @note Fixed-width processing and mask-based selection do not
     *       guarantee constant-time execution.
     */
    QENTEM_NOINLINE void NegateConditionalFS(const BigInt &modulus, Number_T condition) noexcept {
        constexpr SizeT32 max_index = MaxIndex();

        // Determine whether the original value is zero.
        Number_T nonzero = 0;
        SizeT32  index   = 0;

        do {
            nonzero |= Storage()[index];
            ++index;
        } while (index <= max_index);

        // Negate only when condition is true and the value is nonzero.
        volatile const Number_T apply = static_cast<Number_T>(static_cast<Number_T>(condition != Number_T{0}) &
                                                              static_cast<Number_T>(nonzero != Number_T{0}));

        // Produce the selection masks.
        const Number_T negate_mask = static_cast<Number_T>(Number_T{0} - apply);
        const Number_T keep_mask   = static_cast<Number_T>(~negate_mask);

        // Calculate modulus - value and select the result.
        Number_T borrow = 0;
        index           = 0;

        do {
            const Number_T left        = modulus.Storage()[index];
            const Number_T right       = Storage()[index];
            const Number_T diff        = static_cast<Number_T>(left - right);
            const Number_T next_borrow = static_cast<Number_T>((left < right) | (diff < borrow));
            const Number_T negated     = static_cast<Number_T>(diff - borrow);

            Storage()[index] = static_cast<Number_T>((negated & negate_mask) | (right & keep_mask));
            borrow           = next_borrow;

            ++index;
        } while (index <= max_index);
    }

    /**
     * @brief Selects a modular negation, the original value, or zero.
     *
     * Processes the complete fixed storage width and selects the output
     * according to the following conditions:
     *
     * - @p odd is zero: the result is zero.
     * - @p odd is nonzero and @p condition is zero: the original value
     *   is preserved.
     * - Both @p odd and @p condition are nonzero: the modular negation
     *   of the original value is selected.
     *
     * Zero remains zero in every case.
     *
     * @param[in] modulus Nonzero modulus.
     * @param[in] condition Selection condition. Zero selects the original
     *                      value when @p odd is enabled.
     * @param[in] odd Enable condition. Zero selects zero; nonzero enables
     *                the other two selection cases.
     *
     * @pre The original value must be less than @p modulus.
     * @pre @p modulus must be nonzero.
     * @pre @p modulus must not alias @c *this.
     * @pre Both objects must have fully initialized fixed-width storage.
     *
     * @note The active index is neither read nor updated.
     * @note Afterward, call SetIndex(MaxIndex()) followed by Normalize()
     *       before using the result with active-index operations.
     * @note Fixed-width processing and mask-based selection do not
     *       guarantee constant-time execution.
     */
    QENTEM_NOINLINE void NegateConditionalMaskFS(const BigInt &modulus, Number_T condition, Number_T odd) noexcept {
        constexpr SizeT32 MAX_INDEX = MaxIndex();

        // Determine whether the original value is zero.
        Number_T nonzero = 0;
        SizeT32  index   = 0;

        do {
            nonzero |= Storage()[index];
            ++index;
        } while (index <= MAX_INDEX);

        // Construct selection masks.
        const Number_T condition_bit = static_cast<Number_T>(condition != 0);
        const Number_T odd_bit       = static_cast<Number_T>(odd != 0);
        const Number_T apply =
            static_cast<Number_T>(condition_bit & odd_bit & static_cast<Number_T>(nonzero != Number_T{0}));

        const Number_T keep        = static_cast<Number_T>((condition_bit ^ Number_T{1}) & odd_bit);
        const Number_T negate_mask = static_cast<Number_T>(Number_T{0} - apply);
        const Number_T keep_mask   = static_cast<Number_T>(Number_T{0} - keep);

        // Calculate modulus - value and select the result.
        Number_T borrow = 0;
        index           = 0;

        do {
            const Number_T left        = modulus.Storage()[index];
            const Number_T right       = Storage()[index];
            const Number_T diff        = static_cast<Number_T>(left - right);
            const Number_T next_borrow = static_cast<Number_T>((left < right) | (diff < borrow));
            const Number_T negated     = static_cast<Number_T>(diff - borrow);

            Storage()[index] = static_cast<Number_T>((negated & negate_mask) | (right & keep_mask));

            borrow = next_borrow;

            ++index;
        } while (index <= MAX_INDEX);
    }

    /**
     * @brief Divides this value by two modulo an odd modulus.
     *
     * Computes the modular half of the original value.
     *
     * If the original value is even, it is shifted right by one bit.
     * If it is odd, the modulus is added before shifting.
     *
     * The addition processes the limbs up to the larger active index
     * of the original value and the modulus. Any resulting carry is
     * included in the subsequent right shift, either through an
     * additional limb or directly as the incoming high bit.
     *
     * @param[in] modulus Odd, nonzero modulus.
     *
     * @pre @p modulus must be odd and nonzero.
     * @pre The original value must be less than @p modulus.
     * @pre @p modulus must not alias @c *this.
     * @pre Both objects must have fully initialized storage, with
     *      inactive limbs cleared.
     *
     * @note Processing uses the active indices rather than the complete
     *       fixed storage capacity.
     * @note The active index is updated and the result is normalized
     *       before returning.
     * @note The result is a canonical residue in the range
     *       [0, modulus).
     */
    void HalfMod(const BigInt &modulus) noexcept {
        SizeT32  result_index = Index();
        Number_T carry        = 0;

        // Odd values require adding the modulus.
        if ((Storage()[0] & Number_T{1}) != 0) {
            const SizeT32 modulus_index = modulus.Index();

            if (result_index < modulus_index) {
                result_index = modulus_index;
            }

            SizeT32 index = 0;

            do {
                const Number_T value   = Storage()[index];
                const Number_T other   = modulus.Storage()[index];
                const Number_T sum     = static_cast<Number_T>(value + other);
                const Number_T carry_a = static_cast<Number_T>(sum < value);
                const Number_T result  = static_cast<Number_T>(sum + carry);
                const Number_T carry_b = static_cast<Number_T>(result < sum);

                Storage()[index] = result;
                carry            = static_cast<Number_T>(carry_a | carry_b);

                ++index;
            } while (index <= result_index);

            // Store the carry when another limb is available.
            if ((carry != 0) && (result_index < MaxIndex())) {
                ++result_index;
                Storage()[result_index] = carry;
                carry                   = 0;
            }
        }

        // Divide the result by two, including any remaining carry.
        Number_T next  = carry;
        SizeT32  index = result_index;

        do {
            const Number_T current = Storage()[index];

            Storage()[index] = static_cast<Number_T>((current >> 1U) | (next << (BitWidth() - 1U)));

            next = static_cast<Number_T>(current & Number_T{1});

            if (index == 0) {
                break;
            }

            --index;
        } while (true);

        index_ = result_index;
        Normalize();
    }

    /**
     * @brief Divides this canonical residue by two modulo an odd modulus.
     *
     * Computes @c this = this / 2 mod modulus. The modulus is added under a
     * mask when the original value is odd, then the complete result is shifted
     * right by one bit. The active index is not updated.
     *
     * @pre @p modulus is odd and nonzero.
     * @pre @c *this < @p modulus.
     * @pre @p modulus must not alias @c *this.
     *
     * @note The active index is neither read nor updated.
     * @note Afterward, call SetIndex(MaxIndex()) followed by Normalize()
     *       before using the result with active-index operations.
     * @note Fixed-width processing does not guarantee constant-time execution.
     */
    QENTEM_NOINLINE void HalfModFS(const BigInt &modulus) noexcept {
        constexpr SizeT32 MAX_INDEX = MaxIndex();

        // Determine whether the value is odd.
        volatile const Number_T odd = static_cast<Number_T>(Storage()[0] & Number_T{1});

        // Select either (value + modulus) or value.
        const Number_T odd_mask  = static_cast<Number_T>(Number_T{0} - odd);
        const Number_T even_mask = static_cast<Number_T>(~odd_mask);

        // Calculate value + modulus across every limb.
        Number_T carry = 0;
        SizeT32  index = 0;

        do {
            const Number_T value   = Storage()[index];
            const Number_T other   = modulus.Storage()[index];
            const Number_T sum     = static_cast<Number_T>(value + other);
            const Number_T carry_a = static_cast<Number_T>(sum < value);
            const Number_T result  = static_cast<Number_T>(sum + carry);
            const Number_T carry_b = static_cast<Number_T>(result < sum);

            Storage()[index] = static_cast<Number_T>((result & odd_mask) | (value & even_mask));
            carry            = static_cast<Number_T>(carry_a | carry_b);

            ++index;
        } while (index <= MAX_INDEX);

        // Include the overflow bit when shifting right.
        Number_T next = static_cast<Number_T>(carry & odd);

        // Shift the selected value right by one bit.
        index = MAX_INDEX;

        do {
            const Number_T current = Storage()[index];

            Storage()[index] = static_cast<Number_T>((current >> 1U) | (next << (BitWidth() - 1U)));
            next             = current;

            if (index == 0) {
                break;
            }

            --index;
        } while (true);
    }

    /**
     * @brief Adds another BigInt modulo a nonzero modulus.
     *
     * Computes:
     *
     * @code
     * *this = (*this + right) mod modulus
     * @endcode
     *
     * The addition, conditional modulus subtraction, and restoration
     * are performed across the complete fixed storage width.
     *
     * The result is a canonical residue in the range:
     *
     * @code
     * 0 <= *this < modulus
     * @endcode
     *
     * @param[in] right Addend.
     * @param[in] modulus Nonzero modulus.
     *
     * @pre @p modulus must be nonzero.
     * @pre The original value and @p right must both be less than @p modulus.
     * @pre @p modulus must not alias @c *this.
     * @pre All three objects must have fully initialized fixed-width storage.
     *
     * @note @p right may alias @c *this.
     * @note The active index is neither read nor updated.
     * @note Afterward, call SetIndex(MaxIndex()) followed by Normalize()
     *       before using the result with active-index operations.
     * @note Fixed-width processing does not guarantee constant-time execution.
     */
    QENTEM_NOINLINE void AddModFS(const BigInt &right, const BigInt &modulus) noexcept {
        constexpr SizeT32 MAX_INDEX = MaxIndex();

        // Calculate this + right across the complete storage.
        Number_T carry = 0;
        SizeT32  index = 0;

        do {
            const Number_T left    = Storage()[index];
            const Number_T other   = right.Storage()[index];
            const Number_T sum     = static_cast<Number_T>(left + other);
            const Number_T carry_a = static_cast<Number_T>(sum < left);
            const Number_T result  = static_cast<Number_T>(sum + carry);
            const Number_T carry_b = static_cast<Number_T>(result < sum);

            Storage()[index] = result;
            carry            = static_cast<Number_T>(carry_a | carry_b);

            ++index;
        } while (index <= MAX_INDEX);

        const Number_T sum_carry = carry;

        // Subtract the modulus unconditionally.
        Number_T borrow = 0;
        index           = 0;

        do {
            const Number_T left     = Storage()[index];
            const Number_T other    = modulus.Storage()[index];
            const Number_T diff     = static_cast<Number_T>(left - other);
            const Number_T borrow_a = static_cast<Number_T>(left < other);
            const Number_T result   = static_cast<Number_T>(diff - borrow);
            const Number_T borrow_b = static_cast<Number_T>(diff < borrow);

            Storage()[index] = result;
            borrow           = static_cast<Number_T>(borrow_a | borrow_b);

            ++index;
        } while (index <= MAX_INDEX);

        // Restore the modulus only when the subtraction was unnecessary.
        volatile const Number_T restore = static_cast<Number_T>(borrow & (sum_carry ^ Number_T{1}));
        const Number_T          mask    = static_cast<Number_T>(Number_T{0} - restore);

        // Conditionally add the modulus back, using a mask.
        carry = 0;
        index = 0;

        do {
            const Number_T left    = Storage()[index];
            const Number_T other   = static_cast<Number_T>(modulus.Storage()[index] & mask);
            const Number_T sum     = static_cast<Number_T>(left + other);
            const Number_T carry_a = static_cast<Number_T>(sum < left);
            const Number_T result  = static_cast<Number_T>(sum + carry);
            const Number_T carry_b = static_cast<Number_T>(result < sum);

            Storage()[index] = result;
            carry            = static_cast<Number_T>(carry_a | carry_b);

            ++index;
        } while (index <= MAX_INDEX);
    }

    /**
     * @brief Subtracts another BigInt modulo a nonzero modulus.
     *
     * Computes:
     *
     * @code
     * *this = (*this - right) mod modulus
     * @endcode
     *
     * The subtraction is performed across the complete fixed storage width.
     * When the subtraction underflows, the modulus is added back using
     * a mask-based selection.
     *
     * The result is a canonical residue in the range:
     *
     * @code
     * 0 <= *this < modulus
     * @endcode
     *
     * @param[in] right Subtrahend.
     * @param[in] modulus Nonzero modulus.
     *
     * @pre @p modulus must be nonzero.
     * @pre The original value and @p right must both be less than @p modulus.
     * @pre @p modulus must not alias @c *this.
     * @pre All three objects must have fully initialized fixed-width storage.
     *
     * @note @p right may alias @c *this.
     * @note The active index is neither read nor updated.
     * @note Afterward, call SetIndex(MaxIndex()) followed by Normalize()
     *       before using the result with active-index operations.
     * @note Fixed-width processing and mask-based restoration do not
     *       guarantee constant-time execution.
     */
    QENTEM_NOINLINE void SubtractModFS(const BigInt &right, const BigInt &modulus) noexcept {
        constexpr SizeT32 MAX_INDEX = MaxIndex();

        // Calculate this - right across the complete storage.
        Number_T borrow = 0;
        SizeT32  index  = 0;

        do {
            const Number_T left     = Storage()[index];
            const Number_T other    = right.Storage()[index];
            const Number_T diff     = static_cast<Number_T>(left - other);
            const Number_T borrow_a = static_cast<Number_T>(left < other);
            const Number_T result   = static_cast<Number_T>(diff - borrow);
            const Number_T borrow_b = static_cast<Number_T>(diff < borrow);

            Storage()[index] = result;
            borrow           = static_cast<Number_T>(borrow_a | borrow_b);

            ++index;
        } while (index <= MAX_INDEX);

        // Add the modulus back only when subtraction underflowed.
        volatile const Number_T restore = borrow;
        const Number_T          mask    = static_cast<Number_T>(Number_T{0} - restore);

        Number_T carry = 0;
        index          = 0;

        do {
            const Number_T left    = Storage()[index];
            const Number_T other   = static_cast<Number_T>(modulus.Storage()[index] & mask);
            const Number_T sum     = static_cast<Number_T>(left + other);
            const Number_T carry_a = static_cast<Number_T>(sum < left);
            const Number_T result  = static_cast<Number_T>(sum + carry);
            const Number_T carry_b = static_cast<Number_T>(result < sum);

            Storage()[index] = result;
            carry            = static_cast<Number_T>(carry_a | carry_b);

            ++index;
        } while (index <= MAX_INDEX);
    }

    /**
     * @brief Performs one fixed-width Bernstein-Yang divstep.
     *
     * Updates the signed two's-complement state values @p f and @p g,
     * the modular coefficient values @p v and @p r, and the signed
     * control parameter @p delta.
     *
     * The modular coefficient update uses @p scratch to preserve the
     * previous value of @p v while calculating the new state.
     *
     * All limb operations process the entire allocated storage capacities
     * of their respective BigInt objects. No active indices are read,
     * normalized, or updated.
     *
     * @tparam DivstepBigInt_T BigInt type used for the signed divstep states.
     *
     * @param[in,out] delta Signed divstep control parameter.
     * @param[in,out] f First signed two's-complement state value.
     * @param[in,out] g Second signed two's-complement state value.
     * @param[in,out] v First modular coefficient.
     * @param[in,out] r Second modular coefficient.
     * @param[in] modulus Odd modulus greater than one.
     * @param[in,out] scratch Temporary fixed-width workspace.
     *
     * @pre @p modulus must be odd and greater than one.
     * @pre @p f must be odd.
     * @pre @p f and @p g must contain valid fixed-width signed
     *      two's-complement representations.
     * @pre @p v and @p r must be canonical residues in the range
     *      [0, modulus).
     * @pre @p f and @p g must have at least one limb more storage
     *      capacity than the modular values.
     * @pre The divstep state must have fully initialized storage,
     *      including the correct sign-extension bits of @p f and @p g.
     * @pre All six BigInt objects (@p f, @p g, @p v, @p r,
     *      @p modulus, and @p scratch) must refer to distinct storage.
     *
     * @note Each call performs a single divstep. The caller must initialize
     *       the divstep state and invoke this function repeatedly for the
     *       number of iterations required by the algorithm. See ModInverseFS()
     *       for an example of how this operation is used.
     *
     * @note The active index is neither read nor updated.
     * @note Afterward, call SetIndex(MaxIndex()) followed by Normalize()
     *       before using the result with active-index operations.
     * @note Fixed-width processing and mask-based restoration do not
     *       guarantee constant-time execution.
     */
    template <typename DivstepBigInt_T>
    QENTEM_NOINLINE static void DivstepFS(SizeT64I &delta, DivstepBigInt_T &f, DivstepBigInt_T &g, BigInt &v, BigInt &r,
                                          const BigInt &modulus, BigInt &scratch) noexcept {
        static_assert(sizeof(SizeT64I) == 8U, "SizeT64I must be 64-bit");
        static_assert(DivstepBigInt_T::ByteWidth() == ByteWidth());
        static_assert(DivstepBigInt_T::TotalBitWidth() >= (TotalBitWidth() + BitWidth()));

        constexpr SizeT32 MAX_INDEX    = MaxIndex();
        constexpr SizeT32 FG_MAX_INDEX = DivstepBigInt_T::MaxIndex();

        // Determine the divstep condition from the old state.
        const Number_T          odd             = static_cast<Number_T>(g.Storage()[0] & Number_T{1});
        volatile const Number_T odd_mask_source = static_cast<Number_T>(Number_T{0} - odd);

        volatile const Number_T condition      = static_cast<Number_T>((delta > 0) & (odd != 0));
        const Number_T          condition_mask = static_cast<Number_T>(Number_T{0} - condition);
        const Number_T          keep_mask      = static_cast<Number_T>(~condition_mask);
        const Number_T          odd_mask       = odd_mask_source;

        // ------------------------------------------------------------
        // Update delta.
        // ------------------------------------------------------------

        const SizeT64 delta_mask = (SizeT64{0} - static_cast<SizeT64>(condition));
        const SizeT64 delta_keep = static_cast<SizeT64>(delta + SizeT64I{1});
        const SizeT64 delta_swap = static_cast<SizeT64>(SizeT64I{1} - delta);

        delta = static_cast<SizeT64I>((delta_keep & ~delta_mask) | (delta_swap & delta_mask));

        // ------------------------------------------------------------
        // Preserve old v and update:
        //
        // v_new = condition ? old_r : old_v
        //
        // Both old values are read before modifying v.
        // ------------------------------------------------------------

        {
            SizeT32 index = 0;

            do {
                const Number_T old_v = v.Storage()[index];
                const Number_T old_r = r.Storage()[index];

                scratch.Storage()[index] = old_v;
                v.Storage()[index]       = static_cast<Number_T>((old_v & keep_mask) | (old_r & condition_mask));

                ++index;
            } while (index <= MAX_INDEX);
        }

        // ------------------------------------------------------------
        // Construct the modular coefficient term:
        //
        // scratch = condition ? -old_v : old_v
        // scratch = odd * scratch
        //
        // Result:
        //   condition && odd: -old_v
        //   !condition && odd: old_v
        //   !odd: zero
        // ------------------------------------------------------------

        scratch.NegateConditionalMaskFS(modulus, condition, odd);

        // ------------------------------------------------------------
        // r_new = HalfMod(r_old + scratch)
        // ------------------------------------------------------------

        r.AddModFS(scratch, modulus);
        r.HalfModFS(modulus);

        {
            Number_T negate_carry = static_cast<Number_T>(condition_mask & Number_T{1});

            Number_T add_carry = 0;
            SizeT32  index     = 0;

            do {
                const Number_T old_f = f.Storage()[index];
                const Number_T old_g = g.Storage()[index];

                // Conditional two's-complement negation of f.
                const Number_T f_xor      = static_cast<Number_T>(old_f ^ condition_mask);
                const Number_T adjusted_f = static_cast<Number_T>(f_xor + negate_carry);

                negate_carry = static_cast<Number_T>(adjusted_f < f_xor);

                // Add f or -f only when g is odd.
                const Number_T term    = static_cast<Number_T>(adjusted_f & odd_mask);
                const Number_T sum     = static_cast<Number_T>(old_g + term);
                const Number_T carry_a = static_cast<Number_T>(sum < old_g);
                const Number_T result  = static_cast<Number_T>(sum + add_carry);
                const Number_T carry_b = static_cast<Number_T>(result < sum);

                add_carry = static_cast<Number_T>(carry_a | carry_b);

                f.Storage()[index] =
                    static_cast<Number_T>((old_f & static_cast<Number_T>(~condition_mask)) | (old_g & condition_mask));

                g.Storage()[index] = result;

                ++index;
            } while (index <= FG_MAX_INDEX);

            // Arithmetic right shift g by one.
            const Number_T high_bit = static_cast<Number_T>(Number_T{1} << (BitWidth() - 1U));
            Number_T       next     = static_cast<Number_T>(g.Storage()[FG_MAX_INDEX] & high_bit);

            index = FG_MAX_INDEX;

            do {
                const Number_T current = g.Storage()[index];

                g.Storage()[index] = static_cast<Number_T>((current >> 1U) | next);
                next               = static_cast<Number_T>((current & Number_T{1}) << (BitWidth() - 1U));

                if (index == 0) {
                    break;
                }

                --index;
            } while (true);
        }
    }

    /**
     * @brief Returns the divstep iteration bound for this BigInt capacity.
     *
     * The returned count is the width-dependent iteration count used by
     * ModInverseFS(). It is derived from the rounded storage width rather
     * than the current value's active index.
     *
     * @return Number of divsteps used for this storage capacity.
     */
    static constexpr SizeT32 DivstepIterations() noexcept {
        constexpr SizeT32 bits = TotalBitWidth();

        return static_cast<SizeT32>((bits < 46U) ? (((49U * bits) + 80U) / 17U) : (((49U * bits) + 57U) / 17U));
    }

    /**
     * @brief Shifts this value left by a bit count contained within one limb.
     *
     * Moves bits toward more-significant limbs, carrying bits between adjacent
     * limbs. The operation uses the active range and normalizes the result.
     * A shift of zero is a no-op.
     *
     * @param[in] shift Number of bit positions to shift.
     *
     * @pre @p shift must be less than BitWidth().
     */
    void ShiftLeftLimb(SizeT32 shift) noexcept {
        if ((shift != 0) && (shift < BitWidth())) {
            const SizeT32 last_index    = index_;
            const SizeT32 reverse_shift = (BitWidth() - shift);

            Number_T carry = 0;
            SizeT32  index = 0;

            do {
                const Number_T current = Storage()[index];

                Storage()[index] = static_cast<Number_T>((current << shift) | carry);
                carry            = static_cast<Number_T>(current >> reverse_shift);

                ++index;
            } while (index <= last_index);

            // Extend if bits crossed the highest active limb.
            if ((carry != 0) && (last_index < MaxIndex())) {
                Storage()[last_index + 1U] = carry;
                index_                     = (last_index + 1U);
            }

            Normalize();
        }
    }

    /**
     * @brief Shifts this value right by a bit count contained within one limb.
     *
     * Moves bits toward less-significant limbs, carrying bits from each higher
     * limb into the preceding lower limb. The operation uses the active range
     * and normalizes the result. A shift of zero is a no-op.
     *
     * @param[in] shift Number of bit positions to shift.
     *
     * @pre @p shift must be less than BitWidth().
     */
    void ShiftRightLimb(SizeT32 shift) noexcept {
        if ((shift != 0) && (shift < BitWidth())) {
            const SizeT32 reverse_shift = (BitWidth() - shift);

            Number_T next  = 0;
            SizeT32  index = index_;

            do {
                const Number_T current = Storage()[index];

                Storage()[index] = static_cast<Number_T>((current >> shift) | next);
                next             = static_cast<Number_T>(current << reverse_shift);

                if (index == 0) {
                    break;
                }

                --index;
            } while (true);

            Normalize();
        }
    }

    // QENTEM_NOINLINE void ShiftLeftLimbFS(SizeT32 shift) noexcept {
    //     const SizeT32 reverse_shift = (BitWidth() - shift);

    //     Number_T carry = 0;
    //     SizeT32  index = 0;

    //     do {
    //         const Number_T current = Storage()[index];

    //         Storage()[index] = static_cast<Number_T>((current << shift) | carry);
    //         carry            = static_cast<Number_T>(current >> reverse_shift);

    //         ++index;
    //     } while (index <= MaxIndex());
    // }

    // QENTEM_NOINLINE void ShiftRightLimbFS(SizeT32 shift) noexcept {
    //     const SizeT32 reverse_shift = (BitWidth() - shift);

    //     Number_T next  = 0;
    //     SizeT32  index = MaxIndex();

    //     do {
    //         const Number_T current = Storage()[index];

    //         Storage()[index] = static_cast<Number_T>((current >> shift) | next);
    //         next             = static_cast<Number_T>(current << reverse_shift);

    //         if (index == 0) {
    //             break;
    //         }

    //         --index;
    //     } while (true);
    // }

    /**
     * @brief Shifts this BigInt left by a specified number of bits.
     * @param shift Number of bit positions to shift.
     *
     * Bits move toward the most-significant end. Bits shifted beyond the fixed
     * storage capacity are discarded, and unused high zero limbs are removed.
     */
    void ShiftLeft(SizeT32 shift) noexcept {
        // Separate whole-limb and partial-bit shifts.
        SizeT32 move = (shift >> BitWidthShift());
        shift &= (BitWidth() - 1U);

        // Move complete limbs upward.
        if (move != 0) {
            if (move > MaxIndex()) {
                Clear();
                return;
            }

            // Discard source limbs that would exceed the storage capacity.
            if (move > (MaxIndex() - index_)) {
                index_ -= (move - (MaxIndex() - index_));
            }

            SizeT32 index = index_;
            do {
                Storage()[index + move] = Storage()[index];

                // Clear the source limb.
                Storage()[index] = 0;

                if (index == 0) {
                    break;
                }

                --index;
            } while (true);

            index_ += move;
        }

        // Shift the remaining bits across limb boundaries.
        if (shift != 0) {
            const SizeT32 shift_size = (BitWidth() - shift);

            Number_T carry = 0;
            SizeT32  index = 0;

            do {
                const Number_T current = Storage()[index];
                Storage()[index]       = static_cast<Number_T>((current << shift) | carry);
                carry                  = static_cast<Number_T>(current >> shift_size);

                ++index;
            } while (index <= index_);

            // Extend if bits spilled into another limb.
            if ((carry != 0) && (index_ < MaxIndex())) {
                Storage()[++index_] = carry;
            }
        }

        // Remove unused high zero limbs.
        Normalize();
    }

    /**
     * @brief Shifts this BigInt right by a specified number of bits.
     * @param shift Number of bit positions to shift.
     *
     * Bits move toward the least-significant end. Bits shifted out of the
     * value are discarded, and unused high zero limbs are removed.
     */
    void ShiftRight(SizeT32 shift) noexcept {
        // If shifting more than one limb, move limb contents down
        if (shift >= BitWidth()) {
            SizeT32 move = (shift >> BitWidthShift()); // Number of limbs to shift
            shift &= (BitWidth() - 1U);                // Remaining bits to shift within a limb

            if (move <= index_) {
                // Move remaining limbs down
                SizeT32 index = 0;
                SizeT32 next  = (index + move);

                do {
                    Storage()[index] = Storage()[next];
                    ++index;
                    ++next;
                } while (next <= index_);

                // Zero out shifted-off high limbs
                do {
                    Storage()[index_] = 0;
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
        if (shift != 0) {
            SizeT32       index      = 0;
            const SizeT32 shift_size = (BitWidth() - shift);

            // Shift first limb
            Storage()[0] >>= shift;

            // For each following limb, shift in bits from higher limb
            while (index < index_) {
                Storage()[index] |= static_cast<Number_T>(Storage()[index + 1U] << shift_size);
                ++index;
                Storage()[index] >>= shift;
            }

            // Trim highest limb if it became zero
            index_ -= static_cast<SizeT32>((index_ != 0) && (Storage()[index_] == 0));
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
        while ((Storage()[index] == 0) && (index < index_)) {
            ++index;
        }

        // Use a platform-specific method to find the least significant set bit
        // within the first non-zero limb
        return (Platform::FindFirstBit(Storage()[index]) + (index * BitWidth()));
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
        return (Platform::FindLastBit(Storage()[index_]) + SizeT32(index_ * BitWidth()));
    }

    /**
     * @brief Normalizes the BigInt by updating the highest active limb index.
     *
     * Removes leading zero limbs from the most significant end and ensures
     * index_ points to the highest non-zero limb. A zero value is represented
     * with index_ equal to 0.
     */
    QENTEM_INLINE void Normalize() noexcept {
        while ((Storage()[index_] == 0) && (index_ > 0)) {
            --index_;
        }
    }

    /**
     * @brief Returns the value of the least significant limb as a built-in integer.
     * @return The lowest limb value.
     *
     * This does not convert the full BigInt to a built-in type; it just returns storage_[0].
     */
    QENTEM_INLINE Number_T Number() const noexcept {
        return Storage()[0];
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
            Storage()[index_] = 0;
            --index_;
        }

        Storage()[0] = 0;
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
        return ((Width_T / BitWidth()) + (Width_T % BitWidth() != 0U)) * BitWidth();
    }
    /**
     * @brief Returns the size of the limb type in bytes.
     * @return Size of Number_T in bytes.
     */
    QENTEM_INLINE static constexpr SizeT32 ByteWidth() noexcept {
        return sizeof(Number_T);
    }

    /**
     * @brief Returns the base-two logarithm of the limb width.
     * @return Shift count such that @c (1U << result) equals BitWidth().
     *
     * Used to convert between bit counts and whole-limb counts. Supported
     * limb widths are powers of two (8, 16, 32, and 64 bits).
     */
    QENTEM_INLINE static constexpr SizeT32 BitWidthShift() noexcept {
        return Platform::FindFirstBitConstexpr(BitWidth());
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
     * @param[in] index New highest active limb index; must not exceed MaxIndex().
     *
     * This function changes only the active index. It does not initialize
     * limbs, clear inactive storage, or verify that the selected highest limb
     * is nonzero. The caller must ensure that the selected range is initialized
     * and that the highest active limb is nonzero unless the value is zero.
     */
    QENTEM_INLINE void SetIndex(SizeT32 index) noexcept {
        index_ = index;
    }

    /**
     * @brief Returns mutable access to the limb storage.
     * @return Pointer to the first limb in little-endian limb order.
     *
     * Direct writes can invalidate the active-index invariant. After extending
     * or changing the active range, use SetIndex() as needed and call Normalize()
     * when the highest active limb may be zero.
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
     *
     * @pre Source and destination must use the same limb width.
     *
     * @pre The source and destination must have valid active indices.
     */
    template <typename BigInt_T>
    void Copy(const BigInt_T &src) noexcept {
        static_assert(BigInt_T::ByteWidth() == ByteWidth());

        SizeT32 clear_index = ((index_ <= MaxIndex()) ? index_ : MaxIndex());

        // Clear old destination limbs that are not overwritten by the source.
        // Clamp the previous index to keep storage access within bounds.
        while (clear_index > src.Index()) {
            Storage()[clear_index] = 0;
            --clear_index;
        }

        // Copy each used limb from source
        SizeT32 index = 0;
        while ((index <= src.Index()) && (index <= MaxIndex())) {
            Storage()[index] = src.Storage()[index];
            ++index;
        }

        --index;

        SetIndex(index);

        Normalize();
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
     * @pre Source and destination must use the same limb width.
     * @pre The source must have a valid active index.
     *
     * @note The copied range is not normalized. The active index is set to
     *       the last destination limb written (or zero if no limb is copied).
     *       Call Normalize() when the most-significant copied limb may be zero.
     * @note Copying from this object is supported; the source range is copied
     *       toward lower destination indices.
     */
    template <typename BigInt_T>
    void CopyRange(const BigInt_T &src, SizeT32 index, const SizeT32 count) noexcept {
        static_assert(BigInt_T::ByteWidth() == ByteWidth());

        const SizeT32 end_index = (count + index);
        SizeT32       offset    = 0;

        if (index <= src.Index()) {
            while ((index < end_index) && (offset <= MaxIndex())) {
                Storage()[offset] = src.Storage()[index];
                ++offset;
                ++index;
            }
        }

        const SizeT32 new_index = ((offset != 0) ? (offset - 1) : 0);

        while (offset <= index_) {
            Storage()[offset] = 0;
            ++offset;
        }

        index_ = new_index;
    }

  protected:
    /**
     * @brief Assign BigInt from a built-in integer type.
     * @tparam N_Number_T Integer type; the supplied value must be nonnegative.
     * @param[in] number Nonnegative integer value to assign.
     * @return Reference to this BigInt.
     *
     * Unused higher limbs are cleared.
     *
     * @pre The value must fit within TotalBitWidth().
     */
    template <typename N_Number_T>
    BigInt &set(const N_Number_T number) noexcept {
        SizeT32 index = index_;
        doOperation<BigIntOperation::Set>(number);

        // Zero out unused higher limbs, if any
        while (index > index_) {
            Storage()[index] = 0;
            --index;
        }

        return *this;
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
    void addNumber(Number_T number, SizeT32 index = 0) noexcept {
#if defined(QENTEM_DEBUG) && !defined(_WIN32)
        if (index > MaxIndex()) {
            __builtin_trap();
        }
#endif

        // Propagate the addition and any carry across limbs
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
    void subtractNumber(Number_T number, SizeT32 index = 0) noexcept {
#if defined(QENTEM_DEBUG) && !defined(_WIN32)
        if (index > MaxIndex()) {
            __builtin_trap();
        }
#endif

        // Propagate the subtraction and any borrow across limbs
        do {
            const Number_T tmp = storage_[index];
            Storage()[index] -= number;

            // If no underflow occurred, subtraction is complete
            if (Storage()[index] <= tmp) {
                break;
            }

            if (index == MaxIndex()) {
                SetIndex(MaxIndex());
                break;
            }

            ++index;

            // Underflow occurred: set number to 1 to propagate borrow
            number = Number_T{1};
        } while (true);

        // If borrow exceeded highest limb, set index_ to the max index

        // Otherwise, trim trailing zero limbs if any
        if (index >= index_) {
            Normalize();
        }
    }

    /**
     * @brief Exact fallback for a truncated high product.
     *
     * Computes the product limbs at and above @p skip_limb_count without
     * retaining the lower product in the output. A small temporary stores the
     * discarded low region so carries into the retained region remain exact.
     *
     * @tparam BigInt_Result_T Destination type.
     * @tparam BigInt_Right_T Right-hand multiplicand type.
     * @param[out] result Receives the shifted high product.
     * @param[in] bint Right-hand multiplicand.
     * @param[in] skip_limb_count Number of discarded low product limbs.
     *
     * @pre All types must use the same limb width.
     * @pre @p skip_limb_count must not exceed the destination limb count.
     * @pre @p result must not alias either multiplicand.
     */
    template <typename BigInt_Result_T, typename BigInt_Right_T>
    QENTEM_NOINLINE void multiplyHighExact(BigInt_Result_T &result, const BigInt_Right_T &bint,
                                           SizeT32 skip_limb_count) const noexcept {
        static_assert(BigInt_Result_T::ByteWidth() == ByteWidth());
        static_assert(BigInt_Right_T::ByteWidth() == ByteWidth());

        constexpr SizeT32 MAX_INDEX_RESULT = BigInt_Result_T::MaxIndex();
        constexpr SizeT32 RESULT_LIMBS     = (MAX_INDEX_RESULT + 1U);

        // Precondition: skip_limb_count <= RESULT_LIMBS.

        const Number_T *storage_a = Storage();
        const Number_T *storage_b = bint.Storage();

        SizeT32 max_index_a = Index();
        SizeT32 max_index_b = bint.Index();

        Number_T *storage_result = result.Storage();

        // Use the longer operand as the outer loop.
        if (max_index_a < max_index_b) {
            const Number_T *temp_storage = storage_a;
            storage_a                    = storage_b;
            storage_b                    = temp_storage;

            const SizeT32 temp_index = max_index_a;
            max_index_a              = max_index_b;
            max_index_b              = temp_index;
        }

        Number_T lower_storage[RESULT_LIMBS]{};

        // Clear the complete destination.
        {
            SizeT32 index = 0;

            do {
                storage_result[index] = 0;
                ++index;
            } while (index < RESULT_LIMBS);
        }

        const SizeT32 max_product_index = ((skip_limb_count + RESULT_LIMBS) - 1U);

        result.SetIndex(MAX_INDEX_RESULT);

        SizeT32 index_a = 0;

        while ((index_a <= max_index_a) && (index_a <= max_product_index)) {
            SizeT32 last_index_b = max_index_b;

            const SizeT32 available = (max_product_index - index_a);

            if (last_index_b > available) {
                last_index_b = available;
            }

            Number_T carry   = 0;
            SizeT32  index_b = 0;

            while (index_b <= last_index_b) {
                const SizeT32 product_index = (index_a + index_b);

                Number_T &current = (product_index < skip_limb_count) ? lower_storage[product_index]
                                                                      : storage_result[product_index - skip_limb_count];

                Number_T low = storage_a[index_a];

                carry =
                    DoubleWidthArithmetic<Number_T, BitWidth()>::MultiplyAdd(low, storage_b[index_b], current, carry);

                current = low;

                ++index_b;
            }

            // Propagate the remaining row carry.
            if ((last_index_b == max_index_b) && (carry != 0)) {
                SizeT32 carry_index = (index_a + index_b);

                while ((carry != 0) && (carry_index <= max_product_index)) {
                    Number_T &current = (carry_index < skip_limb_count) ? lower_storage[carry_index]
                                                                        : storage_result[carry_index - skip_limb_count];

                    const Number_T previous = current;

                    current = static_cast<Number_T>(previous + carry);
                    carry   = static_cast<Number_T>(current < previous);

                    ++carry_index;
                }
            }

            ++index_a;
        }

        result.Normalize();
    }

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
                setToZeroFrom(1U);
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
                setToZeroFrom(1U);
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
     *
     * @pre The nonnegative input must fit within this BigInt's fixed capacity.
     */
    template <BigIntOperation Operation, typename N_Number_T>
    void doOperation(N_Number_T number) noexcept {
        // True if N_Number_T is wider than one limb.
        constexpr bool is_bigger_size = (sizeof(N_Number_T) > sizeof(Number_T));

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
        if constexpr (is_bigger_size && (MaxIndex() >= 1U)) {
            SizeT32 index = 1U;
            number >>= BitWidth();

            while ((number != 0) && (index <= MaxIndex())) {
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

            if constexpr ((Operation == BigIntOperation::And) || (Operation == BigIntOperation::Set)) {
                setToZeroFrom(index);
            }
        } else {
            if constexpr ((Operation == BigIntOperation::And) || (Operation == BigIntOperation::Set)) {
                setToZeroFrom(1U);
            }
        }
    }

    void setToZeroFrom(SizeT32 index) noexcept {
        if (index <= MaxIndex()) {
            const SizeT32 offset = index;

            while (index <= MaxIndex()) {
                Storage()[index] = 0;
                ++index;
            }

            index_ = offset;
        }

        Normalize();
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
     * @brief Returns the high 8 bits of an 8-by-8-bit multiplication.
     * @param a Left operand.
     * @param b Right operand.
     * @return High 8 bits of the product.
     */
    QENTEM_INLINE static Number_T MultiplyHigh(Number_T a, Number_T b) noexcept {
        const SizeT16 product = (static_cast<SizeT16>(a) * static_cast<SizeT16>(b));
        return static_cast<Number_T>(product >> shift_);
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
     * @brief Multiplies two limbs and adds an existing result limb and carry.
     *
     * Computes @p number * @p multiplier + @p accumulator + @p carry as a
     * double-width value. The low limb replaces @p number and the high limb
     * is returned. The complete mathematical result fits in two limbs.
     *
     * @param[in,out] number Left operand; replaced by the low result limb.
     * @param[in] multiplier Right operand.
     * @param[in] accumulator Existing destination limb to accumulate.
     * @param[in] carry Carry from the preceding multiply-accumulate.
     * @return High limb of the result.
     */
    QENTEM_INLINE static Number_T MultiplyAdd(Number_T &number, Number_T multiplier, Number_T accumulator,
                                              Number_T carry) noexcept {
        Number_T high = Multiply(number, multiplier);

        Number_T previous = number;

        number = static_cast<Number_T>(number + accumulator);
        high   = static_cast<Number_T>(high + static_cast<Number_T>(number < previous));

        previous = number;

        number = static_cast<Number_T>(number + carry);
        high   = static_cast<Number_T>(high + static_cast<Number_T>(number < previous));

        return high;
    }

    /**
     * @brief Squares an 8-bit limb and returns the upper half of the product.
     * @param[in,out] number Limb to square; replaced by the low 8 product bits.
     * @return High 8 bits of the 16-bit square.
     */
    QENTEM_INLINE static Number_T Square(Number_T &number) noexcept {
        return Multiply(number, number);
    }

    /**
     * @brief Squares a limb and accumulates an accumulator and carry.
     *
     * Computes @c number * @c number + @p accumulator + @p carry as a double-width
     * value. The low limb replaces @p number and the high limb is returned.
     * The complete result fits in two limbs.
     *
     * @param[in,out] number Operand to square; replaced by the low result limb.
     * @param[in] accumulator Existing destination limb to accumulate.
     * @param[in] carry Carry from the preceding square-accumulate operation.
     * @return High limb of the accumulated square.
     */
    QENTEM_INLINE static Number_T SquareAdd(Number_T &number, Number_T accumulator, Number_T carry) noexcept {
        Number_T high = Square(number);

        Number_T previous = number;

        number = static_cast<Number_T>(number + accumulator);
        high   = static_cast<Number_T>(high + static_cast<Number_T>(number < previous));

        previous = number;

        number = static_cast<Number_T>(number + carry);
        high   = static_cast<Number_T>(high + static_cast<Number_T>(number < previous));

        return high;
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
     * @brief Returns the high 16 bits of a 16-by-16-bit multiplication.
     * @param a Left operand.
     * @param b Right operand.
     * @return High 16 bits of the product.
     */
    QENTEM_INLINE static Number_T MultiplyHigh(Number_T a, Number_T b) noexcept {
        const SizeT32 product = (static_cast<SizeT32>(a) * static_cast<SizeT32>(b));
        return static_cast<Number_T>(product >> shift_);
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
     * @brief Multiplies two limbs and adds an existing result limb and carry.
     *
     * Computes @p number * @p multiplier + @p accumulator + @p carry as a
     * double-width value. The low limb replaces @p number and the high limb
     * is returned. The complete mathematical result fits in two limbs.
     *
     * @param[in,out] number Left operand; replaced by the low result limb.
     * @param[in] multiplier Right operand.
     * @param[in] accumulator Existing destination limb to accumulate.
     * @param[in] carry Carry from the preceding multiply-accumulate.
     * @return High limb of the result.
     */
    QENTEM_INLINE static Number_T MultiplyAdd(Number_T &number, Number_T multiplier, Number_T accumulator,
                                              Number_T carry) noexcept {
        Number_T high = Multiply(number, multiplier);

        Number_T previous = number;

        number = static_cast<Number_T>(number + accumulator);
        high   = static_cast<Number_T>(high + static_cast<Number_T>(number < previous));

        previous = number;

        number = static_cast<Number_T>(number + carry);
        high   = static_cast<Number_T>(high + static_cast<Number_T>(number < previous));

        return high;
    }

    /**
     * @brief Squares a 16-bit limb and returns the upper half of the product.
     * @param[in,out] number Limb to square; replaced by the low 16 product bits.
     * @return High 16 bits of the 32-bit square.
     */
    QENTEM_INLINE static Number_T Square(Number_T &number) noexcept {
        return Multiply(number, number);
    }

    /**
     * @brief Squares a limb and accumulates an accumulator and carry.
     *
     * Computes @c number * @c number + @p accumulator + @p carry as a double-width
     * value. The low limb replaces @p number and the high limb is returned.
     * The complete result fits in two limbs.
     *
     * @param[in,out] number Operand to square; replaced by the low result limb.
     * @param[in] accumulator Existing destination limb to accumulate.
     * @param[in] carry Carry from the preceding square-accumulate operation.
     * @return High limb of the accumulated square.
     */
    QENTEM_INLINE static Number_T SquareAdd(Number_T &number, Number_T accumulator, Number_T carry) noexcept {
        Number_T high = Square(number);

        Number_T previous = number;

        number = static_cast<Number_T>(number + accumulator);
        high   = static_cast<Number_T>(high + static_cast<Number_T>(number < previous));

        previous = number;

        number = static_cast<Number_T>(number + carry);
        high   = static_cast<Number_T>(high + static_cast<Number_T>(number < previous));

        return high;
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
     * @brief Returns the high 32 bits of a 32-by-32-bit multiplication.
     * @param a Left operand.
     * @param b Right operand.
     * @return High 32 bits of the product.
     */
    QENTEM_INLINE static Number_T MultiplyHigh(Number_T a, Number_T b) noexcept {
        if constexpr (!QentemConfig::Has64BitPointers) {
            Number_T low = a;
            return DoubleWidthArithmetic<Number_T, 64>::Multiply(low, b);
        } else {
            const SizeT64 product = (static_cast<SizeT64>(a) * static_cast<SizeT64>(b));
            return static_cast<Number_T>(product >> shift_);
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
     * @brief Multiplies two limbs and adds an existing result limb and carry.
     *
     * Computes @p number * @p multiplier + @p accumulator + @p carry as a
     * double-width value. The low limb replaces @p number and the high limb
     * is returned. The complete mathematical result fits in two limbs.
     *
     * @param[in,out] number Left operand; replaced by the low result limb.
     * @param[in] multiplier Right operand.
     * @param[in] accumulator Existing destination limb to accumulate.
     * @param[in] carry Carry from the preceding multiply-accumulate.
     * @return High limb of the result.
     */
    QENTEM_INLINE static Number_T MultiplyAdd(Number_T &number, Number_T multiplier, Number_T accumulator,
                                              Number_T carry) noexcept {
        Number_T high = Multiply(number, multiplier);

        Number_T previous = number;

        number = static_cast<Number_T>(number + accumulator);
        high   = static_cast<Number_T>(high + static_cast<Number_T>(number < previous));

        previous = number;

        number = static_cast<Number_T>(number + carry);
        high   = static_cast<Number_T>(high + static_cast<Number_T>(number < previous));

        return high;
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

    /**
     * @brief Squares a limb and accumulates an accumulator and carry.
     *
     * Computes @c number * @c number + @p accumulator + @p carry as a double-width
     * value. The low limb replaces @p number and the high limb is returned.
     * The complete result fits in two limbs.
     *
     * @param[in,out] number Operand to square; replaced by the low result limb.
     * @param[in] accumulator Existing destination limb to accumulate.
     * @param[in] carry Carry from the preceding square-accumulate operation.
     * @return High limb of the accumulated square.
     */
    QENTEM_INLINE static Number_T SquareAdd(Number_T &number, Number_T accumulator, Number_T carry) noexcept {
        Number_T high = Square(number);

        Number_T previous = number;

        number = static_cast<Number_T>(number + accumulator);
        high   = static_cast<Number_T>(high + static_cast<Number_T>(number < previous));

        previous = number;

        number = static_cast<Number_T>(number + carry);
        high   = static_cast<Number_T>(high + static_cast<Number_T>(number < previous));

        return high;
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
    QENTEM_INLINE static void DivideX86(Number_T &dividend_high, Number_T &dividend_low, const Number_T divisor,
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
    QENTEM_INLINE static Number_T MultiplyX86(Number_T &number, Number_T multiplier) noexcept {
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
    QENTEM_INLINE static Number_T MultiplyARM64(Number_T &number, Number_T multiplier) noexcept {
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
    QENTEM_INLINE static Number_T MultiplyRISCV64(Number_T &number, Number_T multiplier) noexcept {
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
     * @brief Returns the high 64 bits of a 64-by-64-bit multiplication.
     *
     * x86-64 uses MULQ, AArch64 uses UMULH, and RV64 uses MULHU. Other
     * targets use the existing full-width multiplication backend.
     * @param[in] a Left operand.
     * @param[in] b Right operand.
     * @return High 64 bits of the product.
     */
    QENTEM_INLINE static Number_T MultiplyHigh(Number_T a, Number_T b) noexcept {
#if defined(__x86_64__) && (defined(__GNUC__) || defined(__clang__))
        Number_T high;
        __asm__("mulq %[multiplier]" : "=d"(high), "+a"(a) : [multiplier] "rm"(b) : "cc");
        return high;
#elif defined(__aarch64__) && (defined(__GNUC__) || defined(__clang__))
        Number_T high;
        __asm__("umulh %0, %1, %2" : "=r"(high) : "r"(a), "r"(b));
        return high;
#elif defined(__riscv) && defined(__riscv_xlen) && (__riscv_xlen == 64) && defined(__riscv_mul) &&                     \
    (defined(__GNUC__) || defined(__clang__))
        Number_T high;
        __asm__("mulhu %0, %1, %2" : "=r"(high) : "r"(a), "r"(b));
        return high;
#else
        Number_T low = a;
        return Multiply(low, b);
#endif
    }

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
    QENTEM_INLINE static Number_T MultiplyAdd(Number_T &number, Number_T multiplier, Number_T carry) noexcept {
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
     * @brief Multiplies two limbs and adds an existing result limb and carry.
     *
     * Computes @p number * @p multiplier + @p accumulator + @p carry as a
     * 128-bit value. The low half replaces @p number and the high half is
     * returned. x86-64 and AArch64 use their native double-width multiply
     * instructions; other targets use the selected portable multiplication
     * backend and explicit carry detection.
     *
     * The maximum input combination is (2^64 - 1)^2 + 2(2^64 - 1),
     * which is exactly 2^128 - 1, so no 129-bit intermediate is required.
     *
     * @param[in,out] number Left operand; replaced by the low 64 result bits.
     * @param[in] multiplier Right operand.
     * @param[in] accumulator Existing destination limb to accumulate.
     * @param[in] carry Carry from the preceding multiply-accumulate.
     * @return High 64 bits of the result.
     */
    QENTEM_INLINE static Number_T MultiplyAdd(Number_T &number, Number_T multiplier, Number_T accumulator,
                                              Number_T carry) noexcept {
#if defined(__x86_64__) && (defined(__GNUC__) || defined(__clang__))
        Number_T low;
        Number_T high;

        __asm__("mulq %[multiplier]\n\t"
                "addq %[accumulator], %%rax\n\t"
                "adcq $0, %%rdx\n\t"
                "addq %[carry], %%rax\n\t"
                "adcq $0, %%rdx"
                : "=&a"(low), "=&d"(high)
                : "0"(number), [multiplier] "rm"(multiplier), [accumulator] "r"(accumulator), [carry] "r"(carry)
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
                "adc   %1, %1, xzr\n\t"
                "adds  %0, %0, %5\n\t"
                "adc   %1, %1, xzr"
                : "=&r"(low), "=&r"(high)
                : "r"(a), "r"(multiplier), "r"(accumulator), "r"(carry)
                : "cc");

        number = low;
        return high;
#else
        Number_T high = Multiply(number, multiplier);

        Number_T previous = number;

        number = static_cast<Number_T>(number + accumulator);
        high   = static_cast<Number_T>(high + static_cast<Number_T>(number < previous));

        previous = number;

        number = static_cast<Number_T>(number + carry);
        high   = static_cast<Number_T>(high + static_cast<Number_T>(number < previous));

        return high;
#endif
    }

    /**
     * @brief Squares a 64-bit limb and accumulates an accumulator and carry.
     *
     * Computes @c number * @c number + @p accumulator + @p carry as a 128-bit value.
     * The low 64 bits replace @p number and the high 64 bits are returned.
     * x86-64 and AArch64 use native double-width instructions; other targets
     * use the selected multiplication backend and explicit carry detection.
     *
     * @param[in,out] number Operand to square; replaced by the low result bits.
     * @param[in] accumulator Existing destination limb to accumulate.
     * @param[in] carry Carry from the preceding square-accumulate operation.
     * @return High 64 bits of the accumulated square.
     */
    QENTEM_INLINE static Number_T SquareAdd(Number_T &number, Number_T accumulator, Number_T carry) noexcept {
#if defined(__x86_64__) && (defined(__GNUC__) || defined(__clang__))
        Number_T low;
        Number_T high;

        __asm__("mulq %[square]\n\t"
                "addq %[accumulator], %%rax\n\t"
                "adcq $0, %%rdx\n\t"
                "addq %[carry], %%rax\n\t"
                "adcq $0, %%rdx"
                : "=&a"(low), "=&d"(high)
                : "0"(number), [square] "rm"(number), [accumulator] "r"(accumulator), [carry] "r"(carry)
                : "cc");

        number = low;
        return high;

#elif defined(__aarch64__) && (defined(__GNUC__) || defined(__clang__))
        const Number_T a = number;

        Number_T low;
        Number_T high;

        __asm__("mul   %0, %2, %2\n\t"
                "umulh %1, %2, %2\n\t"
                "adds  %0, %0, %3\n\t"
                "adc   %1, %1, xzr\n\t"
                "adds  %0, %0, %4\n\t"
                "adc   %1, %1, xzr"
                : "=&r"(low), "=&r"(high)
                : "r"(a), "r"(accumulator), "r"(carry)
                : "cc");

        number = low;
        return high;

#else
        Number_T high = Square(number);

        Number_T previous = number;

        number = static_cast<Number_T>(number + accumulator);
        high   = static_cast<Number_T>(high + static_cast<Number_T>(number < previous));

        previous = number;

        number = static_cast<Number_T>(number + carry);
        high   = static_cast<Number_T>(high + static_cast<Number_T>(number < previous));

        return high;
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
    QENTEM_INLINE static Number_T Multiply(Number_T &number, Number_T multiplier) noexcept {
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
    QENTEM_INLINE static Number_T Square(Number_T &number) noexcept {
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
