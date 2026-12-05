/**
 * @file QConsole.hpp
 * @brief Lightweight buffered console output utility.
 *
 * This header defines Qentem::QConsole, a static console helper that provides
 * buffered text output, formatted value printing, optional ANSI color support,
 * and platform-specific stdout writing. Output is accumulated in an internal
 * buffer and flushed automatically when the buffer reaches a predefined size
 * or manually through Flush().
 *
 * Supported features include:
 * - Buffered console output.
 * - Formatted value printing through ToCharsHelper.
 * - ANSI terminal color sequences.
 * - Runtime output enable/disable control.
 * - Automatic buffer flushing during program shutdown.
 * - Platform-specific implementations for Windows, Linux, and POSIX systems.
 *
 * @copyright Copyright (c) 2026 Hani Ammar
 * @license MIT
 */

#ifndef QENTEM_CONSOLE_H
#define QENTEM_CONSOLE_H

#if defined(_WIN32)
#define NOMINMAX
#include <windows.h>
#elif defined(__linux__)
#include "Qentem/SystemCall.hpp"
#else
#include <unistd.h>
#include <errno.h>
#endif

#include "Qentem/ToCharsHelper.hpp"
#include "Qentem/LiteStream.hpp"

namespace Qentem {

struct QConsole {
    QConsole()                            = delete;
    ~QConsole()                           = delete;
    QConsole(QConsole &&)                 = delete;
    QConsole(const QConsole &)            = delete;
    QConsole &operator=(QConsole &&)      = delete;
    QConsole &operator=(const QConsole &) = delete;

    enum struct Color : SizeT8 { TitleColor, ErrorColor, PassColor, EndColor };

    QENTEM_NOINLINE static bool &IsColored() noexcept {
        return is_colored_;
    }

    QENTEM_NOINLINE static const char *GetColor(Color color) noexcept {
        if (IsColored()) {
            switch (color) {
                case Color::TitleColor:
                    return "\x1B[36m";
                case Color::ErrorColor:
                    return "\x1B[31m";
                case Color::PassColor:
                    return "\x1B[32m";
                case Color::EndColor:
                    return "\x1B[0m";
            }
        }

        return "";
    }

    template <typename... Values_T>
    QENTEM_NOINLINE static void Print(const Values_T &...values) {
        ToCharsHelper::Write(buffer_, values...);

        if (IsOutputEnabled() && (buffer_.Length() >= SizeT{512})) {
            flush();
        }
    }

    QENTEM_NOINLINE static void Write(char ch) noexcept {
        buffer_.Write(ch);

        if (IsOutputEnabled() && (buffer_.Length() >= SizeT{512})) {
            flush();
        }
    }

    QENTEM_NOINLINE static void Write(const char *data) noexcept {
        buffer_.Write(data, StringUtils::Count<char, SizeT32>(data));

        if (IsOutputEnabled() && (buffer_.Length() >= SizeT{512})) {
            flush();
        }
    }

    QENTEM_NOINLINE static void Write(const char *data, unsigned length) noexcept {
        buffer_.Write(data, length);

        if (IsOutputEnabled() && (buffer_.Length() >= SizeT{512})) {
            flush();
        }
    }

    QENTEM_NOINLINE static void Flush() noexcept {
        if (IsOutputEnabled() && (buffer_.Length() != 0)) {
            flush();
        }
    }

    QENTEM_NOINLINE static void Clear() noexcept {
        buffer_.Clear();
    }

    QENTEM_NOINLINE static void DisableOutput() noexcept {
        enable_output_ = false;
    }

    QENTEM_NOINLINE static void EnableOutput() noexcept {
        enable_output_ = true;
    }

    QENTEM_NOINLINE static bool IsOutputEnabled() noexcept {
        return enable_output_;
    }

    // QENTEM_NOINLINE static void SetDoubleFormat() noexcept {
    // }

    // QENTEM_NOINLINE static void ResetDoubleFormat() noexcept {
    // }

    QENTEM_NOINLINE static LiteStream &GetBuffer() noexcept {
        return buffer_;
    }

  private:
    QENTEM_NOINLINE static void writeAll(const char *data, SystemLong length) noexcept {
#if defined(_WIN32)
        const HANDLE     handle    = GetStdHandle(STD_OUTPUT_HANDLE);
        const SystemLong MAX_CHUNK = 0x7FFFFFFF;

        while (length != 0) {
            const DWORD chunk = static_cast<DWORD>((length > MAX_CHUNK) ? MAX_CHUNK : length);

            DWORD written = 0;

            if (!::WriteFile(handle, data, chunk, &written, nullptr) || (written == 0)) {
                return;
            }

            length -= static_cast<SystemLong>(written);
            data += written;
        }
#elif defined(__linux__)
        while (length != 0) {
            const SystemLongI written = SystemCall(__NR_write, 1, reinterpret_cast<SystemLongI>(data), length);

            if (written > 0) {
                length -= static_cast<SystemLong>(written);
                data += written;
                continue;
            }

            if ((written == -EINTR) || (written == -EAGAIN)) {
                continue; // retry
            }

            return;
        }
#else
        while (length != 0) {
            const SystemLongI written = ::write(1, data, length); // stdout

            if (written > 0) {
                length -= static_cast<SystemLong>(written);
                data += written;
                continue;
            }

            if ((written == -1) && ((errno == EINTR) || (errno == EAGAIN))) {
                continue; // retry
            }

            return;
        }
#endif
    }

    QENTEM_NOINLINE static void flush() noexcept {
        writeAll(buffer_.First(), static_cast<SystemLong>(buffer_.Length()));
        buffer_.Clear();
    }

    struct OnExit {
        OnExit() = default;

        ~OnExit() {
            Flush(); // flush buffer on exit;
        }
    };

    inline static LiteStream buffer_{32};

    inline static bool enable_output_{true};
    inline static bool is_colored_{true};

    inline static OnExit oe{};
};

} // namespace Qentem

#endif
