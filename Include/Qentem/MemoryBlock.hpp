/**
 * @file MemoryBlock.hpp
 * @brief Self-contained memory block with metadata-free allocations and bitfield tracking.
 *
 * Reserves one contiguous operating-system memory region for the MemoryBlock
 * descriptor, its allocation bitfield table, and the usable allocation area.
 * The descriptor is placed at the beginning of the reservation. The bitfield
 * table follows the descriptor, and the aligned allocation area follows the
 * table. Allocation state is tracked in the table without storing per-allocation
 * metadata in user allocations.
 *
 * MemoryBlock serves as the backing unit of ReserverCore. Keeping the descriptor
 * and its backing storage in one reservation gives the block a stable address
 * and a single lifetime.
 *
 * @copyright Copyright (c) 2026 Hani Ammar
 * @license MIT
 */

#ifndef QENTEM_MEMORY_BLOCK_HPP
#define QENTEM_MEMORY_BLOCK_HPP

#include "Qentem/SystemMemory.hpp"

#ifdef QENTEM_ENABLE_MEMORY_RECORD
#include "Qentem/MemoryRecord.hpp"
#endif

namespace Qentem {

/**
 * @brief Self-contained backing block for aligned, metadata-free allocations.
 *
 * A block's descriptor is placed at the beginning of its operating-system
 * reservation. The bitmap table and usable allocation interval follow it in
 * the same reservation. The bitmap is outside user allocations, and the
 * descriptor remains at a stable address for the lifetime of the reservation.
 *
 * @tparam Alignment_T Minimum allocation alignment and chunk size in bytes.
 *                     It must be a nonzero power of two.
 *
 * @note MemoryBlock is neither copyable nor movable because its address is tied
 *       to the operating-system reservation that contains the descriptor.
 */
template <SizeT32 Alignment_T>
struct MemoryBlock {
    /// All-one bitmap entry used to mark allocated or unavailable chunks.
    static constexpr SystemLong MAX_SYSTEM_INT_TYPE = ~SystemLong{0};
    /// Base-2 shift corresponding to the number of bits in one byte.
    static constexpr SizeT32 BITS_IN_CHAR_SHIFT = Platform::FindFirstBitConstexpr(8U);
    /// Size of a pointer, in bytes; bitmap entries use this width.
    static constexpr SizeT32 PTR_SIZE = sizeof(void *);
    /// Number of allocation-state bits represented by one bitmap entry.
    static constexpr SizeT32 BIT_WIDTH = (PTR_SIZE << BITS_IN_CHAR_SHIFT);
    /// Base-2 shift corresponding to the pointer size in bytes.
    static constexpr SizeT32 PTR_SIZE_SHIFT = Platform::FindFirstBitConstexpr(PTR_SIZE);
    /// Mask containing the low bits below an Alignment_T boundary.
    static constexpr SystemLong ALIGNMENT_MASK = static_cast<SystemLong>(Alignment_T - 1U);
    /// Inverse alignment mask used to round addresses down to Alignment_T.
    static constexpr SystemLong ALIGNMENT_MASK_INV = ~ALIGNMENT_MASK;

    /**
     * @brief Disables direct construction, destruction, copying, and moving.
     *
     * MemoryBlock descriptors are intended to be provisioned in their backing
     * reservation by New() and released together with that reservation by
     * Release(). They are not independently allocated or managed objects.
     */
    MemoryBlock()                               = delete;
    ~MemoryBlock()                              = delete;
    MemoryBlock(const MemoryBlock &)            = delete;
    MemoryBlock(MemoryBlock &&)                 = delete;
    MemoryBlock &operator=(const MemoryBlock &) = delete;
    MemoryBlock &operator=(MemoryBlock &&)      = delete;

