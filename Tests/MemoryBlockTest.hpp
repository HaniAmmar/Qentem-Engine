/*
 * Copyright (c) 2026 Hani Ammar
 *
 * Permission is hereby granted, free of charge, to any person obtaining a copy
 * of this software and associated documentation files (the "Software"), to deal
 * in the Software without restriction, including without limitation the rights
 * to use, copy, modify, merge, publish, distribute, sublicense, and/or sell
 * copies of the Software, and to permit persons to whom the Software is
 * furnished to do so, subject to the following conditions:
 *
 * The above copyright notice and this permission notice shall be included in
 * all copies or substantial portions of the Software.
 *
 * THE SOFTWARE IS PROVIDED "AS IS", WITHOUT WARRANTY OF ANY KIND, EXPRESS OR
 * IMPLIED, INCLUDING BUT NOT LIMITED TO THE WARRANTIES OF MERCHANTABILITY,
 * FITNESS FOR A PARTICULAR PURPOSE AND NONINFRINGEMENT. IN NO EVENT SHALL THE
 * AUTHORS OR COPYRIGHT HOLDERS BE LIABLE FOR ANY CLAIM, DAMAGES OR OTHER
 * LIABILITY, WHETHER IN AN ACTION OF CONTRACT, TORT OR OTHERWISE, ARISING FROM,
 * OUT OF OR IN CONNECTION WITH THE SOFTWARE OR THE USE OR OTHER DEALINGS IN THE
 * SOFTWARE.
 */

#ifndef QENTEM_MEMORY_BLOCK_TESTS_H
#define QENTEM_MEMORY_BLOCK_TESTS_H

#include "Qentem/QTest.hpp"
#include "Qentem/MemoryBlock.hpp"
#include "Qentem/LiteArray.hpp"

