/**
 * @file QCommon.hpp
 * @brief Core configuration, type aliases, and platform traits for Qentem Engine.
 *
 * This header defines architecture-specific constants, fixed-width integer aliases,
 * platform macros, endianness detection, SIMD flags, and utility constants that are
 * shared across all Qentem modules.
 *
 * @copyright Copyright (c) 2026 Hani Ammar
 * @license MIT
 */

#ifndef QENTEM_COMMON_H
#define QENTEM_COMMON_H

namespace Qentem {

///////////////////////////////////////////////////////////////
//                  Reserver Configuration                  //
///////////////////////////////////////////////////////////////
/// Fallback page size (4KiB) used if system page size cannot be queried.
#ifndef QENTEM_FALLBACK_SYSTEM_PAGE_SIZE
#define QENTEM_FALLBACK_SYSTEM_PAGE_SIZE 4096
#endif

/**
 * @brief Assumed CPU cache line size for padding and alignment.
 *
 * Defaulted to 64 bytes on modern x86_64 platforms, used to prevent
 * false sharing in per-core and frequently-accessed structures.
 * Can be overridden for platforms with different cache line sizes.
 */
#ifndef QENTEM_CACHE_LINE_SIZE
#define QENTEM_CACHE_LINE_SIZE 64U
#endif

/**
 * @brief Enables fallback memory handling for unsupported or freestanding platforms.
 *
 * Define this macro to bypass platform-specific memory APIs (e.g., mmap, VirtualAlloc)
 * and use standard heap-based functions (e.g., malloc) instead.
 *
 * When defined, page size defaults to QENTEM_FALLBACK_SYSTEM_PAGE_SIZE.
 */
// #define QENTEM_SYSTEM_MEMORY_FALLBACK ///< Define to disable mmap/VirtualAlloc use

/**
 * @brief Default memory alignment applied to all reserve requests unless overridden.
 *
 * The alignment is set to (sizeof(void*) * 2), ensuring compatibility with
 * all fundamental types:
 *   - 16 bytes on 64-bit systems
 *   - 8 bytes on 32-bit systems
 *
 * This ensures compatibility with all fundamental types and most SIMD types on modern platforms,
 * including safe support for `double`, `long long`, and `max_align_t` on x86_64.
 */
#ifndef QENTEM_RESERVER_DEFAULT_ALIGNMENT
#define QENTEM_RESERVER_DEFAULT_ALIGNMENT (sizeof(void *) * 2)
#endif

/**
 * @brief Fixed block size used by the Reserver memory allocator.
 *
 * All allocations are drawn from fixed-size memory blocks of this size.
 * Blocks are never resized or grown; memory expansion occurs only via the
 * addition of new blocks of the same size.
 *
 * This design ensures:
 *   - Predictable memory layout
 *   - Improved cache behavior
 *   - Easier fragmentation control
 *
 * Recommended sizes:
 *   - 64 KiB for constrained embedded systems
 *   - 128–1024 KiB for desktop or server-class deployments
 */
#ifndef QENTEM_RESERVER_BLOCK_SIZE
#define QENTEM_RESERVER_BLOCK_SIZE (256U * 1024U) // 256 KiB
#endif

///////////////////////////////////////////////////////////////
//              Configuration Macros (Overridable)           //
///////////////////////////////////////////////////////////////
#ifndef QENTEM_MAX_CPU_CORES
#define QENTEM_MAX_CPU_CORES 512
#endif

/**
 * @brief Default expansion multiplier used by Value-owned containers.
 *
 * This macro defines the growth factor applied to dynamic containers
 * (such as Array and HArray) instantiated inside the Value type.
 *
 * A higher multiplier is intentionally chosen to reduce reallocations
 * and rehashing during incremental construction of JSON-like structures,
 * where the final size is often unknown at insertion time.
 *
 * This value can be overridden at compile time to tune memory growth
 * behavior for specific workloads or constrained environments.
 */
#ifndef QENTEM_VALUE_EXPANSION_MULTIPLIER
#define QENTEM_VALUE_EXPANSION_MULTIPLIER 8U
#endif

/**
 * @brief Enables 16-bit floating-point support.
 *
 * When defined, enables support for the IEEE 754 binary16 (float16)
 * floating-point format.
 *
 * This option is disabled by default.
 */
// #define QENTEM_ENABLE_FLOAT_16

/**
 * @brief Enables Brain Floating Point 16 support.
 *
 * When defined, enables support for the bfloat16 floating-point format,
 * which uses 1 sign bit, 8 exponent bits, and 7 fraction bits.
 *
 * This format provides the same exponent range as IEEE 754 single
 * precision, with reduced significand precision.
 *
 * This option is disabled by default.
 */
// #define QENTEM_ENABLE_BFLOAT_16

/**
 * @brief Number of decimal digits used for double-precision operations.
 *
 * Controls the decimal precision used when processing double-precision
 * floating-point values.
 *
 * Higher values provide greater decimal precision but may increase
 * processing and formatting costs.
 *
 * Default: 15 decimal digits.
 */
#ifndef QENTEM_DOUBLE_PRECISION
#define QENTEM_DOUBLE_PRECISION 15U
#endif

/**
 * @brief Default decimal precision used by template formatting.
 *
 * Specifies the number of decimal digits used when formatting
 * floating-point values in templates.
 *
 * This setting applies to template formatting and is independent
 * of the general double-precision setting.
 *
 * Default: 2 decimal digits.
 */
#ifndef QENTEM_TEMPLATE_PRECISION
#define QENTEM_TEMPLATE_PRECISION 2U
#endif

/**
 * @brief Default formatting mode for double-precision template values.
 *
 * Determines the floating-point notation used when formatting double
 * values in templates.
 *
 * Available modes:
 *   - Default: Same as std::defaultfloat.
 *   - Fixed: Same as std::fixed.
 *   - SemiFixed: Same as std::fixed, but does not append unnecessary
 *                trailing fractional zeros.
 *   - Scientific: Not implemented.
 *
 * Default: Digit::RealFormatType::SemiFixed.
 */
#ifndef QENTEM_TEMPLATE_DOUBLE_FORMAT
#define QENTEM_TEMPLATE_DOUBLE_FORMAT Digit::RealFormatType::SemiFixed
#endif

/**
 * @brief Enables compiler-provided 128-bit integer arithmetic.
 *
 * When defined, Qentem uses the compiler's `__int128` type for supported
 * 128-bit operations instead of its portable, hand-coded implementation.
 *
 * This option is disabled by default and must be explicitly enabled by
 * the build configuration. Enable it only when the target compiler
 * supports `__int128` and its generated code is suitable for the target.
 *
 * Keep this option undefined for WebAssembly and freestanding builds.
 * Compiler-generated 128-bit operations may be unsupported on these
 * targets or introduce dependencies on compiler runtime helper functions.
 *
 * @note Defining this macro does not guarantee that 128-bit operations
 *       are implemented as native machine instructions.
 */
// #define QENTEM_HAS_INT128

///////////////////////////////////////////////////////////////
//               Type Width Detection (32/64-bit)            //
///////////////////////////////////////////////////////////////

template <unsigned>
struct SystemIntDefs {};

template <>
struct SystemIntDefs<8U> {
    // 64-bit
    using SizeT32  = unsigned int;
    using SizeT32I = int;

#ifdef _MSC_VER
    using SizeT64  = unsigned long long;
    using SizeT64I = long long;
#else
    using SizeT64  = unsigned long;
    using SizeT64I = long;
#endif
};

template <>
struct SystemIntDefs<4U> {
    // 32-bit
    using SizeT32  = unsigned int;
    using SizeT32I = int;
    using SizeT64  = unsigned long long;
    using SizeT64I = long long;
};

using NullType = decltype(nullptr);

using SizeT8   = unsigned char;
using SizeT8I  = signed char;
using SizeT16  = unsigned short;
using SizeT16I = short;

using SizeT32  = SystemIntDefs<sizeof(void *)>::SizeT32;
using SizeT32I = SystemIntDefs<sizeof(void *)>::SizeT32I;
using SizeT64  = SystemIntDefs<sizeof(void *)>::SizeT64;
using SizeT64I = SystemIntDefs<sizeof(void *)>::SizeT64I;

///////////////////////////////////////////////////////////////
//                   System Integer Type                     //
///////////////////////////////////////////////////////////////

template <SizeT32>
struct SystemIntTypeT {};

template <>
struct SystemIntTypeT<8U> {
    using NumberType  = SizeT64;
    using NumberTypeI = SizeT64I;
    using SizeType    = SizeT32;
};

template <>
struct SystemIntTypeT<4U> {
    using NumberType  = SizeT32;
    using NumberTypeI = SizeT32I;
    using SizeType    = SizeT32;
};

using SystemIntTypes = SystemIntTypeT<sizeof(void *)>;

#ifndef QENTEM_SIZE_T
#define QENTEM_SIZE_T SystemIntTypes::SizeType
#endif

using SizeT       = QENTEM_SIZE_T;
using SystemLong  = SystemIntTypes::NumberType;
using SystemLongI = SystemIntTypes::NumberTypeI;

///////////////////////////////////////////////////////////////
//                 Qentem Build Configuration                //
///////////////////////////////////////////////////////////////

struct QentemConfig {
    enum struct ArchitectureType : SizeT32 {
        Unknown,
        X86_32,
        X86_64,
        ARM32,
        ARM64,
        RISCV32,
        RISCV64,
        WASM,
        WASM32,
        WASM64
    };