    /**
     * @brief Creates and initializes a memory block with at least the requested capacity.
     *
     * Reserves a contiguous memory region from the operating system and writes the
     * block descriptor into the beginning of that region. No separate allocation is
     * made for the descriptor. The reservation is rounded up to a page boundary and
     * is never smaller than one system page.
     *
     * The MemoryBlock object, allocation bitfield table, and usable allocation
     * region are stored within the same reserved memory region.
     *
     * During initialization:
     * - Storage for the MemoryBlock descriptor occupies the beginning of the
     *   reservation; its fields are populated directly by this factory.
     * - Space following the object is reserved for the allocation bitfield table.
     * - The physical table storage is rounded up to a pointer-sized boundary.
     * - The usable allocation region begins at the next address aligned to
     *   Alignment_T after the table storage.
     * - The usable allocation region ends at the preceding address aligned to
     *   Alignment_T at or before the end of the reservation.
     * - The required number of bitmap entries and the mask for unused bits in
     *   the final entry are calculated from the usable allocation size.
     * - Internal tracking values are initialized for region reservation and
     *   release operations.
     *
     * The resulting memory layout consists of the MemoryBlock object, its
     * allocation bitfield table, and an aligned usable memory region. The
     * bitfield table tracks allocation availability at Alignment_T granularity.
     *
     * Capacity() excludes the MemoryBlock object itself but includes the
     * memory reserved for the bitfield table, alignment padding, and usable
     * allocation area. UsableSize() is the length of the aligned allocation
     * interval beginning at Data(). Its one-past-end address is
     * Data() + UsableSize(), which may precede End() when tail alignment
     * padding is present.
     *
     * No per-allocation metadata is stored within user allocations.
     *
     * @param capacity Minimum total number of bytes to reserve, including the
     *                 MemoryBlock object and its internal storage. The actual
     *                 reservation may be increased to satisfy page-size
     *                 requirements; the value and page-rounding adjustment
     *                 must be representable by SystemLong.
     *
     * @return Pointer to the MemoryBlock descriptor at the beginning of the
     *         reservation on success; nullptr when the reservation failure
     *         value recognized by this factory is returned.
     *
     * @pre Alignment_T must be a nonzero power of two.
     *
     * @note Use this factory to create managed blocks. The returned descriptor
     *       resides at the beginning of the operating-system reservation.
     * @note Table() points immediately after the descriptor, not to the original
     *       reservation address. Release() accounts for the descriptor prefix.
     * @note The descriptor and its backing storage share one reservation. The
     *       caller must check the returned pointer before using the block.
     */
    static MemoryBlock *New(SystemLong capacity) noexcept {
        static_assert((Alignment_T > 0) && ((Alignment_T & (Alignment_T - 1)) == 0),
                      "Alignment_T must be power-of-two");

        if (capacity > SystemMemory::GetPageSize()) {
            capacity = SystemMemory::AlignToPageSize(capacity);
        } else {
            capacity = SystemMemory::GetPageSize();
        }

        MemoryBlock *block = nullptr;

        char *table = static_cast<char *>(SystemMemory::Reserve(capacity));
#if !defined(QENTEM_SYSTEM_MEMORY_FALLBACK) && defined(__linux__)
        constexpr SystemLong MAX_LINUX_ERRNO = 4095;

        const SystemLong address = reinterpret_cast<SystemLong>(table);

        if ((address != 0) && (address < (SystemLong{0} - MAX_LINUX_ERRNO)))
#else
        if (table != nullptr)
#endif
        {
            block = reinterpret_cast<MemoryBlock *>(table);

#ifdef QENTEM_ENABLE_MEMORY_RECORD
            MemoryRecord::ReservedBlock(capacity);
#endif

            table += sizeof(MemoryBlock);
            capacity -= sizeof(MemoryBlock);

            SystemLong table_size = capacity;
            table_size >>= (DefaultAlignmentBit() + BITS_IN_CHAR_SHIFT);
            constexpr SystemLong pointer_mask = static_cast<SystemLong>(PTR_SIZE - 1U);
            table_size                        = ((table_size + pointer_mask) & ~pointer_mask);

            const SystemLong usable_base_raw     = reinterpret_cast<SystemLong>(table + table_size);
            const SystemLong aligned_usable_base = ((usable_base_raw + ALIGNMENT_MASK) & ALIGNMENT_MASK_INV);
            void            *data                = reinterpret_cast<char *>(aligned_usable_base);

            const SystemLong end_raw            = reinterpret_cast<SystemLong>(table + capacity);
            const SystemLong aligned_usable_end = (end_raw & ALIGNMENT_MASK_INV);
            const SystemLong usable_size        = (aligned_usable_end - aligned_usable_base);

            const SystemLong usable_chunks = (usable_size >> DefaultAlignmentBit());
            const SystemLong remainder     = (usable_chunks & (BIT_WIDTH - 1U));
            table_size                  = (usable_chunks >> TableBitShift()) + ((remainder != 0) ? SystemLong{1} : 0);
            const SystemLong table_mask = ((remainder != 0) ? (MAX_SYSTEM_INT_TYPE >> remainder) : 0);

            block->table_       = static_cast<void *>(table);
            block->data_        = data;
            block->prev_        = nullptr;
            block->next_        = nullptr;
            block->usable_size_ = usable_size;
            block->available_   = usable_size;
            block->next_index_  = 0;
            block->table_size_  = table_size;
            block->capacity_    = capacity;
            block->table_mask_  = table_mask;
        }

        return block;
    }

