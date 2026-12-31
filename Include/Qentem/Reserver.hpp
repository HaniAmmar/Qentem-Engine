/**
 * @file Reserver.hpp
 * @brief High-performance memory reservation system with metadata-free typed allocations.
 *
 * This file implements Qentem's low-level allocator, Reserver, a deterministic
 * memory reservation and reuse system designed for high-performance applications
 * that require predictable allocation behavior and minimal overhead.
 *
 * Memory is managed through fixed-size blocks. Each block stores its descriptor,
 * allocation bitfield table, and usable allocation region in one operating-system
 * reservation. The bitfield table is outside user allocations, so user-visible
 * typed Reserve() regions contain no allocator headers or per-region metadata.
 * The libc-compatible adapter functions intentionally store a size header
 * immediately before their user-visible pointers.
 *
 * The Reserver facade owns a thread-local ReserverCore instance by default,
 * allowing each thread to allocate and release memory without contending on a
 * shared arena. ReserverCore can also be instantiated directly when explicit
 * arena ownership is required.
 *
 * Features:
 *  - No per-allocation metadata for typed Reserve() allocations; libc-style
 *    adapters use a size header immediately before the returned pointer.
 *  - Per-block bitfield tracking stored alongside, but outside, user allocations.
 *  - Stable block descriptors embedded in their backing reservations.
 *  - Thread-local arenas through the Reserver facade.
 *  - Fixed block sizing with efficient first-fit region selection.
 *  - Supports `MemoryRecord` for allocation tracking and debugging.
 *
 * @warning A ReserverCore instance is not internally synchronized. Do not
 *          access the same instance concurrently without external synchronization.
 * @note The Reserver facade supplies one thread-local ReserverCore per thread.
 *
 * @note    Behavior is customizable through compile-time macros.
 *
 * @copyright Copyright (c) 2026 Hani Ammar
 * @license MIT
 */

#ifndef QENTEM_RESERVER_HPP
#define QENTEM_RESERVER_HPP

#include "Qentem/MemoryBlock.hpp"
#include "Qentem/MemoryUtils.hpp"

#ifdef QENTEM_ENABLE_MEMORY_RECORD
#include "Qentem/MemoryRecord.hpp"
#endif

namespace Qentem {

/**
 * @brief Core manager for reusable memory reservations.
 *
 * ReserverCore manages a collection of MemoryBlock reservations using intrusive
 * active and exhausted lists. Each MemoryBlock descriptor, its allocation bitmap,
 * and its usable memory share one operating-system reservation. The bitmap is
 * outside typed user allocations, so ordinary Reserve() regions contain no
 * allocator headers or per-allocation metadata. The libc-style adapter methods
 * intentionally add a size header immediately before their returned pointers.
 *
 * The core supports aligned reservation, release, in-place shrinking and
 * expansion, and reuse of released regions. It does not perform internal locking
 * and is intended to be owned by one thread unless the caller provides external
 * synchronization.
 *
 * The Reserver facade below provides the default thread-local ReserverCore
 * instance. Direct ReserverCore instances have the lifetime and thread ownership
 * chosen by their creator.
 *
 * @tparam Alignment_T Minimum allocation alignment and allocation-chunk size,
 *                     in bytes. It must be a power of two, at least
 *                     sizeof(void *), and a multiple of sizeof(void *).
 *                     Defaults to QENTEM_RESERVER_DEFAULT_ALIGNMENT.
 * @tparam BlockSize_T Minimum requested reservation size for a regular managed
 *                     block, including its embedded MemoryBlock descriptor.
 *                     The actual reservation is page-rounded and may be larger
 *                     when a request requires a dedicated block. Defaults to
 *                     QENTEM_RESERVER_BLOCK_SIZE.
 */
template <SizeT32 Alignment_T = QENTEM_RESERVER_DEFAULT_ALIGNMENT, SystemLong BlockSize_T = QENTEM_RESERVER_BLOCK_SIZE>
struct ReserverCore {
    /// Alias for the memory block type managed by this allocator.
    using MemoryBlockT = MemoryBlock<Alignment_T>;

    /// Maximum value representable by SystemLong.
    static constexpr SystemLong MAX_SYSTEM_INT_TYPE = ~SystemLong{0};

    /// Alignment mask used when rounding sizes up to Alignment_T.
    static constexpr SystemLong ALIGNMENT_MASK = static_cast<SystemLong>(Alignment_T - 1U);

    /// Inverse alignment mask used for alignment rounding operations.
    static constexpr SystemLong ALIGNMENT_MASK_INV = ~ALIGNMENT_MASK;

    /// Number of bits in SystemLong (typically 32 or 64).
    static constexpr SizeT32 BIT_WIDTH = (sizeof(SystemLong) * 8U);

    /**
     * @brief Creates an empty allocator core.
     *
     * No memory blocks are reserved until the first allocation request.
     */
    ReserverCore() noexcept = default;

    /**
     * @brief Releases all blocks owned by this allocator core.
     *
     * Calls Reset(), invalidating any outstanding reservations that have not
     * already been released.
     */
    ~ReserverCore() noexcept {
        Reset();
    }

    ReserverCore(ReserverCore &&)                 = delete;
    ReserverCore(const ReserverCore &)            = delete;
    ReserverCore &operator=(const ReserverCore &) = delete;

    /**
     * @brief Takes ownership of another core's block lists.
     *
     * Transfers the active and exhausted list heads and tails from @p src.
     * The source is left empty. Existing destination lists are overwritten;
     * therefore the destination must be empty before this operation.
     *
     * This operation supports transferring a bootstrap core into the
     * thread-local core once thread-local storage is ready.
     *
     * @param src Source core whose block lists are transferred.
     * @return Reference to this core.
     *
     * @pre The destination must not own any blocks.
     */
    ReserverCore &operator=(ReserverCore &&src) noexcept {
        if (this != &src) {
            // Allows the bootstrap ReserverCore from _start() to be transferred
            // into the thread-local instance after TLS is ready.

            active_first_ = src.active_first_;
            active_last_  = src.active_last_;

            exhausted_first_ = src.exhausted_first_;
            exhausted_last_  = src.exhausted_last_;

            src.active_first_ = nullptr;
            src.active_last_  = nullptr;

            src.exhausted_first_ = nullptr;
            src.exhausted_last_  = nullptr;
        }

        return *this;
    }

    /**
     * @brief Moves all blocks from another core into this core.
     *
     * Transfers each source block into the corresponding destination list,
     * preserving the existing destination lists. The source is left empty.
     * Unlike move assignment, this operation can merge two non-empty cores.
     *
     * This operation supports merging a bootstrap core into the thread-local
     * core once thread-local storage is ready.
     *
     * @param src Source core whose active and exhausted blocks are transferred.
     *
     * @pre @p src must be a different object from this core.
     */
    void operator+=(ReserverCore &&src) noexcept {
        // Allows the bootstrap ReserverCore from _start() to be transferred
        // into the thread-local instance after TLS is ready.

        MemoryBlockT *block = src.active_first_;

        while (block != nullptr) {
            MemoryBlockT *next = block->GetNext();

            block->GetPrev() = nullptr;
            block->GetNext() = nullptr;

            insertIntoList(block, active_first_, active_last_);

            block = next;
        }

        block = src.exhausted_first_;

        while (block != nullptr) {
            MemoryBlockT *next = block->GetNext();

            block->GetPrev() = nullptr;
            block->GetNext() = nullptr;

            insertIntoList(block, exhausted_first_, exhausted_last_);

            block = next;
        }

        src.active_first_ = nullptr;
        src.active_last_  = nullptr;

        src.exhausted_first_ = nullptr;
        src.exhausted_last_  = nullptr;
    }

