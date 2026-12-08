/**
 * @file MemoryUtils.hpp
 * @brief Low-level memory fill, copy, and alignment utilities.
 *
 * Provides fast, reserve-free operations for zeroing memory, filling with a value,
 * copying data, and adjusting sizes to alignment boundaries.
 *
 * This header does *not* manage memory ownership or object construction.
 *
 * @copyright Copyright (c) 2026 Hani Ammar
 * @license MIT
 */

#ifndef QENTEM_MEMORY_UTILS_H
#define QENTEM_MEMORY_UTILS_H

#include "Qentem/Platform.hpp"

#ifndef QENTEM_NO_CUSTOM_PLACEMENT_NEW
inline QENTEM_INLINE void *operator new(Qentem::SystemLong, void *pointer, bool) noexcept {
    return pointer;
}

inline QENTEM_INLINE void operator delete(void *, void *, bool) noexcept {
    // no-op, only needed to satisfy compiler
}
#endif

#if defined(_MSC_VER)
#define QENTEM_RESTRICT __restrict
#elif defined(__GNUC__) || defined(__clang__)
#define QENTEM_RESTRICT __restrict__
#else
#define QENTEM_RESTRICT
#endif

namespace Qentem {

struct MemoryUtils {
    /**
     * @brief Copies the object representations of multiple elements to another memory region.
     *
     * @details
     * Copies `count` consecutive elements of `Type_T` from the source memory region
     * to the destination. The implementation selects 64-bit, 32-bit, or byte-wise
     * copying according to the target architecture and the size and alignment
     * requirements of `Type_T`.
     *
     * This operation copies object representations directly. It does not invoke
     * constructors, assignment operators, or other type-specific operations.
     *
     * @tparam Type_T   The element type of the destination memory region.
     * @tparam Number_T The integer type used to specify the number of elements.
     *
     * @param to   Pointer to the writable destination memory region.
     * @param from Pointer to the readable source memory region.
     * @param count Number of elements to copy, not the number of bytes.
     *
     * @pre If `count` is positive and `to` is non-null, `to` must reference
     *      writable storage sufficient for `count` elements.
     * @pre If a copy is performed, `from` must reference readable storage
     *      containing at least `count` elements and must satisfy the alignment
     *      requirements of the selected copying path.
     * @pre The source and destination memory regions must not overlap.
     *      This is also the non-aliasing contract communicated by
     *      the `QENTEM_RESTRICT` qualifiers.
     * @pre The element count and resulting byte count must fit in the internal
     *      size type.
     *
     * @note Intended for copying object representations of trivially copyable
     *       types. The destination must already contain suitable objects or
     *       otherwise have an appropriate object lifetime established.
     *
     * @note A null destination pointer or a non-positive element count results
     *       in no operation.
     *
     * @return This function does not return a value.
     */
    template <typename Type_T, typename Number_T>
    QENTEM_INLINE static void CopyTo(Type_T *QENTEM_RESTRICT to, const void *QENTEM_RESTRICT from,
                                     Number_T count) noexcept {
#if defined(__GNUC__) || defined(__clang__)
        typedef SizeT64 __attribute__((__may_alias__)) SizeT64Alias;
        typedef SizeT32 __attribute__((__may_alias__)) SizeT32Alias;
#else
        using SizeT64Alias = SizeT64;
        using SizeT32Alias = SizeT32;
#endif

        using Count_T = decltype(sizeof(Type_T));

        constexpr Count_T TYPE_SIZE  = sizeof(Type_T);
        constexpr Count_T TYPE_ALIGN = alignof(Type_T);

        constexpr bool IS_ALIGNED8 =
            ((TYPE_ALIGN % alignof(SizeT64Alias)) == 0) && ((TYPE_SIZE % sizeof(SizeT64Alias)) == 0);

        constexpr bool IS_ALIGNED4 =
            ((TYPE_ALIGN % alignof(SizeT32Alias)) == 0) && ((TYPE_SIZE % sizeof(SizeT32Alias)) == 0);

        if ((to != nullptr) && (from != nullptr) && (count > 0)) {
            Count_T size   = static_cast<Count_T>(count);
            Count_T offset = 0;

            if constexpr (QentemConfig::Has64BitPointers && IS_ALIGNED8) {
                SizeT64Alias       *des64 = reinterpret_cast<SizeT64Alias *>(to);
                const SizeT64Alias *src64 = static_cast<const SizeT64Alias *>(from);

                size *= (TYPE_SIZE / sizeof(SizeT64Alias));

                do {
                    des64[offset] = src64[offset];
                    ++offset;
                } while (offset < size);
            } else if constexpr (IS_ALIGNED4) {
                SizeT32Alias       *des32 = reinterpret_cast<SizeT32Alias *>(to);
                const SizeT32Alias *src32 = static_cast<const SizeT32Alias *>(from);

                size *= (TYPE_SIZE / sizeof(SizeT32Alias));

                do {
                    des32[offset] = src32[offset];
                    ++offset;
                } while (offset < size);
            } else {
                unsigned char       *des8 = reinterpret_cast<unsigned char *>(to);
                const unsigned char *src8 = static_cast<const unsigned char *>(from);

                size *= TYPE_SIZE;

                do {
                    des8[offset] = src8[offset];
                    ++offset;
                } while (offset < size);
            }
        }
    }