    static constexpr SizeT32 DoublePrecision   = QENTEM_DOUBLE_PRECISION;
    static constexpr SizeT32 TemplatePrecision = QENTEM_TEMPLATE_PRECISION;
    static constexpr SizeT32 PointerSize       = sizeof(void *);

    static constexpr bool Has64BitPointers = (PointerSize == 8U);
#if defined(__wasm64__)
    static constexpr ArchitectureType TargetArchitecture = ArchitectureType::WASM64;
#elif defined(__wasm32__)
    static constexpr ArchitectureType TargetArchitecture = ArchitectureType::WASM32;
#elif defined(__wasm__) || defined(__wasm)
    static constexpr ArchitectureType TargetArchitecture = ArchitectureType::WASM;
#elif defined(__x86_64__) || defined(__amd64__) || defined(_M_X64)
    static constexpr ArchitectureType TargetArchitecture = ArchitectureType::X86_64;
#elif defined(__i386__) || defined(_M_IX86)
    static constexpr ArchitectureType TargetArchitecture = ArchitectureType::X86_32;
#elif defined(__aarch64__) || defined(__arm64__) || defined(_M_ARM64)
    static constexpr ArchitectureType TargetArchitecture = ArchitectureType::ARM64;
#elif defined(__arm__) || defined(_M_ARM)
    static constexpr ArchitectureType TargetArchitecture = ArchitectureType::ARM32;
#elif defined(__riscv) && defined(__riscv_xlen) && (__riscv_xlen == 64)
    static constexpr ArchitectureType TargetArchitecture = ArchitectureType::RISCV64;
#elif defined(__riscv) && defined(__riscv_xlen) && (__riscv_xlen == 32)
    static constexpr ArchitectureType TargetArchitecture = ArchitectureType::RISCV32;
#else
    static constexpr ArchitectureType TargetArchitecture = ArchitectureType::Unknown;
#endif