    /// The minimum alignment must be large enough and divisible by pointer alignment.
    static_assert(Alignment_T >= sizeof(void *), "Alignment_T must be at least the size of a pointer.");
    static_assert((Alignment_T & (sizeof(void *) - 1U)) == 0, "Alignment_T must be a multiple of sizeof(void *).");

    /**
     * @brief Rounds an allocation size up to the allocator's default alignment.
     *
     * Converts an object count into a total byte size and rounds the result
     * up to the nearest allocator alignment boundary. This ensures that all
     * reserved regions satisfy the allocator's minimum alignment requirements.
     *
     * @tparam Type_T Type being allocated.
     * @param count Number of objects to allocate.
     *
     * @return Total allocation size in bytes, rounded up to the allocator's
     *         default alignment.
     *
     * @pre Multiplying @p count by sizeof(Type_T) and adding the alignment
     *      padding must not overflow SystemLong.
     */
    template <typename Type_T>
    QENTEM_INLINE static SystemLong RoundUpBytes(SystemLong count) noexcept {
        count *= sizeof(Type_T);
        count += ALIGNMENT_MASK;
        count &= ALIGNMENT_MASK_INV;

        return count;
    }

    /**
     * @brief Reserves memory for one or more objects of the specified type.
     *
     * Computes the total allocation size for `count` objects of `Type_T`,
     * rounds the result up to the allocator's default alignment boundary,
     * and reserves a suitably aligned memory region.
     *
     * The returned memory is aligned according to `CustomAlignment_T`,
     * making it suitable for constructing objects with placement-new.
     * No objects are constructed by this function.
     *
     * The effective alignment is never less than the allocator's minimum
     * alignment (`Alignment_T`).
     *
     * @tparam Type_T Type of object to reserve memory for.
     * @tparam CustomAlignment_T Desired alignment in bytes. Defaults to
     *         `alignof(Type_T)`.
     *
     * @param count Nonzero number of `Type_T` objects to reserve space for.
     *
     * @return Pointer to an aligned memory region capable of storing
     *         `count` objects of type `Type_T`.
     *
     * @pre @p count must be nonzero, and multiplying it by sizeof(Type_T) and
     *      adding alignment padding must not overflow SystemLong.
     * @pre CustomAlignment_T must be a power of two, and the effective
     *      alignment max(CustomAlignment_T, Alignment_T) must be at least
     *      alignof(Type_T).
     *
     * @see Release
     * @see reserveRound
     */
    template <typename Type_T, SizeT32 CustomAlignment_T = alignof(Type_T)>
    QENTEM_NOINLINE Type_T *Reserve(SystemLong count) noexcept {
        static_assert((CustomAlignment_T > 0) && ((CustomAlignment_T & (CustomAlignment_T - 1)) == 0),
                      "alignment must be power-of-two");
        return static_cast<Type_T *>(reserveRound<Type_T, CustomAlignment_T>(count));
    }

    /**
     * @brief Releases a previously reserved memory region.
     *
     * Converts the original object count into the aligned byte size used during
     * reservation and returns the region to the allocator for reuse.
     *
     * The supplied `count` must match the number of objects originally passed to
     * `Reserve()`. The allocator uses this value to reconstruct the reservation's
     * aligned byte size before releasing the region.
     *
     * A null pointer is ignored. The pointed-to objects are not destroyed;
     * object lifetime management remains the caller's responsibility.
     *
     * @tparam Type_T Type originally used when reserving the memory region.
     * @param ptr Pointer to the memory region to release.
     * @param count Number of `Type_T` objects originally requested.
     *
     * @see Reserve
     * @see RoundUpBytes
     */
    template <typename Type_T>
    QENTEM_NOINLINE void Release(Type_T *ptr, SystemLong count) noexcept {
        if (ptr != nullptr) {
            release(ptr, RoundUpBytes<Type_T>(count));
        }
    }

    /**
     * @brief Shrinks a previously reserved memory region.
     *
     * Reduces the size of an existing reservation by releasing the unused tail
     * portion back to the allocator. Both the original and target object counts
     * are converted to aligned byte sizes using `RoundUpBytes<Type_T>()` before
     * the shrink operation is performed.
     *
     * If `to_count` is smaller than `from_count`, the region spanning from the new
     * end of the allocation to the original end is returned to the allocator for
     * future reuse. The leading portion of the reservation remains unchanged.
     *
     * Typical use cases include:
     * - Containers that over-allocate capacity and later reclaim unused space.
     * - Buffers that shrink after parsing, serialization, or compaction.
     * - Dynamic data structures that reduce memory usage after growth.
     *
     * @tparam Type_T Type originally used when reserving the memory region.
     * @param ptr Pointer to the reserved memory region.
     * @param from_count Original nonzero number of `Type_T` objects reserved.
     * @param to_count New number of `Type_T` objects to retain; zero releases
     *                 the complete reservation.
     *
     * @return `true` if the reservation was successfully shrunk; `false` if
     *         @p ptr is null, the aligned target size is not smaller, or the
     *         pointer is not owned by this core.
     *
     * @note Both counts are internally converted to aligned byte sizes before
     *       the shrink operation is performed. If @p to_count is zero, the
     *       original region is completely released and @p ptr must no longer
     *       be used.
     *
     * @see shrink
     * @see RoundUpBytes
     */
    template <typename Type_T>
    QENTEM_NOINLINE bool Shrink(Type_T *ptr, SystemLong from_count, SystemLong to_count) noexcept {
        const SystemLong from_size = RoundUpBytes<Type_T>(from_count);
        const SystemLong to_size   = RoundUpBytes<Type_T>(to_count);

        if ((from_size > to_size) && (ptr != nullptr)) {
            return shrink(ptr, from_size, to_size);
        }

        return false;
    }

    /**
     * @brief Attempts to expand a previously reserved region in-place.
     *
     * Increases the size of an existing reservation from `from_count` to
     * `to_count` without relocating the allocation. Both counts are converted
     * to aligned byte sizes using `RoundUpBytes<Type_T>()` before the
     * expansion is attempted.
     *
     * Expansion succeeds only if sufficient free space exists immediately
     * after the current reservation. The allocation remains at the same
     * address and no data is moved.
     *
     * If `to_count` is less than or equal to `from_count`, no expansion is
     * required and the function returns `true`.
     *
     * @tparam Type_T Type originally used when reserving the memory region.
     * @param ptr Pointer to the existing reservation.
     * @param from_count Current number of `Type_T` objects reserved.
     * @param to_count Desired number of `Type_T` objects.
     *
     * @return `true` if the pointer is non-null and the aligned target size is
     *         no larger than the current size or was successfully expanded;
     *         otherwise `false`.
     *
     * @see tryExpand
     * @see RoundUpBytes
     */
    template <typename Type_T>
    QENTEM_NOINLINE bool TryExpand(Type_T *ptr, SystemLong from_count, SystemLong to_count) noexcept {
        if (ptr != nullptr) {
            const SystemLong from_size = RoundUpBytes<Type_T>(from_count);
            const SystemLong to_size   = RoundUpBytes<Type_T>(to_count);

            return (from_size >= to_size) || (tryExpand(ptr, from_size, to_size) == to_size);
        }

        return false;
    }