    /**
     * @brief Sets the object representation of multiple elements to zero.
     *
     * @details
     * Clears `count` consecutive elements by writing zero to their underlying
     * memory representation. The implementation selects 64-bit, 32-bit, or
     * byte-wise stores according to the target architecture and the count and
     * alignment requirements of `Type_T`.
     *
     * This operation performs raw memory writes. It does not invoke constructors,
     * assignment operators, destructors, or type-specific initialization.
     *
     * @tparam Type_T   The element type of the memory region.
     * @tparam Number_T The integer type used to specify the number of elements.
     *
     * @param ptr  Pointer to the writable memory region.
     * @param count Number of elements to clear, not the number of bytes.
     *             Defaults to one element.
     *
     * @pre `ptr` must reference writable storage sufficient for `count` elements.
     * @pre The element count and resulting byte count must fit in the internal
     *      count type.
     *
     * @warning This function sets memory bytes to zero; it does not perform
     *          C++ value-initialization. Use it only when an all-zero object
     *          representation is suitable for the intended type and operation.
     *
     * @note A null pointer or a non-positive element count results in no operation.
     *
     * @return This function does not return a value.
     */
    template <typename Type_T, typename Number_T = SizeT32>
    QENTEM_INLINE static void SetToZero(Type_T *ptr, Number_T count = 1U) noexcept {
#if defined(__GNUC__) || defined(__clang__)
        typedef SizeT64 __attribute__((__may_alias__)) SizeT64Alias;
        typedef SizeT32 __attribute__((__may_alias__)) SizeT32Alias;
#else
        using SizeT64Alias = SizeT64;
        using SizeT32Alias = SizeT32;
#endif

        using Count_T = decltype(sizeof(Type_T));

        constexpr Count_T TYPE_SIZE  = sizeof(Type_T);
        constexpr Count_T TYPE_ALIGN = alignof(Type_T);

        constexpr bool IS_ALIGNED8 =
            ((TYPE_ALIGN % alignof(SizeT64Alias)) == 0) && ((TYPE_SIZE % sizeof(SizeT64Alias)) == 0);

        constexpr bool IS_ALIGNED4 =
            ((TYPE_ALIGN % alignof(SizeT32Alias)) == 0) && ((TYPE_SIZE % sizeof(SizeT32Alias)) == 0);

        if ((ptr != nullptr) && (count > 0)) {
            Count_T size   = static_cast<Count_T>(count);
            Count_T offset = 0;

            if constexpr (QentemConfig::Has64BitPointers && IS_ALIGNED8) {
                SizeT64Alias      *des64 = reinterpret_cast<SizeT64Alias *>(ptr);
                const SizeT64Alias value{0};

                size *= (TYPE_SIZE / sizeof(SizeT64Alias));

                do {
                    des64[offset] = value;
                    ++offset;
                } while (offset < size);
            } else if constexpr (IS_ALIGNED4) {
                SizeT32Alias      *des32 = reinterpret_cast<SizeT32Alias *>(ptr);
                const SizeT32Alias value{0};

                size *= (TYPE_SIZE / sizeof(SizeT32Alias));

                do {
                    des32[offset] = value;
                    ++offset;
                } while (offset < size);
            } else {
                unsigned char      *des8 = reinterpret_cast<unsigned char *>(ptr);
                const unsigned char value{0};

                size *= TYPE_SIZE;

                do {
                    des8[offset] = value;
                    ++offset;
                } while (offset < size);
            }
        }
    }

