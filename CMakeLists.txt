cmake_minimum_required(VERSION 3.10)

project(Qentem_Engine LANGUAGES CXX)

# Set C++ standard globally
set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

# Include path for headers
include_directories("Include")

# Enable CTest integration
enable_testing()

if(MSVC)
    add_compile_options(/W4)
else()
    add_compile_options(
        -Wall
        -fno-exceptions
        -flto=auto
        -fno-rtti
        -fno-threadsafe-statics
        -nostdlib++
    )
    option(ENABLE_COVERAGE "Enable Coverage for gcc/clang" FALSE)
    option(ENABLE_AVX2 "Enable AVX2" FALSE)
    option(ENABLE_SSE2 "Enable SSE2" TRUE)

    if (ENABLE_COVERAGE)
        add_compile_options(--coverage -g -O0)
   endif()

    if (ENABLE_AVX2)
        add_compile_options(-D QENTEM_AVX2)
    elseif(ENABLE_SSE2)
        add_compile_options(-D QENTEM_SSE2)
   endif()
endif()

# MemoryBlock
add_executable(MemoryBlockTest Tests/MemoryBlockTest.cpp)
add_test(NAME MemoryBlockTest COMMAND MemoryBlockTest)

if (ENABLE_COVERAGE)
    target_link_libraries(MemoryBlockTest --coverage)
endif()

# Reserver
add_executable(ReserverTest Tests/ReserverTest.cpp)
add_test(NAME ReserverTest COMMAND ReserverTest)

if (ENABLE_COVERAGE)
    target_link_libraries(ReserverTest --coverage)
endif()

# StringUtils
add_executable(StringUtilsTest Tests/StringUtilsTest.cpp)
add_test(NAME StringUtilsTest COMMAND StringUtilsTest)

if (ENABLE_COVERAGE)
    target_link_libraries(StringUtilsTest --coverage)
endif()

# String
add_executable(StringTest Tests/StringTest.cpp)
add_test(NAME StringTest COMMAND StringTest)

if (ENABLE_COVERAGE)
    target_link_libraries(StringTest --coverage)
endif()

# StringStream
add_executable(StringStreamTest Tests/StringStreamTest.cpp)
add_test(NAME StringStreamTest COMMAND StringStreamTest)

if (ENABLE_COVERAGE)
    target_link_libraries(StringStreamTest --coverage)
endif()

# Array
add_executable(ArrayTest Tests/ArrayTest.cpp)
add_test(NAME ArrayTest COMMAND ArrayTest)

if (ENABLE_COVERAGE)
    target_link_libraries(ArrayTest --coverage)
endif()

# QPool
add_executable(QPoolTest Tests/QPoolTest.cpp)
add_test(NAME QPoolTest COMMAND QPoolTest)

if (ENABLE_COVERAGE)
    target_link_libraries(QPoolTest --coverage)
endif()

# Deque
add_executable(DequeTest Tests/DequeTest.cpp)
add_test(NAME DequeTest COMMAND DequeTest)

if (ENABLE_COVERAGE)
    target_link_libraries(DequeTest --coverage)
endif()

# BigInt
add_executable(BigIntTest Tests/BigIntTest.cpp)
add_test(NAME BigIntTest COMMAND BigIntTest)

if (ENABLE_COVERAGE)
    target_link_libraries(BigIntTest --coverage)
endif()

# Digit
add_executable(DigitTest Tests/DigitTest.cpp)
add_test(NAME DigitTest COMMAND DigitTest)

if (ENABLE_COVERAGE)
    target_link_libraries(DigitTest --coverage)
endif()

# ToCharsHelper
add_executable(ToCharsHelperTest Tests/ToCharsHelperTest.cpp)
add_test(NAME ToCharsHelperTest COMMAND ToCharsHelperTest)

if (ENABLE_COVERAGE)
    target_link_libraries(ToCharsHelperTest --coverage)
endif()

# HArray
add_executable(HArrayTest Tests/HArrayTest.cpp)
add_test(NAME HArrayTest COMMAND HArrayTest)

if (ENABLE_COVERAGE)
    target_link_libraries(HArrayTest --coverage)
endif()

# HList
add_executable(HListTest Tests/HListTest.cpp)
add_test(NAME HListTest COMMAND HListTest)

if (ENABLE_COVERAGE)
    target_link_libraries(HListTest --coverage)
endif()

# Unicode
add_executable(UnicodeTest Tests/UnicodeTest.cpp)
add_test(NAME UnicodeTest COMMAND UnicodeTest)

if (ENABLE_COVERAGE)
    target_link_libraries(UnicodeTest --coverage)
endif()

# JSONUtils
add_executable(JSONUtilsTest Tests/JSONUtilsTest.cpp)
add_test(NAME JSONUtilsTest COMMAND JSONUtilsTest)

if (ENABLE_COVERAGE)
    target_link_libraries(JSONUtilsTest --coverage)
endif()

# Value
add_executable(ValueTest Tests/ValueTest.cpp)
add_test(NAME ValueTest COMMAND ValueTest)

if (ENABLE_COVERAGE)
    target_link_libraries(ValueTest --coverage)
endif()

# JSON
add_executable(JSONTest Tests/JSONTest.cpp)
add_test(NAME JSONTest COMMAND JSONTest)

if (ENABLE_COVERAGE)
    target_link_libraries(JSONTest --coverage)
endif()

# Evaluate
add_executable(EvaluateTest Tests/EvaluateTest.cpp)
add_test(NAME EvaluateTest COMMAND EvaluateTest)

if (ENABLE_COVERAGE)
    target_link_libraries(EvaluateTest --coverage)
endif()

# Template
add_executable(TemplateTest Tests/TemplateTest.cpp)
add_test(NAME TemplateTest COMMAND TemplateTest)

if (ENABLE_COVERAGE)
    target_link_libraries(TemplateTest --coverage)
endif()

# Template (Wide character)
add_executable(TemplateLTest Tests/TemplateLTest.cpp)
add_test(NAME TemplateLTest COMMAND TemplateLTest)

if (ENABLE_COVERAGE)
    target_link_libraries(TemplateLTest --coverage)
endif()

# Template (16bit character)
add_executable(TemplateUTest Tests/TemplateUTest.cpp)
add_test(NAME TemplateUTest COMMAND TemplateUTest)

if (ENABLE_COVERAGE)
    target_link_libraries(TemplateUTest --coverage)
endif()

# Encoding/Base64
add_executable(Base64Test Tests/Encoding/Base64Test.cpp)
add_test(NAME Base64Test COMMAND Base64Test)

if (ENABLE_COVERAGE)
    target_link_libraries(Base64Test --coverage)
 endif()
