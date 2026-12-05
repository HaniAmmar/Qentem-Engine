
/**
 * @file FixedHashTable.hpp
 * @brief Fixed-capacity ordered hash containers.
 *
 * @details
 * Provides fixed-capacity alternatives to Qentem's HArray and HList
 * containers. Both containers use the existing hash-table implementation
 * while storing their backing memory directly inside each container instance.
 *
 * The fixed memory backend eliminates dynamic allocation and prevents
 * storage from growing beyond the capacity specified at compile time.
 *
 * Two container types are provided:
 *
 * - FixedHArray: An ordered associative array that stores key/value pairs.
 * - FixedHList:  An ordered hash list that stores unique keys without
 *   associated values.
 *
 * @section fixed_hash_table_features Features
 *
 * - Fixed storage allocated as part of the container object.
 * - No dynamic allocation for the hash-table backing storage.
 * - Independent storage for every container instance.
 * - Preserves the ordering and lookup behavior of HArray and HList.
 * - Supports the existing insertion, lookup, removal, and traversal APIs.
 * - Does not support dynamic storage expansion or shrinking.
 *
 * @section fixed_hash_table_capacity Capacity
 *
 * Capacity is specified through the Capacity_T template parameter.
 * It represents the maximum number of hash-table storage slots available
 * to the container.
 *
 * The runtime constructor can initialize the container with a capacity
 * up to Capacity_T. The underlying hash table aligns requested capacities
 * to the next power of two, so Capacity_T should be a non-zero power of
 * two when the entire storage capacity is intended to be available.
 *
 * A request exceeding the fixed capacity is treated as a fatal error
 * by the fixed memory backend.
 *
 * The fixed capacity is independent of the key values themselves.
 * For example, a FixedHArray with a capacity of 8 can store eight entries
 * regardless of whether their keys are 1, 100, or 1000000.
 *
 * @warning Do not insert more entries than the configured capacity allows.
 *          The fixed backend cannot allocate additional storage.
 *
 * @section fixed_hash_table_examples Examples
 *
 * @subsection fixed_harray_example FixedHArray
 *
 * Stores key/value pairs and provides hash-based key lookup.
 *
 * @code
 * #include "Qentem/QConsole.hpp"
 * #include "Qentem/FixedHashTable.hpp"
 *
 * using namespace Qentem;
 *
 * FixedHArray<int, int, 8> values{8};
 *
 * values.Insert(1, 10);
 *
 * QConsole::Print(values[1]); // 10
 * QConsole::Print(values.Has(1)); // true
 *
 * values.Insert(2, 20);
 *
 * const int *value = values.GetValue(2);
 *
 * if (value != nullptr) {
 *     QConsole::Print(*value); // 20
 * }
 *
 * values.Remove(1);
 *
 * QConsole::Print(values.Has(1)); // false
 * @endcode
 *
 * @note
 * operator[] inserts a default-initialized entry when the requested key
 * does not already exist. Use GetValue() when lookup should not insert
 * a missing key.
 *
 * @subsection fixed_hhlist_example FixedHList
 *
 * Stores unique keys without associated values. Has() can be used to
 * check whether a key exists.
 *
 * @code
 * #include "Qentem/QConsole.hpp"
 * #include "Qentem/FixedHashTable.hpp"
 *
 * using namespace Qentem;
 *
 * FixedHList<int, 8> keys{8};
 *
 * keys.Insert(1);
 *
 * QConsole::Print(keys.Has(1)); // true
 *
 * keys.Insert(2);
 *
 * QConsole::Print(keys.Has(2)); // true
 *
 * keys.Remove(1);
 *
 * QConsole::Print(keys.Has(1)); // false
 * @endcode
 *
 * Inserting an existing key does not create a duplicate entry.
 *
 * @copyright Copyright (c) 2026 Hani Ammar
 * @license MIT
 */

#ifndef QENTEM_FIXED_HASH_TABLE_H
#define QENTEM_FIXED_HASH_TABLE_H

#include "Qentem/HArray.hpp"
#include "Qentem/HList.hpp"

namespace Qentem {

/**
 * @brief Fixed-capacity memory backend for hash-table containers.
 *
 * Provides an embedded storage array with a compile-time capacity.
 * The backing storage belongs to the container instance and does not
 * require dynamic allocation.
 *
 * The backend implements the memory-provider interface used by
 * HArray and HList.
 *
 * @tparam Capacity_T
 *         Maximum number of hash-table storage slots.
 *
 * @note Capacity_T should be a non-zero power of two to use the entire
 *       configured capacity with the underlying hash-table implementation.
 */
template <SizeT32 Capacity_T>
struct FixedHashTableBackend {
    static_assert((Capacity_T > 0), "Capacity must be greater than zero.");
    static_assert((Capacity_T > 0) && ((Capacity_T & (Capacity_T - 1)) == 0), "Capacity_T must be power-of-two");