    /**
     * @brief Returns the beginning of the block's backing area, after its descriptor.
     *
     * The returned address is the first byte after the MemoryBlock object and
     * points to the allocation bitfield table. Capacity() bytes extend from
     * this address to End(). The original operating-system reservation begins
     * sizeof(MemoryBlock) bytes before Table().
     *
     * Table() is an internal boundary, not the start of the normal allocatable
     * area. Use Data() for ordinary allocations. Dedicated whole-block
     * reservations may use Table() because their bitmap is not used while the
     * block remains exhausted.
     *
     * @return Pointer immediately after the MemoryBlock descriptor.
     *
     * @see Data
     */
    QENTEM_INLINE void *Table() noexcept {
        return table_;
    }

    /**
     * @brief Returns the beginning of the block's backing area, after its descriptor.
     * @return Pointer immediately after the MemoryBlock descriptor.
     * @see Table
     */
    QENTEM_INLINE const void *Table() const noexcept {
        return table_;
    }

    /**
     * @brief Returns the start of the usable allocation area.
     *
     * This pointer marks the first byte that may be returned by allocation
     * requests. It is aligned according to `Alignment_T` and always resides
     * after the allocation bitfield table and any required alignment padding.
     *
     * @return Pointer to the first allocatable byte of the block.
     *
     * @see Table
     */
    QENTEM_INLINE void *Data() noexcept {
        return data_;
    }

    /**
     * @brief Returns the start of the aligned usable allocation area.
     *
     * The returned pointer is aligned to Alignment_T. The usable interval
     * extends for UsableSize() bytes from this address.
     *
     * @return Pointer to the first allocatable byte of the block.
     * @see Data
     */
    QENTEM_INLINE const void *Data() const noexcept {
        return data_;
    }

    /**
     * @brief Returns log2(Alignment_T).
     *
     * Converts the allocation alignment into its corresponding bit shift.
     * This allows divisions and multiplications by the alignment size to
     * be performed using bitwise operations.
     *
     * Examples:
     * - Alignment_T = 8   -> returns 3
     * - Alignment_T = 16  -> returns 4
     * - Alignment_T = 64  -> returns 6
     *
     * @return Base-2 logarithm of Alignment_T.
     */
    QENTEM_INLINE static constexpr SizeT32 DefaultAlignmentBit() noexcept {
        return Platform::FindFirstBitConstexpr(Alignment_T);
    }

    /**
     * @brief Returns a reference to the allocation search hint.
     *
     * This index records the bitmap entry from which the next allocation search
     * should begin, reducing repeated scans of fully occupied regions. The
     * owning allocator updates this value as regions are reserved and released.
     *
     * @return Reference to the next bitmap entry index used during searches.
     */
    QENTEM_INLINE SystemLong &GetRefNextIndex() noexcept {
        return next_index_;
    }

    /**
     * @brief Returns the number of bitmap entries used by this block.
     *
     * The returned value represents the size of the allocation tracking
     * table in units of SystemLong entries.
     *
     * @return Number of bitmap entries in the allocation table.
     */
    QENTEM_INLINE SystemLong TableSize() const noexcept {
        return table_size_;
    }

    /**
     * @brief Returns log2(BIT_WIDTH).
     *
     * Converts the number of bits stored in a bitmap entry into the shift
     * value used to translate between bit counts and bitmap table indices.
     *
     * Examples:
     * - BIT_WIDTH = 32 -> returns 5
     * - BIT_WIDTH = 64 -> returns 6
     *
     * @return Shift value corresponding to BIT_WIDTH.
     */
    QENTEM_INLINE static constexpr SizeT32 TableBitShift() noexcept {
        return Platform::FindFirstBitConstexpr(BIT_WIDTH);
    }

    /**
     * @brief Returns the backing-area capacity, excluding the descriptor.
     *
     * The capacity spans from Table() to End(). It includes the bitmap table,
     * alignment padding, and usable allocation area; it is not the number of
     * bytes available for ordinary allocations.
     *
     * @return Number of bytes following the MemoryBlock descriptor.
     *
     * @see UsableSize
     * @see Table
     * @see End
     */
    QENTEM_INLINE SystemLong Capacity() const noexcept {
        return capacity_;
    }

