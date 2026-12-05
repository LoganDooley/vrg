#pragma once

namespace vrg::detail {
    [[noreturn]] void ReportError(const char* message);

    inline void Check(bool condition, const char* message) {
        if (!condition) {
            ReportError(message);
        }
    }
}