    /**
     * @brief Erases the contents of a memory region using volatile stores.
     *
     * @details
     * Overwrites the object representations of `count` consecutive elements with
     * zero. The implementation selects 64-bit, 32-bit, or byte-wise volatile
     * stores according to the target architecture and the count and alignment
     * requirements of `Type_T`.
     *
     * Unlike ordinary memory clearing, the stores are performed through volatile
     * pointers to discourage the compiler from eliminating them as dead stores.
     * The function is also marked as non-inline to discourage optimizations that
     * could undermine the intended erasure.
     *
     * This operation only overwrites the specified memory region. It does not
     * destroy objects, release memory, clear registers, erase temporary copies,
     * or guarantee removal of every copy of the sensitive data.
     *
     * @tparam Type_T   The element type of the memory region.
     * @tparam Number_T The integer type used to specify the number of elements.
     *
     * @param ptr  Pointer to the writable memory region to erase.
     * @param count Number of elements to erase, not the number of bytes.
     *
     * @pre `ptr` must reference writable storage sufficient for `count` elements.
     * @pre The element count and resulting byte count must fit in the internal
     *      count type.
     *
     * @warning The erased object representations must not subsequently be used
     *          as valid values unless their representation permits it.
     *
     * @note A null pointer or a non-positive element count results in no operation.
     *
     * @note Volatile stores and non-inlining are intended to resist dead-store
     *       elimination, but the guarantees provided by a particular compiler
     *       and target platform should be verified.
     *
     * @note This function does not provide thread synchronization or guarantee
     *       protection against copies made elsewhere in the program.
     *
     * @return This function does not return a value.
     */
    template <typename Type_T, typename Number_T>
    QENTEM_INLINE static void SecureErase(Type_T *ptr, Number_T count) noexcept {
#if defined(__GNUC__) || defined(__clang__)
        typedef SizeT64 __attribute__((__may_alias__)) SizeT64Alias;
        typedef SizeT32 __attribute__((__may_alias__)) SizeT32Alias;
#else
        using SizeT64Alias = SizeT64;
        using SizeT32Alias = SizeT32;
#endif

        using Count_T = decltype(sizeof(Type_T));

        constexpr Count_T TYPE_SIZE  = sizeof(Type_T);
        constexpr Count_T TYPE_ALIGN = alignof(Type_T);

        constexpr bool IS_ALIGNED8 =
            ((TYPE_ALIGN % alignof(SizeT64Alias)) == 0) && ((TYPE_SIZE % sizeof(SizeT64Alias)) == 0);

        constexpr bool IS_ALIGNED4 =
            ((TYPE_ALIGN % alignof(SizeT32Alias)) == 0) && ((TYPE_SIZE % sizeof(SizeT32Alias)) == 0);

        if ((ptr != nullptr) && (count > 0)) {
            Count_T size   = static_cast<Count_T>(count);
            Count_T offset = 0;

            if constexpr (QentemConfig::Has64BitPointers && IS_ALIGNED8) {
                volatile SizeT64Alias *des64 = reinterpret_cast<volatile SizeT64Alias *>(ptr);
                const SizeT64Alias     value{0};

                size *= (TYPE_SIZE / sizeof(SizeT64Alias));

                do {
                    des64[offset] = value;
                    ++offset;
                } while (offset < size);
            } else if constexpr (IS_ALIGNED4) {
                volatile SizeT32Alias *des32 = reinterpret_cast<volatile SizeT32Alias *>(ptr);
                const SizeT32Alias     value{0};

                size *= (TYPE_SIZE / sizeof(SizeT32Alias));

                do {
                    des32[offset] = value;
                    ++offset;
                } while (offset < size);
            } else {
                volatile unsigned char *des8 = reinterpret_cast<volatile unsigned char *>(ptr);
                const unsigned char     value{0};

                size *= TYPE_SIZE;

                do {
                    des8[offset] = value;
                    ++offset;
                } while (offset < size);
            }
        }
    }