    static constexpr bool IsX86_64  = (TargetArchitecture == ArchitectureType::X86_64);
    static constexpr bool IsX86_32  = (TargetArchitecture == ArchitectureType::X86_32);
    static constexpr bool IsARM64   = (TargetArchitecture == ArchitectureType::ARM64);
    static constexpr bool IsARM32   = (TargetArchitecture == ArchitectureType::ARM32);
    static constexpr bool IsRISCV64 = (TargetArchitecture == ArchitectureType::RISCV64);
    static constexpr bool IsRISCV32 = (TargetArchitecture == ArchitectureType::RISCV32);

    static constexpr bool IsWASM =
        (TargetArchitecture == ArchitectureType::WASM || TargetArchitecture == ArchitectureType::WASM32 ||
         TargetArchitecture == ArchitectureType::WASM64);

    static constexpr bool IsWASM32 = (TargetArchitecture == ArchitectureType::WASM32);
    static constexpr bool IsWASM64 = (TargetArchitecture == ArchitectureType::WASM64);

    static constexpr const char *ArchitectureName = []() constexpr noexcept {
        switch (TargetArchitecture) {
            case ArchitectureType::X86_32:
                return "x86 (32-bit)";
            case ArchitectureType::X86_64:
                return "x86-64";
            case ArchitectureType::ARM32:
                return "ARM32";
            case ArchitectureType::ARM64:
                return "ARM64 (AArch64)";
            case ArchitectureType::RISCV32:
                return "RISC-V (32-bit)";
            case ArchitectureType::RISCV64:
                return "RISC-V (64-bit)";
            case ArchitectureType::WASM:
                return "WebAssembly";
            case ArchitectureType::WASM32:
                return "WebAssembly (32-bit)";
            case ArchitectureType::WASM64:
                return "WebAssembly (64-bit)";
            default:
                return "Unknown";
        }
    }();