    /**
     * @brief Resets the allocator to its initial state.
     *
     * Releases all managed memory blocks and clears both the active and
     * exhausted block lists. Each block's next pointer is saved before its
     * reservation is released because the descriptor itself resides inside
     * that reservation. After this operation, the allocator contains no
     * managed blocks and behaves as if it were newly initialized.
     *
     * If memory tracking is enabled, the released memory is reported through
     * the configured MemoryRecord hooks.
     *
     * @note All outstanding reservations become invalid after this call.
     */
    QENTEM_INLINE void Reset() noexcept {
        // Drop all managed memory blocks and reset both linked lists.
        MemoryBlockT *block = active_first_;

        while (block != nullptr) {
            MemoryBlockT *next = block->GetNext();
            block->Release();
            block = next;
        }

        block = exhausted_first_;

        while (block != nullptr) {
            MemoryBlockT *next = block->GetNext();
            block->Release();
            block = next;
        }

        active_first_ = nullptr;
        active_last_  = nullptr;

        exhausted_first_ = nullptr;
        exhausted_last_  = nullptr;
    }

    /**
     * @brief Determines whether all managed blocks are available for reuse.
     *
     * The core is considered empty when the exhausted list is empty and every
     * active block reports its full usable allocation size as available. A
     * dedicated whole-block allocation remains in the exhausted list and makes
     * this function return false until that block is reclaimed.
     *
     * @return `true` if all managed memory is currently free;
     *         otherwise `false`.
     */
    QENTEM_INLINE bool IsEmpty() const noexcept {
        if (exhausted_first_ == nullptr) {
            MemoryBlockT *block = active_first_;

            // Scan all active blocks. Any reserved region means the allocator is not empty.
            while (block != nullptr) {
                MemoryBlockT *next = block->GetNext();

                if (!(block->IsEmpty())) {
                    return false;
                }

                block = next;
            }

            return true;
        }

        return false;
    }

    /**
     * @brief Returns the total number of managed memory blocks.
     *
     * Counts both active blocks and exhausted blocks currently owned by
     * the allocator, regardless of whether they are participating in
     * allocation requests.
     *
     * This function is primarily intended for diagnostics, testing,
     * and allocator state inspection.
     *
     * @return Total number of managed memory blocks.
     */
    QENTEM_INLINE SizeT TotalBlocks() const noexcept {
        MemoryBlockT *block = active_first_;

        SizeT count = 0;

        while (block != nullptr) {
            MemoryBlockT *next = block->GetNext();
            ++count;
            block = next;
        }

        block = exhausted_first_;

        while (block != nullptr) {
            MemoryBlockT *next = block->GetNext();
            ++count;
            block = next;
        }

        return count;
    }

    /**
     * @brief Returns the first active memory block.
     *
     * Provides read-only access to the first block in the active block list.
     * The remaining active blocks can be traversed through each block's next
     * pointer.
     *
     * @return Pointer to the first active memory block, or `nullptr` if no
     *         active blocks exist.
     */
    QENTEM_INLINE const MemoryBlockT *GetActiveBlocks() const noexcept {
        return active_first_;
    }

    /**
     * @brief Returns the first exhausted memory block.
     *
     * Provides read-only access to the first block in the exhausted block list.
     * The remaining exhausted blocks can be traversed through each block's next
     * pointer.
     *
     * @return Pointer to the first exhausted memory block, or `nullptr` if no
     *         exhausted blocks exist.
     */
    QENTEM_INLINE const MemoryBlockT *GetExhaustedBlocks() const noexcept {
        return exhausted_first_;
    }

    /**
     * @brief Allocates a libc-style memory block (malloc).
     *
     * Reserves a memory region large enough to store both the requested
     * allocation size and an internal size header. The header is stored
     * immediately before the returned pointer and is later used by
     * `LibcResize()` and `LibcRelease()`.
     *
     * The returned memory is uninitialized.
     *
     * @param size Number of user-visible bytes to allocate. Adding the internal
     *             size header and rounding the result must not overflow SystemLong.
     *
     * @return Pointer to the allocated memory region.
     *
     * @note An internal size header of type `SystemLong` is stored directly
     *       before the returned pointer.
     *
     * @see LibcResize
     * @see LibcRelease
     */
    QENTEM_NOINLINE void *LibcReserve(SystemLong size) noexcept {
        SystemLong  r_size = RoundUpBytes<char>(size + sizeof(SystemLong));
        void       *ptr    = reserveNoRound<Alignment_T>(r_size);
        SystemLong *l_ptr  = static_cast<SystemLong *>(ptr);

        *l_ptr = r_size;
        ++l_ptr;

        return l_ptr;
    }

    /**
     * @brief Allocates and zero-initializes a libc-style memory block (calloc).
     *
     * Reserves a memory region large enough to store both the requested
     * allocation and an internal size header. The usable portion of the
     * allocation is then initialized to zero.
     *
     * The header is stored immediately before the returned pointer and is
     * later used by `LibcResize()` and `LibcRelease()`.
     *
     * @param count Number of elements to allocate.
     * @param item_size Size of each element in bytes. The product and header
     *                  addition must not overflow SystemLong.
     *
     * @return Pointer to the allocated and zero-initialized memory region.
     *
     * @note An internal size header of type `SystemLong` is stored directly
     *       before the returned pointer.
     *
     * @see LibcReserve
     * @see LibcResize
     * @see LibcRelease
     */
    QENTEM_NOINLINE void *LibcReserveClear(SystemLong count, SystemLong item_size) noexcept {
        SystemLong  r_size = RoundUpBytes<char>((count * item_size) + sizeof(SystemLong));
        void       *ptr    = reserveNoRound<Alignment_T>(r_size);
        SystemLong *l_ptr  = static_cast<SystemLong *>(ptr);

        *l_ptr = r_size;
        ++l_ptr;

        r_size -= sizeof(SystemLong);

        if (r_size != 0) {
            MemoryUtils::SetToZero(l_ptr, (r_size / sizeof(SystemLong)));
        }

        return l_ptr;
    }

    /**
     * @brief Releases a libc-style memory block (free).
     *
     * Returns a memory region previously allocated by `LibcReserve()`,
     * `LibcReserveClear()`, or successfully managed through `LibcResize()`.
     *
     * The allocation size is obtained from the internal size header stored
     * immediately before the user-visible memory region.
     *
     * A null pointer is ignored.
     *
     * @param ptr Pointer to the memory region to release.
     *
     * @see LibcReserve
     * @see LibcReserveClear
     * @see LibcResize
     */
    QENTEM_NOINLINE void LibcRelease(void *ptr) noexcept {
        if (ptr != nullptr) {
            SystemLong *l_ptr = static_cast<SystemLong *>(ptr);

            --l_ptr;

            release(l_ptr, *l_ptr);
        }
    }

