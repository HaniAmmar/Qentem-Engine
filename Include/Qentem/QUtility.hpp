/**
 * @file QUtility.hpp
 * @brief Lightweight value manipulation and sorting utilities.
 *
 * This header defines core language-level helpers for value movement, forwarding,
 * swapping, and in-place array sorting.
 *
 * - Forward<T>(x): Perfect forwarding for universal references
 * - Move(x): Emulates std::move for manual rvalue casts
 * - Swap(a, b): Value-swapping
 * - Sort<Ascend>(arr, start, end): Simple in-place quick-partition sort
 *
 * @copyright Copyright (c) 2026 Hani Ammar
 * @license MIT
 */

#ifndef QENTEM_UTILITY_H
#define QENTEM_UTILITY_H

#include "Qentem/QTraits.hpp"
#include "Qentem/Platform.hpp"

namespace Qentem {

struct QUtility {
    ///////////////////////////////////////////////////////////
    //                    Alignment                          //
    ///////////////////////////////////////////////////////////
    /**
     * @brief Rounds a size up to the next power of two.
     *
     * @details
     * Returns the smallest power of two that is greater than or equal to
     * `n_size`, with a minimum result of two.
     *
     * The implementation determines the position of the most significant set
     * bit and constructs the corresponding power of two. If that value is
     * smaller than the requested size, it advances to the next power of two.
     *
     * The function performs no runtime allocation or memory operations and
     * can be evaluated at compile time.
     *
     * @tparam Number_T The unsigned integer type used for the size.
     *
     * @param n_size The size to round up.
     *
     * @return The smallest power of two greater than or equal to `n_size`,
     *         with a minimum value of two.
     *
     * @pre `Number_T` must be an unsigned integer type capable of representing
     *      at least the value two.
     * @pre `n_size` must not exceed the highest power of two representable
     *      by `Number_T`.
     *
     * @note Values of zero and one both produce a result of two.
     * @note If `n_size` is already a power of two, it is returned unchanged.
     *
     * @par Examples
     * @code
     * AlignToPow2(0)  //  2
     * AlignToPow2(1)  //  2
     * AlignToPow2(2)  //  2
     * AlignToPow2(3)  //  4
     * AlignToPow2(4)  //  4
     * AlignToPow2(5)  //  8
     * AlignToPow2(8)  //  8
     * AlignToPow2(9)  // 16
     * AlignToPow2(17) // 32
     * @endcode
     *
     * @warning A value greater than the highest representable power of two
     *          cannot be rounded up without integer overflow.
     */
    template <typename Number_T>
    QENTEM_INLINE static constexpr Number_T AlignToPow2(Number_T n_size) noexcept {
        // Ensure scanned n_size is >= 2, so msb >= 1.
        Number_T size = static_cast<Number_T>(Number_T{1} << Platform::FindLastBit(n_size | Number_T{2}));

        // If n_size wasn’t already exactly that power-of-two, bump up
        size <<= SizeT32(size < n_size);

        return size;
    }

    template <typename Number_T, typename Alignment_T>
    QENTEM_FORCE_INLINE static constexpr Number_T AlignUp(Number_T size, Alignment_T alignment) noexcept {
        static_assert(Number_T(-1) > Number_T(0), "Number_T must be unsigned");
        static_assert(Alignment_T(-1) > Alignment_T(0), "Alignment_T must be unsigned");

        return ((size + static_cast<Number_T>(alignment - Alignment_T{1})) &
                ~(static_cast<Number_T>(alignment - Alignment_T{1})));
    }

    template <typename Number_T, typename Alignment_T>
    QENTEM_FORCE_INLINE static constexpr Number_T AlignDown(Number_T size, Alignment_T alignment) noexcept {
        static_assert(Number_T(-1) > Number_T(0), "Number_T must be unsigned");
        static_assert(Alignment_T(-1) > Alignment_T(0), "Alignment_T must be unsigned");

        return (size & ~(static_cast<Number_T>(alignment - Alignment_T{1})));
    }

    template <typename Number_T, typename Alignment_T>
    QENTEM_FORCE_INLINE static constexpr bool IsAligned(Number_T size, Alignment_T alignment) noexcept {
        static_assert(Number_T(-1) > Number_T(0), "Number_T must be unsigned");
        static_assert(Alignment_T(-1) > Alignment_T(0), "Alignment_T must be unsigned");

        return ((size & static_cast<Number_T>(alignment - Number_T{1})) == 0);
    }
    ///////////////////////////////////////////////////////////
    //                      Forward                          //
    ///////////////////////////////////////////////////////////
    template <typename Type_T>
    QENTEM_FORCE_INLINE static constexpr Type_T &&
    Forward(typename QTraits::ReferenceType<Type_T>::Type &value) noexcept {
        return static_cast<Type_T &&>(value);
    }

    template <typename Type_T>
    QENTEM_FORCE_INLINE static constexpr Type_T &&
    Forward(typename QTraits::ReferenceType<Type_T>::Type &&value) noexcept {
        static_assert(!QTraits::IsLValueReference<Type_T>::Value, "Forward<T>(x): Cannot forward an lvalue as rvalue.");
        return static_cast<Type_T &&>(value);
    }

    ///////////////////////////////////////////////////////////
    //                      Move                             //
    ///////////////////////////////////////////////////////////
    template <typename Type_T>
    QENTEM_FORCE_INLINE static constexpr typename QTraits::ReferenceType<Type_T>::Type &&Move(Type_T &&value) noexcept {
        return static_cast<typename QTraits::ReferenceType<Type_T>::Type &&>(value);
    }
    ///////////////////////////////////////////////////////////
    //                      Swap                             //
    ///////////////////////////////////////////////////////////
    template <typename Type_T>
    QENTEM_INLINE static void Swap(Type_T &item1, Type_T &item2) noexcept {
        Type_T item = Move(item1);
        item1       = Move(item2);
        item2       = Move(item);
    }
    ///////////////////////////////////////////////////////////
    //                      Sort                             //
    ///////////////////////////////////////////////////////////
    template <bool Ascend_T, typename Type_T, typename Number_T>
    static void Sort(Type_T *arr, Number_T start, Number_T end) noexcept {
        static_assert(Number_T(-1) > Number_T(0), "Number_T must be unsigned");

        if (start != end) {
            Type_T  &item   = arr[start];
            Number_T index  = start;
            Number_T offset = (start + Number_T{1});

            while (offset < end) {
                if (Ascend_T) {
                    if (arr[offset] < item) {
                        ++index;
                        Swap(arr[index], arr[offset]);
                    }
                } else {
                    if (arr[offset] > item) {
                        ++index;
                        Swap(arr[index], arr[offset]);
                    }
                }

                ++offset;
            }

            if (index != start) {
                Swap(arr[index], arr[start]);
            }

            Sort<Ascend_T>(arr, start, index);
            ++index;
            Sort<Ascend_T>(arr, index, end);
        }
    }
};

} // namespace Qentem

#endif // QENTEM_UTILITY_H