    ///////////////////////////////////////////////////////////
    //                  Endianness Detection                 //
    ///////////////////////////////////////////////////////////

    // clang-format off
#ifndef QENTEM_BIG_ENDIAN
#    if defined(__BYTE_ORDER__) && defined(__ORDER_BIG_ENDIAN__)
#        if (__BYTE_ORDER__ == __ORDER_BIG_ENDIAN__)
#            define QENTEM_BIG_ENDIAN 1
#        else
#            define QENTEM_BIG_ENDIAN 0
#        endif
#    elif defined(_WIN32)
         // Supported Windows targets use little-endian byte order.
#        define QENTEM_BIG_ENDIAN 0
#    else
#        error "Unable to determine native byte order. Define QENTEM_BIG_ENDIAN."
#    endif
#endif
    // clang-format on

    static constexpr bool IsBigEndian = (QENTEM_BIG_ENDIAN != 0);

    ///////////////////////////////////////////////////////////
    //              Template Engine Behavior                 //
    ///////////////////////////////////////////////////////////

#ifndef QENTEM_AUTO_ESCAPE_HTML
#define QENTEM_AUTO_ESCAPE_HTML 1
#endif

#if defined(QENTEM_AUTO_ESCAPE_HTML) && (QENTEM_AUTO_ESCAPE_HTML == 1)
    static constexpr bool AutoEscapeHTML = true;
#else
    static constexpr bool AutoEscapeHTML = false;
#endif

    ///////////////////////////////////////////////////////////
    //                   SIMD Feature Flags                  //
    ///////////////////////////////////////////////////////////

#ifndef QENTEM_AVX2
#define QENTEM_AVX2 0
#endif

#ifndef QENTEM_SSE2
#define QENTEM_SSE2 0
#endif

#ifndef __AVX2__
#undef QENTEM_AVX2
#endif

#ifndef __SSE2__
#undef QENTEM_SSE2
#endif

#if (QENTEM_AVX2 == 1) || (QENTEM_SSE2 == 1) || (QENTEM_MSIMD128 == 1)
    static constexpr bool IsSIMDEnabled = true;
#define QENTEM_SIMD_ENABLED 1
#else
    static constexpr bool IsSIMDEnabled = false;
#undef QENTEM_SIMD_ENABLED
#endif
};

///////////////////////////////////////////////////////////////
//               Extended Floating Types (Optional)          //
///////////////////////////////////////////////////////////////

#if defined(QENTEM_ENABLE_BFLOAT_16)
using BFloatT16 = decltype(0.0BF16); // bfloat16_t, requires C++23
#endif

///////////////////////////////////////////////////////////////
//               Compiler attribute Macros                   //
///////////////////////////////////////////////////////////////
// clang-format off
#ifdef QENTEM_DEBUG
    #define QENTEM_INLINE

    #ifdef _MSC_VER
        #define QENTEM_NOINLINE
        #define QENTEM_FORCE_INLINE __forceinline
        #define QENTEM_MAYBE_UNUSED
    #else
        #define QENTEM_NOINLINE __attribute__((noinline))
        #define QENTEM_FORCE_INLINE __attribute__((always_inline))
        #define QENTEM_MAYBE_UNUSED __attribute__((unused))
    #endif
#else
    #ifdef _MSC_VER
        #define QENTEM_NOINLINE __declspec(noinline)
        #define QENTEM_INLINE __forceinline
        #define QENTEM_FORCE_INLINE __forceinline
        #define QENTEM_MAYBE_UNUSED
    #else
        #define QENTEM_NOINLINE __attribute__((noinline))
        #define QENTEM_INLINE __attribute__((always_inline))
        #define QENTEM_FORCE_INLINE __attribute__((always_inline))
        #define QENTEM_MAYBE_UNUSED __attribute__((unused))
    #endif
#endif
// clang-format on

} // namespace Qentem

#endif // QENTEM_COMMON_H