    /**
     * @brief Checks whether the block has no outstanding normal allocations.
     *
     * A block is considered empty when its available-byte count equals its
     * usable allocation size.
     *
     * @return true when all usable allocation space is available; otherwise false.
     */
    QENTEM_INLINE bool IsEmpty() const noexcept {
        return (available_ == usable_size_);
    }

    /**
     * @brief Returns the block's currently available byte count.
     *
     * This accounting value is maintained by ReserverCore as normal regions
     * are reserved and released.
     *
     * @return Number of bytes currently recorded as available.
     *
     * @see UsableSize
     */
    QENTEM_INLINE SystemLong Available() const noexcept {
        return available_;
    }

    /**
     * @brief Returns the size of the aligned allocation interval.
     *
     * This is the byte distance from Data() to the aligned usable-end address.
     * It excludes the MemoryBlock descriptor, the bitmap table, and all
     * alignment padding. The usable-end address is Data() + UsableSize(); it can
     * precede End() when the reservation tail contains alignment padding.
     *
     * @return Number of bytes available to ordinary chunk-based allocations.
     *
     * @see Data
     * @see End
     * @see Capacity
     */
    QENTEM_INLINE SystemLong UsableSize() const noexcept {
        return usable_size_;
    }

    /**
     * @brief Adds a released byte count to the availability accounting.
     *
     * @param size Number of bytes to add. The caller must keep the accounting
     *             within the range expected for the block's allocation mode.
     *
     * @see DecreaseAvailable
     */
    QENTEM_INLINE void IncreaseAvailable(SystemLong size) noexcept {
        available_ += size;
    }

    /**
     * @brief Subtracts a reserved byte count from the availability accounting.
     *
     * @param size Number of bytes to subtract. The caller is responsible for
     *             supplying a size consistent with the block's allocation mode.
     *
     * @see IncreaseAvailable
     */
    QENTEM_INLINE void DecreaseAvailable(SystemLong size) noexcept {
        available_ -= size;
    }

    /**
     * @brief Returns the one-past-end address of the block's backing area.
     *
     * End() is Table() + Capacity() and marks the end of the backing area used
     * when locating pointers owned by this block. The usable allocation interval
     * begins at Data() and contains UsableSize() bytes; if the reservation end is
     * not aligned to Alignment_T, its final alignment padding lies between the
     * usable interval's end and End().
     *
     * @return One-past-end pointer of the block's backing area.
     *
     * @see Table
     * @see Capacity
     * @see Data
     */
    QENTEM_INLINE const void *End() const noexcept {
        return (static_cast<const char *>(Table()) + capacity_);
    }

    /**
     * @brief Initializes the bitmap as entirely free within the usable interval.
     *
     * Every bitmap entry is cleared, then the low-order bits in the final entry
     * that do not correspond to usable chunks are set. The bitmap uses an
     * MSB-first allocation order, so these tail bits prevent the allocator from
     * reserving chunks beyond Data() + UsableSize().
     *
     * This function changes the bitmap only; it does not change Available() or
     * reset the allocation search hint. The caller is responsible for invoking
     * it when a new or fully reclaimed block is prepared for normal allocations.
     *
     * @pre The bitmap table storage must be available and TableSize() must be
     *      nonzero.
     * @post All usable chunks are marked free and every non-usable tail bit is
     *       marked unavailable.
     */
    void ClearTable() noexcept {
        SystemLong      *table         = static_cast<SystemLong *>(Table());
        const SystemLong table_size_m1 = (table_size_ - SystemLong{1});
        {
            SystemLong index = 0;
            while (index < table_size_m1) {
                table[index] = 0;
                ++index;
            }
        }

        // Prevent allocation beyond usable capacity in the last table entry
        table[table_size_m1] = table_mask_;
    }