    /**
     * @brief Resizes a libc-style memory block (realloc).
     *
     * Attempts to adjust the size of a previously allocated memory region.
     * If the allocation can be expanded or shrunk in place, the original
     * pointer is preserved. Otherwise, a new region is allocated, the
     * existing data is copied, and the old region is released.
     *
     * The original allocation size is obtained from the internal size header
     * stored immediately before the user-visible memory region.
     *
     * If `ptr` is nullptr, this function behaves like `LibcReserve()`. If
     * `size` is zero for a non-null pointer, the allocation is released and
     * nullptr is returned.
     *
     * @param ptr Pointer previously returned by `LibcReserve()` or
     *            `LibcReserveClear()`.
     * @param size Desired user-visible size in bytes. Header addition and
     *             alignment rounding must not overflow SystemLong.
     *
     * @return Pointer to the resized memory region. For a non-null @p ptr and
     *         zero @p size, nullptr is returned after releasing the allocation.
     *
     * @see LibcReserve
     * @see LibcReserveClear
     * @see LibcRelease
     */
    QENTEM_NOINLINE void *LibcResize(void *ptr, SystemLong size) noexcept {
        if (ptr != nullptr) {
            SystemLong *l_ptr = static_cast<SystemLong *>(ptr);
            --l_ptr;
            const SystemLong old_size = *l_ptr;

            if (size != 0) {
                SystemLong new_size = (size + sizeof(SystemLong));

                if (new_size > old_size) {
                    if (TryExpand(reinterpret_cast<char *>(l_ptr), old_size, new_size)) {
                        return ptr;
                    }

                    char *new_ptr = static_cast<char *>(LibcReserve(size));
                    MemoryUtils::CopyTo(new_ptr, ptr, (old_size - sizeof(SystemLong)));
                    release(l_ptr, old_size);

                    return new_ptr;
                }

                if (new_size < old_size) {
                    Shrink(reinterpret_cast<char *>(l_ptr), old_size, new_size);
                }

                return ptr;
            }

            release(l_ptr, old_size);

            return nullptr;
        }

        return LibcReserve(size);
    }

  private:
    /**
     * @brief Reserves a memory region from the allocator's managed block pool.
     *
     * Reserves `size` bytes of memory aligned to `CustomAlignment_T`.
     * The supplied size must already be rounded to the allocator's
     * alignment boundary.
     *
     * Allocation proceeds in two phases:
     *   1. Search existing active blocks using a first-fit strategy.
     *   2. If no suitable region is found, allocate a new memory block
     *      and satisfy the request from that block.
     *
     * Blocks that become fully consumed are moved to the exhausted block
     * list and excluded from the primary allocation path.
     *
     * Large allocations that consume the block's backing area are placed
     * directly into the exhausted block list. Such a dedicated allocation is
     * returned from MemoryBlock::Table(), before Data(), because the block's
     * bitmap is not needed while the block is dedicated to that allocation.
     *
     * @tparam CustomAlignment_T Required power-of-two alignment in bytes. The
     *                           value must not be less than Alignment_T.
     * @param size Nonzero allocation size in bytes. The value must already be
     *             rounded to the allocator's alignment boundary.
     *
     * @return Pointer to the reserved memory region. Dedicated whole-block
     *         allocations may begin at MemoryBlock::Table().
     *
     * @note Callers are responsible for rounding sizes before invoking
     *       this function. Use `RoundUpBytes<T>()` when appropriate.
     *
     * @pre @p size must be nonzero and divisible by Alignment_T.
     * @pre CustomAlignment_T must be a power of two and at least Alignment_T.
     */
    template <SizeT32 CustomAlignment_T = Alignment_T>
    void *reserve(SystemLong size) noexcept {
#ifdef QENTEM_ENABLE_MEMORY_RECORD
        MemoryRecord::Reserved(size);
#endif

        ///////////////////////////////////////////////////////////
        // Phase 1: Search existing active blocks.

        const SystemLong chunks = (size >> MemoryBlockT::DefaultAlignmentBit());

        MemoryBlockT *block = active_first_;

        while (block != nullptr) {
            if (block->Available() >= size) {
                void *ptr = reserveFirstFit<CustomAlignment_T>(block, chunks);

                if (ptr != nullptr) {
                    block->DecreaseAvailable(size);

                    if (block->Available() == 0) {
                        // Move fully consumed blocks to the exhausted list.
                        moveToExhaustedBlock(block);
                    } else if (block != active_first_) {
                        // Prefer the most recently successful active block to improve allocation locality.
                        dropFromList(block, active_first_, active_last_);
                        insertIntoListTop(block, active_first_);
                    }

                    return ptr;
                }
            }

            block = block->GetNext();
        }

        ///////////////////////////////////////////////////////////
        // Phase 2: No existing block could satisfy the request.
        const SystemLong adjusted_size =
            (size + sizeof(MemoryBlockT) + ((CustomAlignment_T == Alignment_T) ? 0 : CustomAlignment_T));

        // Allocate a new block large enough for the request.
        MemoryBlockT *new_block = MemoryBlockT::New((adjusted_size <= BlockSize_T) ? BlockSize_T : adjusted_size);

#if defined(QENTEM_DEBUG) && !defined(_WIN32)
        if (new_block == nullptr) {
            __builtin_trap();
        }
#endif

        new_block->DecreaseAvailable(size);

        // The new block has remaining capacity after this allocation.
        if (adjusted_size < new_block->UsableSize()) {
            // Initialize region tracking for the newly inserted block.
            new_block->ClearTable();

            void *ptr = reserveFirstFit<CustomAlignment_T>(new_block, chunks);

            if ((active_first_ == nullptr) || (active_first_->UsableSize() > new_block->UsableSize())) {
                insertIntoList(new_block, active_first_, active_last_);
            } else {
                // Keep the largest active block at the front to improve search efficiency.
                insertIntoListTop(new_block, active_first_);
            }

            return ptr;
        }

        // The request consumes the entire block; place it directly
        // in the exhausted list and return its base address.
        insertIntoList(new_block, exhausted_first_, exhausted_last_);

        return new_block->Table();
    }

    /**
     * @brief Reserves a memory region without size rounding.
     *
     * Uses the greater of `CustomAlignment_T` and the allocator's minimum
     * alignment (`Alignment_T`) to ensure the returned region satisfies
     * the allocator's alignment requirements.
     *
     * @tparam CustomAlignment_T Requested power-of-two alignment in bytes.
     * @param size Nonzero allocation size in bytes, already rounded to
     *             Alignment_T.
     *
     * @return Pointer to the reserved memory region.
     *
     * @pre CustomAlignment_T must be a nonzero power of two.
     * @pre @p size must be nonzero and divisible by Alignment_T.
     */
    template <SizeT32 CustomAlignment_T>
    QENTEM_NOINLINE void *reserveNoRound(SystemLong size) noexcept {
        if constexpr (CustomAlignment_T >= Alignment_T) {
            return reserve<CustomAlignment_T>(size);
        } else {
            return reserve<Alignment_T>(size);
        }
    }