    /**
     * @brief Sets the contents of a memory region to a specified value using volatile stores.
     *
     * @details
     * Assigns the specified `value` to each of `count` consecutive elements.
     * The assignments are performed through a volatile-qualified pointer to
     * discourage the compiler from eliminating the stores as dead stores.
     *
     * The function is also marked as non-inline to discourage optimizations
     * that could undermine the intended operation.
     *
     * Each element is assigned independently using the assignment rules of
     * `Type_T`. The element count is not a byte count.
     *
     * This operation only modifies the specified memory region. It does not
     * destroy objects, release memory, clear registers, erase temporary copies
     * of `value`, or guarantee removal of every copy of previously stored data.
     *
     * @tparam Type_T   The element type of the memory region.
     * @tparam Value_T  The type of the value assigned to each element.
     * @tparam Number_T The integer type used to specify the number of elements.
     *                  Defaults to `SizeT32`.
     *
     * @param ptr   Pointer to the writable memory region to modify.
     * @param value Value assigned to each element.
     * @param count  Number of elements to modify, not the number of bytes.
     *              Defaults to one.
     *
     * @pre `ptr` must reference writable storage containing at least `count`
     *      consecutive elements of `Type_T`.
     * @pre `Value_T` must be assignable to `Type_T` through a volatile-qualified
     *      destination.
     * @pre `Number_T` must be an integer type capable of representing the
     *      element count.
     *
     * @note A null pointer or a non-positive element count results in no operation.
     *
     * @note Volatile stores and non-inlining are intended to resist dead-store
     *       elimination, but the guarantees provided by a particular compiler
     *       and target platform should be verified.
     *
     * @note This function does not provide thread synchronization or guarantee
     *       protection against copies made elsewhere in the program.
     *
     * @warning Volatile stores and non-inlining alone do not guarantee secure
     *          erasure of sensitive data. This function is not a substitute for
     *          a platform-verified secure erasure mechanism.
     *
     * @return This function does not return a value.
     */
    template <typename Type_T, typename Value_T, typename Number_T = SizeT32>
    QENTEM_NOINLINE static void SecureSetToValue(Type_T *ptr, Value_T value, Number_T count = 1U) noexcept {
        if ((ptr != nullptr) && (count > 0)) {
            Number_T         offset = 0;
            volatile Type_T *des    = ptr;

            do {
                des[offset] = value;
                ++offset;
            } while (offset < count);
        }
    }

    /**
     * @brief Assigns the same value to multiple consecutive elements.
     *
     * @details
     * Assigns `value` to each of the `count` consecutive elements in the memory
     * region. The assignment is performed using the element's assignment
     * operator, preserving its normal type-specific assignment behavior.
     *
     * Unlike raw memory operations, this function performs typed assignments
     * and can therefore be used with types that implement appropriate assignment
     * semantics.
     *
     * @tparam Type_T  The element type of the destination memory region.
     * @tparam Value_T The type of the value assigned to each element.
     *
     * @param ptr   Pointer to the writable array of elements.
     * @param value Value assigned to every element.
     * @param count  Number of elements to assign.
     *
     * @pre `ptr` must reference writable storage containing at least `count`
     *      existing elements.
     * @pre `Type_T` must be assignable from `Value_T`.
     *
     * @note A null pointer or a zero element count results in no operation.
     *
     * @return This function does not return a value.
     */
    template <typename Type_T, typename Value_T, typename Number_T = SizeT32>
    QENTEM_INLINE static void SetToValue(Type_T *ptr, Value_T &&value, SizeT count = 1U) noexcept {
        if ((ptr != nullptr) && (count > 0)) {
            Number_T offset = 0;

            do {
                ptr[offset] = QUtility::Forward<Value_T>(value);
                ++offset;
            } while (offset != count);
        }
    }
    /////////////////////////////////////////////////////////////////////
    // size = the number of bytes
    // template <typename Number_T>
    // QENTEM_INLINE static void SetToZero(void *pointer, Number_T size) noexcept {
    //     Number_T offset = 0;

    //     // if (QentemConfig::IsSIMDEnabled) {
    //     //     const Number_T m_size = (size >> Platform::SIMD::Shift);

    //     //     if (m_size != 0) {
    //     //         offset = m_size;
    //     //         offset <<= Platform::SIMD::Shift;

    //     //         const Platform::SIMD::VAR_T  m_zero    = Platform::SIMD::Zero();
    //     //         Platform::SIMD::VAR_T       *m_pointer = (Platform::SIMD::VAR_T *)(pointer);
    //     //         const Platform::SIMD::VAR_T *end       = (m_pointer + m_size);

    //     //         do {
    //     //             Platform::SIMD::Store(m_pointer, m_zero);
    //     //             ++m_pointer;
    //     //         } while (m_pointer < end);
    //     //     }
    //     // }

    //     char *src = (char *)(pointer);

    //     while (offset < size) {
    //         src[offset] = 0;
    //         ++offset;
    //     }
    // }
    /////////////////////////////////////////////////////////////////////
    // size = the number of bytes
    // template <typename Number_T>
    // QENTEM_INLINE static void Copy(void *to, const void *from, Number_T size) noexcept {
    //     Number_T offset = 0;