    /**
     * @brief Marks a contiguous range of bitmap chunks as allocated.
     *
     * Sets @p chunks bits beginning at (@p table_index, @p bit_index). A range
     * may cross one or more bitmap entries. Bits are consumed from the most
     * significant side of each entry, matching the search order used by
     * ReserverCore.
     *
     * This is a low-level bitmap primitive: it does not validate that the range
     * is free or that it lies within the usable interval. The caller must have
     * found and validated the range before invoking it.
     *
     * @param table_index Index of the first bitmap entry.
     * @param bit_index Bit offset within the first entry, where zero identifies
     *                  its most significant bit.
     * @param chunks Number of consecutive allocation chunks to mark.
     *
     * @pre @p table_index must identify an existing bitmap entry.
     * @pre @p bit_index must be less than BIT_WIDTH.
     * @pre @p chunks must be nonzero and the complete range must fit in the
     *      bitmap's usable portion.
     *
     * @see ReleaseRegion
     * @see DecodeBitmapPosition
     */
    void ReserveRegion(SystemLong table_index, SystemLong bit_index, SystemLong chunks) noexcept {
        SystemLong *table = static_cast<SystemLong *>(Table());
        SystemLong  mask  = MAX_SYSTEM_INT_TYPE;

#if defined(QENTEM_DEBUG) && !defined(_WIN32)
        if ((bit_index == BIT_WIDTH) || (chunks == 0)) {
            __builtin_trap();
        }
#endif

        mask <<= ((chunks < BIT_WIDTH) ? (BIT_WIDTH - chunks) : 0);
        mask >>= bit_index;
        table[table_index] |= mask;

        chunks += bit_index;

        while (chunks > BIT_WIDTH) {
            chunks -= BIT_WIDTH;
            mask = MAX_SYSTEM_INT_TYPE;
            mask <<= ((chunks < BIT_WIDTH) ? (BIT_WIDTH - chunks) : 0);
            ++table_index;
            table[table_index] |= mask;
        }

        next_index_ = ((table_index != table_size_) ? table_index : 0);
    }

    /**
     * @brief Marks a previously allocated range of chunks as free.
     *
     * Converts @p ptr, which must point into the usable allocation interval, to
     * bitmap coordinates and clears @p chunks consecutive bits. The operation
     * handles ranges that cross bitmap-entry boundaries and updates the search
     * hint so a subsequent allocation can reconsider the released region.
     *
     * This is a low-level bitmap primitive. The caller must provide the exact
     * start pointer and chunk count of a currently allocated region. Debug builds
     * check for bits that are already clear, helping detect double releases on
     * supported non-Windows debug builds.
     *
     * @param ptr Aligned start address of the region being released.
     * @param chunks Number of consecutive allocation chunks to clear.
     *
     * @pre @p ptr must be within the usable allocation interval and aligned to
     *      Alignment_T.
     * @pre @p chunks must be nonzero and describe a range previously reserved
     *      by ReserveRegion() or the owning allocator.
     *
     * @see ReserveRegion
     * @see DecodeBitmapPosition
     */
    void ReleaseRegion(void *ptr, SystemLong chunks) noexcept {
        SystemLong *table = static_cast<SystemLong *>(Table());
        SystemLong  table_index;
        SystemLong  bit_index;

#if defined(QENTEM_DEBUG) && !defined(_WIN32)
        if (chunks == 0) {
            __builtin_trap();
        }
#endif

        DecodeBitmapPosition(static_cast<SystemLong>(static_cast<char *>(ptr) - static_cast<char *>(Data())),
                             table_index, bit_index);

        SystemLong mask = MAX_SYSTEM_INT_TYPE;
        mask <<= ((chunks < BIT_WIDTH) ? (BIT_WIDTH - chunks) : 0);
        mask >>= bit_index;

#if defined(QENTEM_DEBUG) && !defined(_WIN32)
        if ((table[table_index] & mask) != mask) {
            __builtin_trap(); // Double free
        }

        if (table[table_index] == 0) {
            __builtin_trap(); // Double free
        }
#endif

        table[table_index] &= ~mask;

        chunks += bit_index;

        next_index_ = ((table_index <= next_index_) ? table_index : next_index_);

        while (chunks > BIT_WIDTH) {
            chunks -= BIT_WIDTH;
            mask = MAX_SYSTEM_INT_TYPE;
            mask <<= ((chunks < BIT_WIDTH) ? (BIT_WIDTH - chunks) : 0);
            ++table_index;

#if defined(QENTEM_DEBUG) && !defined(_WIN32)
            if ((table[table_index] & mask) != mask) {
                __builtin_trap(); // Double free
            }

            if (table[table_index] == 0) {
                __builtin_trap(); // Double free
            }
#endif
            table[table_index] &= ~mask;
        }
    }