    /**
     * @brief Reserves a memory region after rounding its size.
     *
     * Converts an object count into an aligned byte size using
     * `RoundUpBytes<Type_T>()`, then reserves the resulting memory region
     * using the specified alignment.
     *
     * The effective alignment is the greater of `CustomAlignment_T`
     * and the allocator's minimum alignment (`Alignment_T`).
     *
     * @tparam Type_T Type being allocated.
     * @tparam CustomAlignment_T Requested alignment in bytes.
     * @param count Nonzero number of objects to allocate.
     *
     * @return Pointer to the reserved memory region.
     *
     * @pre @p count must be nonzero.
     * @pre Multiplying @p count by sizeof(Type_T) and adding alignment padding
     *      must not overflow SystemLong.
     */
    template <typename Type_T, SizeT32 CustomAlignment_T>
    QENTEM_NOINLINE void *reserveRound(SystemLong count) noexcept {
        return reserveNoRound<CustomAlignment_T>(RoundUpBytes<Type_T>(count));
    }

    /**
     * @brief Releases a previously reserved memory region.
     *
     * Returns a memory region to the allocator and updates the owning block's
     * availability information. The allocator first locates the block that owns
     * the supplied pointer, then performs the appropriate reclamation strategy.
     *
     * Active blocks:
     * - The released region is marked free.
     * - Availability is increased.
     * - Fully empty blocks may be released when other active blocks remain.
     *
     * Exhausted blocks:
     * - A normal region within the usable interval beginning at Data() may
     *   restore usable space and move the block back to the active list.
     * - A dedicated whole-block allocation begins at Table(), before Data();
     *   its bitmap is not used while it remains exhausted.
     * - Dedicated or surplus blocks may be released entirely. When it is the
     *   last block, a standard block can instead be cleared and reused.
     *
     * @param ptr Pointer to the memory region being released.
     * @param size Size of the region in bytes.
     *
     * @return `true` if the region was successfully released; `false` if no
     *         managed block owns the pointer (on builds that return rather than
     *         trap for an unknown pointer).
     *
     * @warning The pointer must be the start of a live reservation returned by
     *          this core, and @p size must match its aligned reserved size.
     *          Releasing an unknown pointer or releasing the same region twice
     *          is invalid. Debug builds trap on unknown ownership and bitmap
     *          double-release conditions on supported platforms.
     */
    bool release(void *ptr, SystemLong size) noexcept {
        // Phase 1: Search active blocks.

        MemoryBlockT *block = active_first_;

        while (block != nullptr) {
            // Regular allocation from the block's usable region.
            if ((ptr >= block->Table()) && (ptr < block->End())) {
#ifdef QENTEM_ENABLE_MEMORY_RECORD
                MemoryRecord::Released(size);
#endif
                block->IncreaseAvailable(size);
                block->ReleaseRegion(ptr, (size >> block->DefaultAlignmentBit()));

                // Release fully empty blocks while preserving at least one active block.
                if (block->IsEmpty()) {
                    block->GetRefNextIndex() = 0;

                    if (active_first_ != active_last_) {
                        releaseActiveBlock(block);
                    }
                }

                return true;
            }

            block = block->GetNext();
        }

        // Phase 2: Search exhausted blocks.

        block = exhausted_first_;

        while (block != nullptr) {
            // Whole-block allocation returned from Table().
            if ((ptr >= block->Table()) && (ptr < block->End())) {
#ifdef QENTEM_ENABLE_MEMORY_RECORD
                MemoryRecord::Released(size);
#endif
                if ((ptr >= block->Data()) && (size < block->UsableSize())) {
                    // Restore available space and return the block to the active list.
                    block->IncreaseAvailable(size);
                    block->ReleaseRegion(ptr, (size >> block->DefaultAlignmentBit()));
                    moveToActiveBlock(block);
                    //  else if ((block->Capacity() != BlockSize_T) || (active_first_ != nullptr)) {
                } else if (active_first_ != nullptr) {
                    // Release oversized blocks or extra standard blocks.
                    releaseExhaustedBlock(block);
                } else {
                    // Reuse the last remaining standard-sized block.
                    block->ClearTable();
                    block->IncreaseAvailable(size);
                    moveToActiveBlock(block);
                }

                return true;
            }

            block = block->GetNext();
        }

#if defined(QENTEM_DEBUG) && !defined(_WIN32)
        __builtin_trap(); // Pointer released from a different thread than the allocating thread.
#else
        // Unknown origin - pointer does not belong to any known region.
        return false;
#endif
    }

    /**
     * @brief Shrinks an existing allocation in-place.
     *
     * Reduces an allocation from `from_size` bytes to `to_size` bytes by
     * reclaiming the unused tail region. The allocation address remains
     * unchanged and the leading `to_size` bytes remain valid.
     *
     * The allocator locates the block that owns the allocation and returns
     * the released portion to that block's available space.
     *
     * For allocations originating from a block's normal allocation region,
     * the released tail is also returned to the block's region tracking
     * table and the block may be returned to the active block list.
     *
     * Whole-block allocations are handled separately since they do not
     * participate in normal region tracking.
     *
     * @param ptr Pointer to the allocation being shrunk.
     * @param from_size Current allocation size in bytes.
     * @param to_size Desired allocation size in bytes.
     *
     * @return `true` if the allocation was successfully shrunk; `false` if
     *         the pointer is not owned by this core or the region cannot be
     *         identified.
     *
     * @pre @p ptr must be non-null and identify a live allocation owned by this
     *      core.
     * @pre @p from_size must be greater than @p to_size, and both sizes must be
     *      multiples of Alignment_T.
     */
    bool shrink(void *ptr, SystemLong from_size, SystemLong to_size) noexcept {
        char            *ptr_tail = (static_cast<char *>(ptr) + to_size);
        const SystemLong diff     = (from_size - to_size);

        // Phase 1: Search active blocks.

        MemoryBlockT *block = active_first_;

        while (block != nullptr) {
            // Allocation from the block's normal allocation region.
            if ((ptr >= block->Data()) && (ptr < block->End())) {
#ifdef QENTEM_ENABLE_MEMORY_RECORD
                MemoryRecord::Shrink(diff);
#endif

                block->IncreaseAvailable(diff);
                block->ReleaseRegion(ptr_tail, (diff >> block->DefaultAlignmentBit()));

                return true;
            }

            block = block->GetNext();
        }

        // Phase 2: Search exhausted blocks.

        block = exhausted_first_;

        while (block != nullptr) {
            // Allocation belongs to this exhausted block->
            if ((ptr >= block->Table()) && (ptr < block->End())) {
#ifdef QENTEM_ENABLE_MEMORY_RECORD
                MemoryRecord::Shrink(diff);
#endif

                block->IncreaseAvailable(diff);

                if (ptr >= block->Data()) {
                    // Normal allocation tracked by the block's region table.
                    block->ReleaseRegion(ptr_tail, (diff >> block->DefaultAlignmentBit()));
                    moveToActiveBlock(block);
                }

                // Whole-block allocations do not use the region tracking table.
                // Physically shrinking the underlying block would require rebuilding
                // allocator metadata and may involve platform-specific memory management
                // constraints, so only the available-byte count is updated.

                return true;
            }

            block = block->GetNext();
        }

        // Unknown origin - pointer does not belong to any known region.
        return false;
    }