    /**
     * @brief Validates a storage reservation request.
     *
     * The backing array is already allocated as part of the container.
     * No allocation or storage relocation is performed.
     *
     * @param storage
     *        Reference to the fixed-size storage array.
     *
     * @param capacity
     *        Requested capacity.
     *
     * @warning Requests exceeding Capacity_T trigger the backend's
     *          fail-fast termination path.
     */
    template <typename HItem_T, typename Number_T>
    static constexpr void Reserve(HItem_T (&)[Capacity_T], Number_T &capacity) {
        if (capacity > Capacity_T) {
#if defined(_WIN32)
            ::ExitProcess(num);
#elif defined(__linux__)
            __builtin_trap();
#else
            _exit(-11);
            __builtin_unreachable();
#endif
        }
    }

    /**
     * @brief Releases storage.
     *
     * Does nothing because storage belongs to the container instance
     * and is released automatically when the container is destroyed.
     *
     * @param storage
     *        Unused storage pointer.
     *
     * @param capacity
     *        Unused capacity.
     */
    template <typename HItem_T, typename Number_T>
    static constexpr void Release(HItem_T *, Number_T) {
    }

    /**
     * @brief Attempts to shrink the storage.
     *
     * Shrinking is not supported because the storage has a fixed size.
     *
     * @param storage
     *        Unused storage pointer.
     *
     * @param from_size
     *        Current storage capacity.
     *
     * @param to_size
     *        Requested storage capacity.
     *
     * @return Always returns false.
     */
    template <typename HItem_T, typename Number_T>
    static constexpr bool Shrink(HItem_T *, Number_T, Number_T) noexcept {
        return false;
    }

    /**
     * @brief Attempts to expand the storage.
     *
     * Expansion is not supported because the storage has a fixed size.
     *
     * @param storage
     *        Unused storage pointer.
     *
     * @param from_size
     *        Current storage capacity.
     *
     * @param to_size
     *        Requested storage capacity.
     *
     * @return Always returns false.
     */
    template <typename HItem_T, typename Number_T>
    static constexpr bool TryExpand(HItem_T *, Number_T, Number_T) noexcept {
        return false;
    }

    /**
     * @brief Owns the embedded storage for a container instance.
     *
     * Each container receives its own storage array. No storage is shared
     * between instances of the same container type.
     *
     * @tparam Type_T
     *         Hash-table item type stored in the array.
     */
    template <typename Type_T>
    struct Data {
        Type_T storage_[Capacity_T];
    };
};

/**
 * @brief Fixed-capacity ordered associative array.
 *
 * FixedHArray stores key/value pairs in insertion order and supports
 * efficient hash-based key lookup.
 *
 * It provides the HArray interface while using embedded storage with
 * no dynamic allocation for the backing hash-table storage.
 *
 * Use operator[] or Get() to access or insert values by key, Insert()
 * to insert or update key/value pairs, and GetValue() to perform
 * a lookup without inserting a missing key.
 *
 * @tparam Key_T
 *         Type of the keys.
 *
 * @tparam Value_T
 *         Type of the associated values.
 *
 * @tparam Capacity_T
 *         Maximum number of storage slots.
 *
 * @see FixedHList
 * @see HArray
 *
 * @code
 * FixedHArray<int, int, 8> values{8};
 *
 * values.Insert(1, 100);
 * values.Insert(2, 200);
 *
 * QConsole::Print(values[1]); // 100
 * QConsole::Print(values[2]); // 200
 * @endcode
 */
template <typename Key_T, typename Value_T, SizeT32 Capacity_T>
using FixedHArray = typename HArraySelector<Key_T, SizeT, Value_T, 2, FixedHashTableBackend<Capacity_T>>::Type;

/**
 * @brief Fixed-capacity ordered hash list.
 *
 * FixedHList stores unique keys without associated values.
 * It preserves insertion order and provides efficient hash-based
 * membership checks.
 *
 * It provides the HList interface while using embedded storage with
 * no dynamic allocation for the backing hash-table storage.
 *
 * Use Insert() to add keys, Has() to check membership, and Remove()
 * to remove keys.
 *
 * @tparam Key_T
 *         Type of the keys.
 *
 * @tparam Capacity_T
 *         Maximum number of storage slots.
 *
 * @see FixedHArray
 * @see HList
 *
 * @code
 * FixedHList<int, 8> keys{8};
 *
 * keys.Insert(10);
 * keys.Insert(20);
 *
 * QConsole::Print(keys.Has(10)); // true
 * QConsole::Print(keys.Has(30)); // false
 * @endcode
 */
template <typename Key_T, SizeT32 Capacity_T>
using FixedHList = typename HListSelector<Key_T, SizeT, 2, FixedHashTableBackend<Capacity_T>>::Type;

} // namespace Qentem

#endif
