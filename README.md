[![Build status](https://ci.appveyor.com/api/projects/status/08uk7dxqw3vn3usi/branch/main?svg=true)](https://ci.appveyor.com/project/HaniAmmar/qentem-engine/branch/main)

<p align="center">
  <img src="./icon.png" width="335" alt="Qentem Engine logo"/>
</p>

# Qentem Engine

-   [Introduction](#introduction)
-   [Features](#features)
-   [Requirements](#requirements)
-   [Deprecation Notice (Windows)](#deprecation-notice-windows)
-   [Template Example](#template-example)
-   [JSON Example](#json-example)
-   [Documentation](#documentation)
-   [Live Testing](#live-testing)
-   [WebAssembly Module](#webassembly-module)
-   [Embedded / Microcontroller Support](#embedded--microcontroller-support)
-   [Memory Model](#memory-model)
-   [Tests](#tests)
-   [License](#license)

## Introduction

Qentem Engine is a lightweight, high-performance C++ library built around custom memory management, containers, Unicode string processing, numeric utilities, template rendering, and JSON parsing. It is STL-free, dependency-free, and designed for use across native backends, embedded systems, and frontend environments through WebAssembly.

## Features

### Core Runtime

-   Header-only and self-contained. No STL or third-party dependencies.
-   Custom memory reservation system (`Reserver`) for predictable, low-overhead dynamic allocation.
-   Exception-free design with deterministic control flow.
-   Thread-local allocator state: separate objects can be used on separate threads without locks. An object must be released on the thread that allocated it (see [Memory Model](#memory-model)).
-   Supports both little-endian and big-endian architectures.
-   Optional libc-free Linux execution path through direct system call abstractions.
-   Low memory footprint.

### Numeric System

-   Integer and floating-point parsing (FPU-free).
-   Floating-point to string conversion.
-   Arbitrary-precision integer support (BigInt).
-   Numeric formatting utilities.

### Containers

-   Custom hash table implementation designed for low allocation overhead.
-   Lightweight arrays, lists, and deque structures.
-   Cache-friendly data layouts for performance-sensitive workloads.

### Strings & Unicode

-   Native UTF-8, UTF-16, and UTF-32 support.
-   String views, mutable strings, and stream builders.
-   Unicode-aware string manipulation.
-   Encoding conversion utilities, including Base64.

### JSON

-   JSON parsing and serialization.
-   Value merging, sorting, and grouping.
-   Optional C-style comment support (`//`, `/* */`) through `JSON::ParseWithComments`.

### Template Rendering

-   Low-overhead rendering with automatic HTML escaping (`{var:...}`) and explicit raw output (`{raw:...}`).
-   Nested loops with sorting and grouping.
-   Conditional rendering, as `<if>` blocks and inline `{if ...}` tags.
-   Built-in sandboxed expression evaluator (`{math:...}`) supporting arithmetic, bitwise, comparison, and logical operations.
-   String templates with positional placeholders (`{svar:...}`).
-   Composable templates: `{st:template_id}` selects a sub-template at render time. Sub-templates render directly into the same output stream as their parent, with no intermediate string, share the parent's render data, keep independent loop state, and can nest.
-   Per-render sub-template availability: supply only the templates the current rendering path may need.

See the [template guide](./Documentation/Template.md) for every tag.

## Requirements

-   A C++17 or later compiler.

The continuous-integration build compiles and runs the test suite on Linux x64 (g++), macOS (clang++), and Windows x64 and x86 (Visual Studio 2022 and 2019, through CMake). The Linux build uses `-fno-exceptions -fno-rtti`, so neither exceptions nor RTTI are required.

## Deprecation Notice (Windows)

Windows support is deprecated and will be discontinued in a future release. Future development will target POSIX-compliant systems.

## Template Example

Save the code as `main.cpp`, then build and run it. There is no library to link:

```shell
c++ -std=c++17 -I ./Include main.cpp -o main && ./main
```

```cpp
#include "Qentem/JSON.hpp"
#include "Qentem/Template.hpp"

#include <iostream>

using Qentem::StringStream;
using Qentem::Template;
using Qentem::Value;
using Qentem::JSON;

int main() {
    Value<char> value = JSON::Parse(R"(
[
    {
        "major": "Computer Science",
        "students": [
            { "Name": "Student1", "GPA": 3.2 },
            { "Name": "Student2", "GPA": 3.8 },
            { "Name": "Student3", "GPA": 2.8 }
        ]
    },
    {
        "major": "Math",
        "students": [
            { "Name": "Student4", "GPA": 3.0 },
            { "Name": "Student5", "GPA": 2.5 },
            { "Name": "Student6", "GPA": 2.4 }
        ]
    }
]
    )");

    const char *content = R"(
<html>

<body>
    <div>
        <h2>Students' list:</h2>
        <loop value="department_val">
            <h3>Major: {var:department_val[major]}</h3>
            <ul>
            <loop set="department_val[students]" value="student_val">
                <li>
                    <span>Name: {var:student_val[Name]}</span>
                    <span>
                        GPA: {var:student_val[GPA]}
                        <if case="{var:student_val[GPA]} < 2.5"> (Inform adviser!)
                        <else if case="{var:student_val[GPA]} >= 3.5"> (President's List!)
                        <else if case="{var:student_val[GPA]} >= 3.0"> (Dean's List!)
                        </if>
                    </span>
                </li>
            </loop>
            </ul>
        </loop>
    </div>
</body>

</html>
)";

    StringStream<char> stream;

    Template::Render(content, value, stream);
    std::cout << stream << '\n';
}
```

The rendered page displays the following text, with whitespace trimmed:

```txt
Major: Computer Science
    Name: Student1   GPA: 3.2   (Dean's List!)
    Name: Student2   GPA: 3.8   (President's List!)
    Name: Student3   GPA: 2.8
Major: Math
    Name: Student4   GPA: 3     (Dean's List!)
    Name: Student5   GPA: 2.5
    Name: Student6   GPA: 2.4   (Inform adviser!)
```

_Note_: the template does not have to be HTML. `3.0` renders as `3` because trailing fractional zeros are dropped.

_Note_: `<iostream>` is used here only to print the result. For an STL-free alternative, include `Qentem/QConsole.hpp` and call `Qentem::QConsole::Print(stream, '\n');` instead.

## JSON Example

Values print as compact JSON, with no whitespace.

```cpp
#include "Qentem/JSON.hpp"

#include <iostream>

using Value = Qentem::Value<char>;
using Qentem::JSON;

int main() {
    Value abc = JSON::Parse(R"(["A","B","C"])");

    Value v_arr; // To be used as an array.

    v_arr += 0;
    v_arr[1] = 10;
    v_arr += nullptr;
    v_arr += true;
    v_arr += false;

    v_arr[0] = "text"; // Overwrite

    v_arr += abc; // Add sub-array as it is.

    // Unpack all the values and merge them into v_arr.
    v_arr.Merge(JSON::Parse(R"([100,200,300])"));

    std::cout << v_arr << '\n';
    // Output: ["text",10,null,true,false,["A","B","C"],100,200,300]

    ///////////////////////////////////////////

    Value v_obj; // To be used as an object.

    v_obj["key0"] = 0;
    v_obj["key1"] = 10;
    v_obj["key2"] = nullptr;
    v_obj["key3"] = true;
    v_obj["key4"] = false;
    v_obj["key5"] = nullptr;

    v_obj["key6"] = abc; // Add sub-array

    // Replace any value with the same key, or add it if it does not exist.
    v_obj += JSON::Parse(R"({"key0": "text", "key4": true, "key5": 500, "key7": [1,2,3,4], "key8": null})");

    std::cout << v_obj << '\n';
    // Output: {"key0":"text","key1":10,"key2":null,"key3":true,"key4":true,"key5":500,"key6":["A","B","C"],"key7":[1,2,3,4],"key8":null}

    ///////////////////////////////////////////

    // Sorting

    v_arr.Reset();

    v_arr += 4;
    v_arr += 1;
    v_arr += 3;
    v_arr += 5;
    v_arr += 2;
    v_arr += 7;
    v_arr += 6;

    v_arr.Sort(); // Ascending

    std::cout << v_arr << '\n';
    // Output: [1,2,3,4,5,6,7]

    v_arr.Sort(false); // Descending

    std::cout << v_arr << '\n';
    // Output: [7,6,5,4,3,2,1]

    ///////////////////////////////////////////

    // Grouping

    v_arr = JSON::Parse(
        R"([
            {"year":2019,"month":4},
            {"year":2020,"month":5},
            {"year":2017,"month":1},
            {"year":2020,"month":6},
            {"year":2018,"month":2},
            {"year":2020,"month":7},
            {"year":2018,"month":3}])");

    Value v_arr2;
    if (v_arr.GroupBy(v_arr2, "year")) {
        v_arr2.Sort();
        std::cout << v_arr2 << '\n';
    }

    // Output: {"2017":[{"month":1}],"2018":[{"month":2},{"month":3}],"2019":[{"month":4}],"2020":[{"month":5},{"month":6},{"month":7}]}
}
```

## Documentation

-   [Template engine guide](./Documentation/Template.md): every tag, sub-templates, number formatting, and page composition.
-   [Examples](./Examples): runnable programs for [templates](./Examples/Template), [JSON](./Examples/JSON), and [BigInt](./Examples/BigInt).

## Live Testing

Test templates directly in your browser: [JQen Tool Live Demo](https://haniammar.github.io/JQen-Tool).

## WebAssembly Module

-   [JQen](https://github.com/HaniAmmar/JQen) - Browser-focused WebAssembly template engine built on Qentem Engine.

## Embedded / Microcontroller Support

Qentem Engine’s modular, STL-free design makes it well-suited for embedded systems and microcontrollers with limited memory and no operating system. Core components, including template rendering, JSON parsing, custom containers, and the internal memory system, have been validated on platforms such as the ESP32 and can operate in bare-metal or Arduino-style C++ environments.

The engine does not require exceptions or OS threading APIs for its normal operation. Its allocator uses independent thread-local state, avoiding locks in the normal allocation and release paths.

Memory usage can be tuned at compile time through `QENTEM_RESERVER_BLOCK_SIZE`, which defines the block size used by the internal allocator (`Reserver`). The default is 256 KiB. This allows applications to adapt the engine to tight memory budgets while preserving predictable allocation behavior.

On bare-metal platforms where native memory management is unavailable, the host environment must provide a suitable memory allocation implementation (see `SystemMemory.hpp`).

> _Note_: Qentem Engine does not provide file-system or embedded-device I/O drivers. Platform-specific I/O integration, such as UART or USB, is expected to be supplied by the host application.

## Memory Model

Qentem uses a custom memory reservation system (`Reserver`) designed for predictable, low-overhead allocation and efficient memory reuse.

### Key characteristics

-   Block-based allocation with no per-allocation metadata stored in user memory.
-   Bitfield-backed first-fit region tracking for fast allocation and reclamation.
-   Thread-local allocator instances to eliminate contention during normal operation.
-   Automatic reuse of freed regions and release of unused blocks when appropriate.
-   Support for custom allocation alignment beyond the allocator's default alignment.
-   Optional allocation diagnostics through `MemoryRecord`.

### Threading model

Each thread owns an independent `ReserverCore` instance through thread-local storage. Allocations and releases are expected to occur on the same thread that owns the allocator instance, so an object should be released on the thread that allocated it. Because no shared allocator state exists between threads, normal allocation paths require no locks or synchronization.

This design favors high-throughput workloads by keeping allocation state local to the executing thread while minimizing allocator contention and cache traffic.

`QConsole`, the optional console output helper, is the exception: its output buffer is a process-wide static with no locking, so call it from one thread at a time.

## Tests

-   gcc/clang

    ```shell
    mkdir -p Build
    c++ -std=c++17 -I ./Include ./Tests/Test.cpp -o ./Build/QTest.bin
    ```
    **Note:** When compiling for 32-bit targets, `-fomit-frame-pointer` may be required to avoid register constraint errors in inline assembly. Add it to the compiler flags when needed.

-   make

    ```shell
    make test
    ```

-   cmake

    ```shell
    mkdir -p Build
    cd Build
    cmake ..
    cmake --build .
    ctest -C Debug
    ```

## License

MIT License. See the [LICENSE](LICENSE) file for details.