    /**
     * @brief Attempts to expand an allocation in-place.
     *
     * Tries to increase an existing allocation from `from_size` bytes to
     * `to_size` bytes without relocating the allocation. The allocator
     * locates the active block that owns the allocation and checks whether
     * the region immediately following the allocation is available.
     *
     * If sufficient contiguous space exists, the additional region is
     * reserved and the block's available space is updated accordingly.
     *
     * If expansion is not possible, the allocation remains unchanged. Only
     * ordinary allocations in active blocks can be expanded; dedicated
     * whole-block allocations are not expanded by this helper.
     *
     * @param ptr Pointer to the beginning of an existing allocation.
     * @param from_size Current allocation size in bytes.
     * @param to_size Desired allocation size in bytes.
     *
     * @return `to_size` if the allocation was successfully expanded,
     *         `from_size` if expansion was not possible, or `0` if the pointer
     *         does not belong to an active block.
     *
     * @pre @p ptr must identify a live allocation in an active block.
     * @pre @p to_size must be greater than @p from_size, and both sizes must be
     *      multiples of Alignment_T.
     */
    SystemLong tryExpand(void *ptr, SystemLong from_size, SystemLong to_size) noexcept {
        const SystemLong diff = (to_size - from_size);

        MemoryBlockT *block = active_first_;

        while (block != nullptr) {
            if ((ptr >= block->Data()) && (ptr < block->End())) {
                // Attempt to reserve the region immediately following the allocation.
                if (reserveAt(block, (static_cast<char *>(ptr) + from_size),
                              (diff >> MemoryBlockT::DefaultAlignmentBit()))) {
#ifdef QENTEM_ENABLE_MEMORY_RECORD
                    MemoryRecord::Expand(diff);
#endif
                    block->DecreaseAvailable(diff);

                    return to_size;
                }

                return from_size;
            }

            block = block->GetNext();
        }

        // Unknown origin - pointer does not belong to any known region.
        return 0;
    }

    /**
     * @brief Finds and reserves the first suitable free region.
     *
     * Implements the allocator's bitmap search strategy, beginning at the
     * block's saved search hint. It finds a contiguous free run, applies any
     * additional alignment required by CustomAlignment_T, and marks the chosen
     * chunks as reserved. The requested chunk count is expressed in the block's
     * Alignment_T-sized allocation units.
     *
     * @tparam CustomAlignment_T Requested alignment in bytes. The effective
     *                           alignment is max(CustomAlignment_T, Alignment_T);
     *                           the requested value must be a power of two.
     * @param block Memory block to search; its bitmap must have been initialized.
     * @param chunks Number of allocation units requested.
     *
     * @return Pointer to the reserved region, or nullptr if no suitable
     *         contiguous run exists in the searched bitmap range.
     *
     * @pre @p block must be non-null and have an initialized bitmap.
     * @pre @p chunks must be nonzero.
     */
    template <SizeT32 CustomAlignment_T>
    void *reserveFirstFit(MemoryBlockT *block, const SystemLong chunks) noexcept {
        constexpr SystemLong alignment_mask     = static_cast<SystemLong>(CustomAlignment_T - 1U);
        constexpr SystemLong alignment_mask_inv = ~alignment_mask;
        constexpr SizeT32    bit_width_mask_m1  = (BIT_WIDTH - 1U);

        const SystemLong *table       = static_cast<const SystemLong *>(block->Table());
        const SystemLong  table_size  = block->TableSize();
        SystemLong        table_index = block->GetRefNextIndex();
        SystemLong        start_index = block->GetRefNextIndex();
        SystemLong        start_bit   = 0;
        SystemLong        region_size = 0;

        while (table_index < table_size) {
            if (table[table_index] == MAX_SYSTEM_INT_TYPE) {
                do {
                    ++table_index;
                } while ((table_index < table_size) && (table[table_index] == MAX_SYSTEM_INT_TYPE));

                if (table_index == table_size) {
                    return nullptr;
                }

                region_size              = 0;
                start_bit                = 0;
                start_index              = table_index;
                block->GetRefNextIndex() = table_index;
            }

            SystemLong shifted = 0;
            SystemLong current = table[table_index];

            while (current != 0) {
                SizeT32 available = (bit_width_mask_m1 - Platform::FindLastBit(current));
                region_size += available;

                if (region_size >= chunks) {
                    const SystemLong bit_index = (start_bit + (start_index << MemoryBlockT::TableBitShift()));

                    if constexpr (CustomAlignment_T <= Alignment_T) {
                        start_index += (start_bit >> MemoryBlockT::TableBitShift());
                        start_bit &= bit_width_mask_m1;
                        block->ReserveRegion(start_index, start_bit, chunks);

                        return (static_cast<char *>(block->Data()) +
                                (bit_index << MemoryBlockT::DefaultAlignmentBit()));
                    } else {
                        const SystemLong ptr        = (reinterpret_cast<SystemLong>(block->Data()) +
                                                       (bit_index << MemoryBlockT::DefaultAlignmentBit()));
                        const SystemLong diff       = (((ptr + alignment_mask) & alignment_mask_inv) - ptr);
                        const SystemLong index_diff = (diff >> MemoryBlockT::DefaultAlignmentBit());

                        if (region_size >= index_diff) {
                            region_size -= index_diff;

                            if (region_size >= chunks) {
                                SystemLong       reserve_bit_index = (bit_index + index_diff);
                                const SystemLong reserve_table_index =
                                    (reserve_bit_index >> MemoryBlockT::TableBitShift());

                                reserve_bit_index -= (reserve_table_index << MemoryBlockT::TableBitShift());

                                block->ReserveRegion(reserve_table_index, reserve_bit_index, chunks);
                                return reinterpret_cast<void *>(ptr + diff);
                            }

                            start_bit += index_diff;
                            start_index += (start_bit >> MemoryBlockT::TableBitShift());
                            start_bit &= bit_width_mask_m1;
                        }
                    }
                }

                current <<= available;
                shifted += available;
                current   = ~current;
                available = (bit_width_mask_m1 - Platform::FindLastBit(current));
                current   = ~current;
                shifted += available;
                current <<= available;

                region_size = 0;
                start_bit   = shifted;
                start_index = table_index;
            }

            region_size += (BIT_WIDTH - shifted);

            if (region_size >= chunks) {
                const SystemLong bit_index = (start_bit + (start_index << MemoryBlockT::TableBitShift()));

                if constexpr (CustomAlignment_T <= Alignment_T) {
                    start_index += (start_bit >> MemoryBlockT::TableBitShift());
                    start_bit &= bit_width_mask_m1;
                    block->ReserveRegion(start_index, start_bit, chunks);

                    return (static_cast<char *>(block->Data()) + (bit_index << MemoryBlockT::DefaultAlignmentBit()));
                } else {
                    const SystemLong ptr        = (reinterpret_cast<SystemLong>(block->Data()) +
                                                   (bit_index << MemoryBlockT::DefaultAlignmentBit()));
                    const SystemLong diff       = (((ptr + alignment_mask) & alignment_mask_inv) - ptr);
                    const SystemLong index_diff = (diff >> MemoryBlockT::DefaultAlignmentBit());

                    if (region_size >= index_diff) {
                        region_size -= index_diff;

                        if (region_size >= chunks) {
                            SystemLong       reserve_bit_index   = (bit_index + index_diff);
                            const SystemLong reserve_table_index = (reserve_bit_index >> MemoryBlockT::TableBitShift());

                            reserve_bit_index -= (reserve_table_index << MemoryBlockT::TableBitShift());

                            block->ReserveRegion(reserve_table_index, reserve_bit_index, chunks);
                            return reinterpret_cast<void *>(ptr + diff);
                        }

                        start_bit += index_diff;
                        start_index += (start_bit >> MemoryBlockT::TableBitShift());
                        start_bit &= bit_width_mask_m1;
                    }
                }
            }

            ++table_index;
        }

        return nullptr;
    }