    /**
     * @brief Converts a byte offset into its bitmap entry and bit offset.
     *
     * Converts a byte offset relative to Data() into its allocation-chunk index,
     * then splits that index into a bitmap entry and a bit offset. Each entry
     * contains BIT_WIDTH bits, and bit zero denotes the entry's most significant
     * bit to match the allocator's MSB-first search order.
     *
     * @param ptr_int Byte offset from Data() to the beginning of a region.
     * @param table_index [out] Index of the bitmap entry containing the region.
     * @param bit_index [out] Bit offset within that entry, where zero identifies
     *                        the most significant bit.
     *
     * @pre @p ptr_int must be a nonnegative byte offset aligned to Alignment_T.
     * @pre The resulting chunk index must be covered by the bitmap table.
     */
    QENTEM_INLINE static void DecodeBitmapPosition(SystemLong ptr_int, SystemLong &table_index, SystemLong &bit_index) {
        // Convert byte offset into allocation unit index.
        bit_index = (ptr_int >> DefaultAlignmentBit());

        // Divide the chunk index by BIT_WIDTH to find the bitmap entry.
        table_index = (bit_index >> TableBitShift());

        // Compute the residual bit position within the selected entry.
        bit_index -= (table_index << TableBitShift());
    }

    /**
     * @brief Returns a reference to the previous block link.
     *
     * ReserverCore uses this intrusive link to maintain its active and exhausted
     * block lists. The reference allows the list manager to update the link in place.
     *
     * @return Reference to the previous block pointer, or nullptr at the list head.
     *
     * @note This reference is intended for the owning ReserverCore to maintain
     *       the intrusive list. Modifying it directly can corrupt that list.
     *
     * @see GetNext
     */
    QENTEM_INLINE MemoryBlock *&GetPrev() noexcept {
        return prev_;
    }

    /**
     * @brief Returns the previous block link for read-only traversal.
     * @return Previous block, or nullptr at the head of the list.
     * @see GetPrev
     */
    QENTEM_INLINE const MemoryBlock *GetPrev() const noexcept {
        return prev_;
    }

    /**
     * @brief Returns a reference to the next block link.
     *
     * ReserverCore uses this intrusive link to maintain its active and exhausted
     * block lists. The reference allows the list manager to update the link in place.
     *
     * @return Reference to the next block pointer, or nullptr at the list tail.
     *
     * @note This reference is intended for the owning ReserverCore to maintain
     *       the intrusive list. Modifying it directly can corrupt that list.
     *
     * @see GetPrev
     */
    QENTEM_INLINE MemoryBlock *&GetNext() noexcept {
        return next_;
    }

    /**
     * @brief Returns the next block link for read-only traversal.
     * @return Next block, or nullptr at the tail of the list.
     * @see GetNext
     */
    QENTEM_INLINE const MemoryBlock *GetNext() const noexcept {
        return next_;
    }

    /**
     * @brief Releases the operating-system reservation containing this block.
     *
     * The MemoryBlock descriptor begins at the reservation address, while Table()
     * points immediately after the descriptor. This function reconstructs the
     * original reservation address and size, returns the complete reservation
     * to SystemMemory, and updates optional memory-record accounting using the
     * saved reservation size.
     *
     * The descriptor and all pointers into the block become invalid as soon as
     * this function returns. Callers traversing an intrusive list must save the
     * next pointer before releasing a block, and must not access the object
     * afterward.
     *
     * @note This function releases the backing storage directly. There is no
     *       separate descriptor-destruction step; all access to the descriptor
     *       becomes invalid when the reservation is released.
     */
    QENTEM_INLINE void Release() {
        if (Table() != nullptr) {
            const SystemLong capacity = (capacity_ + sizeof(MemoryBlock));

            SystemMemory::Release((static_cast<char *>(Table()) - sizeof(MemoryBlock)), capacity);

#ifdef QENTEM_ENABLE_MEMORY_RECORD
            MemoryRecord::ReleasedBlock(capacity);
#endif
        }
    }

  private:
    /// First byte after the descriptor; the bitmap table begins at this address.
    void *table_;
    /// First byte of the aligned usable allocation interval.
    void *data_;

    /// Previous block in the owning ReserverCore list.
    MemoryBlock *prev_;
    /// Next block in the owning ReserverCore list.
    MemoryBlock *next_;

    /// Number of bytes in the aligned usable allocation interval.
    SystemLong usable_size_;
    /// Availability accounting maintained by ReserverCore.
    SystemLong available_;
    /// Bitmap entry index from which the next allocation search should begin.
    SystemLong next_index_;
    /// Number of SystemLong entries in the bitmap table.
    SystemLong table_size_;
    /// Size of the backing area after the descriptor, through End().
    SystemLong capacity_;
    /// Bits set in the final bitmap entry because they are outside usable capacity.
    SystemLong table_mask_;
};

} // namespace Qentem

#endif // QENTEM_MEMORY_BLOCK_HPP