    //     // if (QentemConfig::IsSIMDEnabled) {
    //     // const Number_T m_size = (size >> Platform::SIMD::Shift);

    //     //     if (m_size != 0) {
    //     //         offset = m_size;
    //     //         offset <<= Platform::SIMD::Shift;

    //     //         Platform::SIMD::VAR_T       *m_to   = (Platform::SIMD::VAR_T *)(to);
    //     //         const Platform::SIMD::VAR_T *m_form = (const Platform::SIMD::VAR_T *)(from);
    //     //         const Platform::SIMD::VAR_T *end    = (m_form + m_size);

    //     //         do {
    //     //             Platform::SIMD::Store(m_to, Platform::SIMD::Load(m_form));
    //     //             ++m_form;
    //     //             ++m_to;
    //     //         } while (m_form < end);
    //     //     }
    //     // }

    //     char       *des = (char *)(to);
    //     const char *src = (const char *)(from);

    //     while (offset < size) {
    //         des[offset] = src[offset];
    //         ++offset;
    //     }
    // }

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

    ///////////////////////////////////////////////////////////
    //               Construction / Initialization           //
    ///////////////////////////////////////////////////////////

    /**
     * @brief Constructs an object of type `Type_T` in-place at the given memory address.
     *
     * Uses Qentem's internal placement-new operator unless `QENTEM_NO_CUSTOM_PLACEMENT_NEW` is defined.
     * This safely constructs the object using perfect forwarding of constructor arguments.
     *
     * @tparam Type_T   The type of object to construct.
     * @tparam Values_T Constructor argument types (deduced).
     * @param item      Pointer to the memory location where the object will be constructed.
     * @param values    Arguments to forward to the constructor of `Type_T`.
     *
     * @note This function does not allocate memory. The caller must ensure `item` points to valid storage.
     */
    template <typename Type_T, typename... Values_T>
    QENTEM_INLINE static void Construct(Type_T *item, Values_T &&...values) noexcept {
#ifndef QENTEM_NO_CUSTOM_PLACEMENT_NEW
        new (item, false) Type_T{QUtility::Forward<Values_T>(values)...};
#else
        ::new (item) Type_T{QUtility::Forward<Values_T>(values)...};
#endif
    }

    /**
     * @brief Constructs a range of objects in-place, forwarding arguments to each.
     *
     * Constructs objects of type `Type_T` in the range [`item`, `end`), using the provided
     * arguments for each element. Useful for array initialization or bulk construction.
     *
     * @tparam Type_T   The type of object to construct.
     * @tparam Values_T Constructor argument types (deduced).
     * @param item      Start of the memory range.
     * @param end       One-past-the-end of the memory range.
     * @param values    Arguments to forward to each object's constructor.
     *
     * @note The caller must ensure the range is valid and uninitialized.
     */
    template <typename Type_T, typename... Values_T>
    QENTEM_INLINE static void ConstructRange(Type_T *item, const Type_T *end, Values_T &&...values) {
        while (item < end) {
            Construct(item, QUtility::Forward<Values_T>(values)...);
            ++item;
        }
    }

    ///////////////////////////////////////////////////////////
    //                    Destruction                       //
    ///////////////////////////////////////////////////////////

    /**
     * @brief Explicitly destroys an object by invoking its destructor.
     *
     * Destroys the object pointed to by `item` by directly calling its destructor.
     * Does not deallocate memory or null the pointer.
     *
     * @tparam Type_T The type of the object to destroy.
     * @param item    Pointer to the object to destroy. If `nullptr`, does nothing.
     */
    template <typename Type_T>
    QENTEM_INLINE static void Destruct(Type_T *item) noexcept {
        if (item != nullptr) {
            item->~Type_T();
        }
    }

    /**
     * @brief Destroys a range of objects in-place.
     *
     * Iterates through the range [`item`, `end`) and invokes the destructor on each object.
     * Used when releasing arrays or bulk-managed objects.
     *
     * @tparam Type_T The type of the objects to destroy.
     * @param item    Start of the object range.
     * @param end     One-past-the-end of the range.
     */
    template <typename Type_T>
    QENTEM_INLINE static void Destruct(Type_T *item, const Type_T *end) noexcept {
        while (item < end) {
            Destruct(item);
            ++item;
        }
    }
};

} // namespace Qentem

#endif // QENTEM_MEMORY_UTILS_H