    /**
     * @brief Attempts to reserve a specific region within a memory block.
     *
     * Verifies that `chunks` contiguous allocation units are available
     * beginning exactly at `ptr`. If the entire range is free, the region
     * is marked as reserved and the function returns `true`.
     *
     * Unlike normal allocation searches, this function does not look for
     * alternative locations. Reservation succeeds only if the requested
     * address and all following chunks are immediately available.
     *
     * This helper is primarily used to support in-place allocation
     * expansion.
     *
     * @param block Pointer to the memory block being examined.
     * @param ptr Exact address at which the reservation must begin.
     * @param chunks Number of contiguous allocation units to reserve.
     *
     * @return `true` if the requested region was reserved;
     *         otherwise `false`.
     *
     * @pre @p block must be non-null and have an initialized bitmap.
     * @pre @p ptr must be aligned to Alignment_T and lie within the block's
     *      usable allocation interval.
     * @pre @p chunks must be nonzero and fit entirely in the bitmap's usable range.
     */
    bool reserveAt(MemoryBlockT *block, void *ptr, SystemLong chunks) noexcept {
        constexpr SizeT32 bit_width_m1 = (BIT_WIDTH - 1U);

        const SystemLong *table = static_cast<const SystemLong *>(block->Table());
        SystemLong        table_index;
        SystemLong        shifted;

        MemoryBlockT::DecodeBitmapPosition(
            static_cast<SystemLong>(static_cast<char *>(ptr) - static_cast<char *>(block->Data())), table_index,
            shifted);

        const SystemLong start_index = table_index;
        const SystemLong start_bit   = shifted;
        SystemLong       current     = table[table_index];
        SystemLong       available   = (BIT_WIDTH - shifted);

        current = ~current;
        current <<= shifted;
        current = ~current;

        if (current != 0) {
            shifted = (bit_width_m1 - Platform::FindLastBit(current));

            if (shifted >= chunks) {
                block->ReserveRegion(start_index, start_bit, chunks);
                return true;
            }

            if ((shifted + start_bit) != BIT_WIDTH) {
                return false;
            }

            available = shifted;
        }

        const SystemLong table_size = block->TableSize();

        ++table_index;

        while (table_index < table_size) {
            current = table[table_index];

            if (current == 0) {
                available += BIT_WIDTH;

                if (available >= chunks) {
                    block->ReserveRegion(start_index, start_bit, chunks);
                    return true;
                }

                ++table_index;
                continue;
            }

            available += (bit_width_m1 - Platform::FindLastBit(current));

            if (available >= chunks) {
                block->ReserveRegion(start_index, start_bit, chunks);
                return true;
            }

            break;
        }

        return false;
    }

    /**
     * @brief Moves an exhausted block back to the active block list.
     *
     * Removes the specified block from the exhausted block list and transfers
     * it to the active block list.
     *
     * The active list keeps its largest usable block at the front. The block
     * is inserted at the front when its usable capacity is at least as large as
     * the current first block; otherwise it is appended to the tail.
     *
     * @param block Pointer to the exhausted block to move.
     *
     * @pre @p block must belong to the exhausted list.
     */
    void moveToActiveBlock(MemoryBlockT *block) noexcept {
        dropFromList(block, exhausted_first_, exhausted_last_);

        if ((active_first_ == nullptr) || (active_first_->UsableSize() > block->UsableSize())) {
            insertIntoList(block, active_first_, active_last_);
        } else {
            // Keep the largest active block at the front to improve search efficiency.
            insertIntoListTop(block, active_first_);
        }
    }

    /**
     * @brief Moves an active block to the exhausted block list.
     *
     * Removes the specified block from the active block list and transfers
     * it to the end of the exhausted block list.
     *
     * @param block Pointer to the active block to move.
     *
     * @pre @p block must belong to the active list.
     */
    void moveToExhaustedBlock(MemoryBlockT *block) noexcept {
        dropFromList(block, active_first_, active_last_);
        insertIntoList(block, exhausted_first_, exhausted_last_);
    }

    /**
     * @brief Releases an active memory block from the allocator.
     *
     * Unlinks the specified block from the active intrusive list and releases
     * the operating-system reservation that contains both its descriptor and
     * backing memory.
     *
     * @param block Pointer to the active block to release.
     *
     * @pre @p block must belong to the active list and must have no live
     *      allocations.
     */
    void releaseActiveBlock(MemoryBlockT *block) noexcept {
        dropFromList(block, active_first_, active_last_);
        block->Release();
    }

    /**
     * @brief Releases an exhausted memory block from the allocator.
     *
     * Unlinks the specified block from the exhausted intrusive list and
     * releases the operating-system reservation that contains both its
     * descriptor and backing memory.
     *
     * @param block Pointer to the exhausted block to release.
     *
     * @pre @p block must belong to the exhausted list.
     */
    void releaseExhaustedBlock(MemoryBlockT *block) noexcept {
        dropFromList(block, exhausted_first_, exhausted_last_);
        block->Release();
    }

    /**
     * @brief Inserts a block at the beginning of a non-empty linked list.
     *
     * The block becomes the first element of a non-empty list and is linked to
     * the previous first element. The caller handles the empty-list case before
     * calling this helper.
     *
     * @param block Block to insert.
     * @param first Reference to the current first block in the list.
     *
     * @pre @p block must be detached from any list.
     * @pre @p first must not be nullptr.
     */
    static void insertIntoListTop(MemoryBlockT *block, MemoryBlockT *&first) noexcept {
        block->GetPrev() = nullptr;
        block->GetNext() = first;

#if defined(QENTEM_DEBUG) && !defined(_WIN32)
        if (first == nullptr) {
            __builtin_trap();
        }
#endif
        first->GetPrev() = block;
        first            = block;
    }

    /**
     * @brief Appends a block to the end of a linked list.
     *
     * The block becomes the last element of the list. If the list is empty,
     * the block also becomes the first element.
     *
     * @param block Block to insert.
     * @param first Reference to the first block in the list.
     * @param last Reference to the last block in the list.
     *
     * @pre @p block must be detached from any list.
     * @pre @p first and @p last must either both be nullptr or both refer to
     *      the corresponding ends of a valid list.
     */
    static void insertIntoList(MemoryBlockT *block, MemoryBlockT *&first, MemoryBlockT *&last) noexcept {
        if (first == nullptr) {
            block->GetPrev() = nullptr;
            first            = block;
        } else {
            block->GetPrev() = last;
            last->GetNext()  = block;
        }

        last             = block;
        block->GetNext() = nullptr;
    }

    /**
     * @brief Removes a block from a linked list.
     *
     * Unlinks the specified block from its neighboring blocks and updates the
     * list's first and last pointers when necessary. If the block is the only
     * element, both list pointers become `nullptr`. The removed block's
     * previous and next pointers are cleared.
     *
     * @param block Block to remove.
     * @param first Reference to the first block in the list.
     * @param last Reference to the last block in the list.
     *
     * @pre @p block must belong to the specified list.
     */
    static void dropFromList(MemoryBlockT *block, MemoryBlockT *&first, MemoryBlockT *&last) noexcept {
        MemoryBlockT *&prev = block->GetPrev();
        MemoryBlockT *&next = block->GetNext();

        if (prev != nullptr) {
            prev->GetNext() = next;
        } else {
            first = next;
        }

        if (next != nullptr) {
            next->GetPrev() = prev;
        } else {
            last = prev;
        }

        prev = nullptr;
        next = nullptr;
    }