namespace Qentem {
namespace Test {
constexpr SystemLong MemoryBlockPointerWidth{sizeof(void *) * 8};

template <typename LineNumber_T>
inline static bool TestMemoryBlockSeedTableEnd(QTest &test, LiteArray<SystemLong> &table, SizeT size,
                                               SystemLong bit_count, LineNumber_T line) {
    SizeT index = 0;
    table.Clear();

    while (index < size) {
        table += 0;
        ++index;
    }

    do {
        --index;
        SystemLong &current_region = table.Storage()[index];

        SizeT offset = 0;

        while ((offset < MemoryBlockPointerWidth) && (bit_count != 0)) {
            current_region |= (SystemLong{1} << offset);
            ++offset;
            --bit_count;
        }
    } while ((index != 0) && (bit_count != 0));

    test.IsEqual(bit_count, SystemLong{0}, line);

    return true;
}

inline static bool TestMemoryBlockVerifyTable(LiteArray<SystemLong> &table1, SystemLong *table2) {
    SizeT index = 0;
    bool  pass  = true;

    while (index < table1.Size()) {
        pass &= (table1.Storage()[index] == table2[index]);
        ++index;
    }

    return pass;
}

inline static bool TestMemoryBlockVerifyAlignment(void *ptr, SystemLong alignment) {
    const SystemLong mb_alignment_m1 = (alignment - SystemLong{1});
    const SystemLong mb_alignment_n  = ~mb_alignment_m1;
    const SystemLong raw_address     = reinterpret_cast<SystemLong>(ptr);
    const SystemLong aligned_address = ((raw_address + mb_alignment_m1) & mb_alignment_n);

    return (aligned_address == raw_address);
}

template <SizeT32 Alignment_T>
static void TestMemoryBlock(QTest &test, LiteArray<SystemLong> &a_table, SystemLong capacity,
                            SystemLong expected_capacity) {
    using MemoryBlockT = MemoryBlock<Alignment_T>;

    MemoryBlockT mb_{capacity};
    MemoryBlockT mb{QUtility::Move(mb_)};
    SystemLong   reserve_bit_index;
    SystemLong   reserve_table_index;

#ifdef QENTEM_SYSTEM_MEMORY_FALLBACK
    test.IsTrue(mb.Capacity() >= SystemLong{expected_capacity}, __LINE__);
#else
    test.IsEqual(mb.Capacity(), SystemLong{expected_capacity}, __LINE__);
#endif

    test.IsNotNull(mb.Base(), __LINE__);
    test.IsNotNull(mb.Data(), __LINE__);
    test.IsEqual(static_cast<const char *>(mb.End()), (static_cast<const char *>(mb.Base()) + mb.Capacity()), __LINE__);
    test.IsNotEqual(mb.TableSize(), SystemLong{0}, __LINE__);
    test.IsTrue(mb.IsEmpty(), __LINE__);
    test.IsNotEqual(mb.Available(), mb.Capacity(), __LINE__);
    test.IsEqual(mb.Available(), mb.UsableSize(), __LINE__);
    test.IsTrue(mb.Capacity() - mb.TableSize() >= mb.Available(), __LINE__);
#ifndef QENTEM_SYSTEM_MEMORY_FALLBACK
    test.IsTrue(TestMemoryBlockVerifyAlignment(mb.Base(), Alignment_T), __LINE__);
#endif
    test.IsTrue(TestMemoryBlockVerifyAlignment(mb.Data(), Alignment_T), __LINE__);

    SizeT32 default_alignment = Alignment_T;
    SizeT32 alignment         = 0;

    while ((default_alignment & 1U) != 1U) {
        alignment += 1U;
        default_alignment >>= 1U;
    }

    test.IsEqual(MemoryBlockT::DefaultAlignmentBit(), alignment, __LINE__);

    mb.ClearTable();
    SystemLong diff = static_cast<SystemLong>(static_cast<char *>(mb.Data()) - static_cast<char *>(mb.Base()));
    SystemLong unusable_regions     = diff / Alignment_T;
    SystemLong unusable_regions_rem = diff % Alignment_T;

#ifdef QENTEM_SYSTEM_MEMORY_FALLBACK
    if (unusable_regions_rem != 0) {
        ++unusable_regions;
    }
#else
    test.IsEqual(unusable_regions_rem, SystemLong{0}, __LINE__);
#endif

    test.IsEqual((mb.Capacity() - mb.UsableSize()) / Alignment_T, unusable_regions, __LINE__);

    const SizeT32 unusable_indices = static_cast<SizeT32>(unusable_regions / MemoryBlockPointerWidth);

    const SystemLong table_size = (mb.Capacity() > (Alignment_T * MemoryBlockPointerWidth))
                                      ? ((mb.Capacity() / (Alignment_T * MemoryBlockPointerWidth)) - unusable_indices)
                                      : 1;

    test.IsEqual(mb.TableSize(), table_size, __LINE__);

    while (unusable_regions >= MemoryBlockPointerWidth) {
        unusable_regions -= MemoryBlockPointerWidth;
    }

    const SystemLong chunk_count = (mb.Capacity() >> MemoryBlockT::DefaultAlignmentBit());

    TestMemoryBlockSeedTableEnd(
        test, a_table, static_cast<SizeT>(mb.TableSize()),
        (unusable_regions + ((chunk_count >= MemoryBlockPointerWidth)
                                 ? 0
                                 : (MemoryBlockPointerWidth -
                                    static_cast<SizeT32>(mb.Capacity() >> MemoryBlockT::DefaultAlignmentBit())))),
        __LINE__);
    test.IsEqual(mb.TableSize(), a_table.Size(), __LINE__);
    test.IsTrue(TestMemoryBlockVerifyTable(a_table, static_cast<SystemLong *>(mb.Base())), __LINE__);

    mb.DecreaseAvailable(512);
    test.IsFalse(mb.IsEmpty(), __LINE__);
    test.IsNotEqual(mb.Available(), mb.UsableSize(), __LINE__);
    mb.IncreaseAvailable(512);
    test.IsTrue(mb.IsEmpty(), __LINE__);
    test.IsEqual(mb.Available(), mb.UsableSize(), __LINE__);

    mb.DecreaseAvailable(64);
    test.IsNotEqual(mb.Available(), mb.UsableSize(), __LINE__);
    test.IsFalse(mb.IsEmpty(), __LINE__);
    mb.DecreaseAvailable(8);
    test.IsNotEqual(mb.Available(), mb.UsableSize(), __LINE__);
    test.IsFalse(mb.IsEmpty(), __LINE__);
    mb.DecreaseAvailable(16);
    test.IsNotEqual(mb.Available(), mb.UsableSize(), __LINE__);
    test.IsFalse(mb.IsEmpty(), __LINE__);

    mb.IncreaseAvailable(64);
    test.IsNotEqual(mb.Available(), mb.UsableSize(), __LINE__);
    test.IsFalse(mb.IsEmpty(), __LINE__);
    mb.IncreaseAvailable(16);
    test.IsNotEqual(mb.Available(), mb.UsableSize(), __LINE__);
    test.IsFalse(mb.IsEmpty(), __LINE__);
    mb.IncreaseAvailable(8);
    test.IsTrue(mb.IsEmpty(), __LINE__);
    test.IsEqual(mb.Available(), mb.UsableSize(), __LINE__);
    ///////////////////

    void *region = mb.Data();

    mb.ReserveRegion(0, 0, mb.Available() / Alignment_T);

    SystemLong *table   = static_cast<SystemLong *>(mb.Base());
    SystemLong  t_index = 0;

    while (t_index < mb.TableSize()) {
        test.IsEqual(table[t_index], ~SystemLong{0}, __LINE__);
        ++t_index;
    }

    mb.ReleaseRegion(region, mb.Available() / Alignment_T);
    test.IsTrue(TestMemoryBlockVerifyTable(a_table, static_cast<SystemLong *>(mb.Base())), __LINE__);

    region = mb.Data();
    mb.ReserveRegion(0, 0, 1);

    SystemLong map0 = table[0];
    test.IsEqual(table[0], (map0 | SystemLong{1} << (MemoryBlockPointerWidth - 1)), __LINE__);
    mb.ReleaseRegion(region, 1);
    test.IsTrue(TestMemoryBlockVerifyTable(a_table, static_cast<SystemLong *>(mb.Base())), __LINE__);

    region = mb.Data();
    mb.ReserveRegion(0, 0, 2);

    map0 = table[0];
    test.IsEqual(table[0], (map0 | SystemLong{3} << (MemoryBlockPointerWidth - 2)), __LINE__);
    mb.ReleaseRegion(region, 2);
    test.IsTrue(TestMemoryBlockVerifyTable(a_table, static_cast<SystemLong *>(mb.Base())), __LINE__);

    region = mb.Data();
    mb.ReserveRegion(0, 0, 3);

    map0 = table[0];
    test.IsEqual(table[0], (map0 | SystemLong{7} << (MemoryBlockPointerWidth - 3)), __LINE__);
    mb.ReleaseRegion(region, 3);
    test.IsTrue(TestMemoryBlockVerifyTable(a_table, static_cast<SystemLong *>(mb.Base())), __LINE__);

    if (((mb.TableSize() * MemoryBlockPointerWidth) - unusable_regions) > MemoryBlockPointerWidth * SystemLong{2}) {
        region =
            (static_cast<char *>(mb.Data()) + ((MemoryBlockPointerWidth - 8) << MemoryBlockT::DefaultAlignmentBit()));

        reserve_bit_index   = (MemoryBlockPointerWidth - 8);
        reserve_table_index = (reserve_bit_index >> MemoryBlockT::TableBitShift());
        reserve_bit_index -= (reserve_table_index << MemoryBlockT::TableBitShift());

        mb.ReserveRegion(reserve_table_index, reserve_bit_index, 16);

        map0 = table[0];
        test.IsEqual(table[0], (map0 | SystemLong{255}), __LINE__);
        SystemLong map1 = table[1];
        test.IsEqual(table[1], (map1 | (SystemLong{255} << (MemoryBlockPointerWidth - 8))), __LINE__);

        mb.ReleaseRegion(region, 16);
        test.IsTrue(TestMemoryBlockVerifyTable(a_table, static_cast<SystemLong *>(mb.Base())), __LINE__);

        region = mb.Data();
        mb.ReserveRegion(0, 0, 3);

        void *region2 =
            (static_cast<char *>(mb.Data()) + ((MemoryBlockPointerWidth - 8) << MemoryBlockT::DefaultAlignmentBit()));
        reserve_bit_index   = (MemoryBlockPointerWidth - 8);
        reserve_table_index = (reserve_bit_index >> MemoryBlockT::TableBitShift());
        reserve_bit_index -= (reserve_table_index << MemoryBlockT::TableBitShift());
        mb.ReserveRegion(reserve_table_index, reserve_bit_index, 16);

        test.IsNotEqual(region, region2, __LINE__);

        map0 = table[0];
        test.IsEqual(table[0], (map0 | SystemLong{7} << (MemoryBlockPointerWidth - 3)), __LINE__);

        map0 = table[0];
        test.IsEqual(table[0], (map0 | SystemLong{255}), __LINE__);
        map1 = table[1];
        test.IsEqual(table[1], (map1 | (SystemLong{255} << (MemoryBlockPointerWidth - 8))), __LINE__);

        mb.ReleaseRegion(region, 3);
        mb.ReleaseRegion(region2, 16);

        test.IsTrue(TestMemoryBlockVerifyTable(a_table, static_cast<SystemLong *>(mb.Base())), __LINE__);
    }
    ///////////////////
    const SystemLong mb_capacity = mb.Capacity();

    MemoryBlockT mb2{QUtility::Move(mb)};
    test.IsEqual(mb2.Capacity(), mb_capacity, __LINE__);
    test.IsNotNull(mb2.Base(), __LINE__);
    test.IsNotNull(mb2.Data(), __LINE__);
    test.IsNotEqual(mb2.TableSize(), SystemLong{0}, __LINE__);

    MemoryBlockT mb3;
    mb3 = QUtility::Move(mb2);
    test.IsEqual(mb3.Capacity(), mb_capacity, __LINE__);
    test.IsNotNull(mb3.Base(), __LINE__);
    test.IsNotNull(mb3.Data(), __LINE__);
    test.IsNotEqual(mb3.TableSize(), SystemLong{0}, __LINE__);
}

static int RunMemoryBlockTests() {
    LiteArray<SystemLong> a_table{};

    QTest test{"MemoryBlock.hpp", __FILE__};

    test.PrintGroupName();

    test.Test("MemoryBlock Test 4096:8", TestMemoryBlock<8>, false, a_table, SystemLong{10}, SystemLong{4096});

    test.Test("MemoryBlock Test 4096:16", TestMemoryBlock<16>, false, a_table, SystemLong{4096}, SystemLong{4096});

    test.Test("MemoryBlock Test 4096:32", TestMemoryBlock<32>, false, a_table, SystemLong{4096}, SystemLong{4096});

    test.Test("MemoryBlock Test 4096:64", TestMemoryBlock<64>, false, a_table, SystemLong{4096}, SystemLong{4096});

    test.Test("MemoryBlock Test 4096:128", TestMemoryBlock<128>, false, a_table, SystemLong{4096}, SystemLong{4096});

    test.Test("MemoryBlock Test 4096:512", TestMemoryBlock<512>, false, a_table, SystemLong{4096}, SystemLong{4096});

    test.Test("MemoryBlock Test 4096:1024", TestMemoryBlock<1024>, false, a_table, SystemLong{4096}, SystemLong{4096});

    test.Test("MemoryBlock Test 8192:16", TestMemoryBlock<16>, false, a_table, SystemLong{4096 + 3}, SystemLong{8192});

    test.Test("MemoryBlock Test 8192:32", TestMemoryBlock<32>, false, a_table, SystemLong{4096 + 4095},
              SystemLong{8192});

    test.Test("MemoryBlock Test 12288:16", TestMemoryBlock<16>, false, a_table, SystemLong{4096 + 4096 + 3},
              SystemLong{12288});

    test.Test("MemoryBlock Test 16K:8", TestMemoryBlock<8>, false, a_table, SystemLong{16 * 1024},
              SystemLong{16 * 1024});

    test.Test("MemoryBlock Test 16K:16", TestMemoryBlock<16>, false, a_table, SystemLong{16 * 1024},
              SystemLong{16 * 1024});

    test.Test("MemoryBlock Test 16K:32", TestMemoryBlock<32>, false, a_table, SystemLong{16 * 1024},
              SystemLong{16 * 1024});

    test.Test("MemoryBlock Test 32K:8", TestMemoryBlock<8>, false, a_table, SystemLong{32768}, SystemLong{32768});

    return test.EndTests();
}

} // namespace Test
} // namespace Qentem

#endif