    /// First block with available chunks for normal allocation searches.
    MemoryBlockT *active_first_{nullptr};
    /// Last block in the active intrusive list.
    MemoryBlockT *active_last_{nullptr};

    /// First block that cannot currently satisfy normal allocation searches.
    MemoryBlockT *exhausted_first_{nullptr};
    /// Last block in the exhausted intrusive list.
    MemoryBlockT *exhausted_last_{nullptr};
};

/**
 * @brief Thread-local static facade for the default ReserverCore.
 *
 * Every calling thread uses its own inline thread-local ReserverCore instance.
 * The facade forwards allocation, release, resize, reset, and diagnostic
 * operations to that instance. It adds no independent block container or
 * ownership layer; each MemoryBlock owns its descriptor and backing reservation.
 *
 * Calls made by one thread do not contend with another thread's Reserver
 * instance. Pointers should normally be released through the same thread's
 * instance that reserved them.
 *
 * @note The facade does not provide cross-thread ownership transfer. Use a
 *       directly managed ReserverCore when explicit arena ownership is needed.
 */
struct Reserver {
    /**
     * @brief Returns the aligned byte size for a count of Type_T objects.
     * @tparam Type_T Type whose size is multiplied by @p count.
     * @param count Number of objects.
     * @return Byte size rounded up to the default Reserver alignment.
     * @see ReserverCore::RoundUpBytes
     */
    template <typename Type_T>
    QENTEM_INLINE static SystemLong RoundUpBytes(SystemLong count) noexcept {
        return reserver_.RoundUpBytes<Type_T>(count);
    }

    /**
     * @brief Reserves aligned storage for a number of Type_T objects.
     * @tparam Type_T Object type.
     * @tparam CustomAlignment_T Requested power-of-two alignment.
     * @param count Number of objects to reserve.
     * @return Pointer to the reserved storage.
     * @see ReserverCore::Reserve
     */
    template <typename Type_T, SizeT32 CustomAlignment_T = alignof(Type_T)>
    QENTEM_INLINE static Type_T *Reserve(SystemLong count) noexcept {
        return reserver_.Reserve<Type_T, CustomAlignment_T>(count);
    }

    /**
     * @brief Releases storage previously obtained through Reserve().
     * @tparam Type_T Original object type.
     * @param ptr Pointer returned by Reserve().
     * @param count Original object count supplied to Reserve().
     * @see ReserverCore::Release
     */
    template <typename Type_T>
    QENTEM_INLINE static void Release(Type_T *ptr, SystemLong count) noexcept {
        reserver_.Release<Type_T>(ptr, count);
    }

    /**
     * @brief Releases the unused tail of a typed reservation.
     * @tparam Type_T Original object type.
     * @param ptr Pointer to the reservation.
     * @param from_count Original object count.
     * @param to_count Smaller object count to retain.
     * @return true if the reservation was shrunk; otherwise false.
     * @see ReserverCore::Shrink
     */
    template <typename Type_T>
    QENTEM_INLINE static bool Shrink(Type_T *ptr, SystemLong from_count, SystemLong to_count) noexcept {
        return reserver_.Shrink<Type_T>(ptr, from_count, to_count);
    }

    /**
     * @brief Attempts to grow a typed reservation without moving it.
     * @tparam Type_T Original object type.
     * @param ptr Pointer to the reservation.
     * @param from_count Current object count.
     * @param to_count Desired object count.
     * @return true if the reservation already fits or was expanded; otherwise false.
     * @see ReserverCore::TryExpand
     */
    template <typename Type_T>
    QENTEM_INLINE static bool TryExpand(Type_T *ptr, SystemLong from_count, SystemLong to_count) noexcept {
        return reserver_.TryExpand<Type_T>(ptr, from_count, to_count);
    }

    /**
     * @brief Releases all blocks owned by the calling thread's Reserver instance.
     * @note All outstanding reservations from this instance become invalid.
     * @see ReserverCore::Reset
     */
    QENTEM_INLINE static void Reset() noexcept {
        reserver_.Reset();
    }

    /**
     * @brief Checks whether the calling thread's allocator has no outstanding reservations.
     * @return true when all managed blocks are available for reuse.
     * @see ReserverCore::IsEmpty
     */
    QENTEM_INLINE static bool IsEmpty() noexcept {
        return reserver_.IsEmpty();
    }

    /**
     * @brief Returns the number of blocks owned by the calling thread.
     * @return Count of active and exhausted MemoryBlock instances.
     * @see ReserverCore::TotalBlocks
     */
    QENTEM_INLINE static SizeT TotalBlocks() noexcept {
        return reserver_.TotalBlocks();
    }

    /**
     * @brief Returns the calling thread's underlying ReserverCore instance.
     * @return Pointer to the thread-local allocator core.
     * @note The pointer is thread-specific and must not be used concurrently
     *       from another thread.
     */
    QENTEM_INLINE static ReserverCore<> *GetInstance() noexcept {
        return &reserver_;
    }

    /**
     * @brief Allocates uninitialized storage using a malloc-compatible interface.
     * @param size Number of user-visible bytes requested.
     * @return Pointer to the user-visible storage.
     * @see ReserverCore::LibcReserve
     */
    QENTEM_INLINE static void *LibcReserve(SystemLong size) noexcept {
        return reserver_.LibcReserve(size);
    }

    /**
     * @brief Allocates zero-initialized storage using a calloc-compatible interface.
     * @param count Number of elements.
     * @param item_size Size of each element in bytes.
     * @return Pointer to the user-visible zero-initialized storage.
     * @see ReserverCore::LibcReserveClear
     */
    QENTEM_INLINE static void *LibcReserveClear(SystemLong count, SystemLong item_size) noexcept {
        return reserver_.LibcReserveClear(count, item_size);
    }

    /**
     * @brief Releases storage obtained through LibcReserve() or LibcReserveClear().
     * @param ptr User-visible pointer returned by a libc-style allocation.
     * @see ReserverCore::LibcRelease
     */
    QENTEM_INLINE static void LibcRelease(void *ptr) noexcept {
        reserver_.LibcRelease(ptr);
    }

    /**
     * @brief Resizes storage using a realloc-compatible interface.
     * @param ptr Existing user-visible pointer, or nullptr to allocate.
     * @param size New user-visible size in bytes. A non-null @p ptr is released
     *             and nullptr is returned when @p size is zero; a null @p ptr
     *             follows the allocation path.
     * @return Pointer to the resized storage, or nullptr when a non-null pointer
     *         is released by a zero-size request.
     * @see ReserverCore::LibcResize
     */
    QENTEM_INLINE static void *LibcResize(void *ptr, SystemLong size) noexcept {
        return reserver_.LibcResize(ptr, size);
    }

  private:
    /// Independent default allocator core for the current thread.
    inline static thread_local ReserverCore<> reserver_{};
};

} // namespace Qentem

#endif
