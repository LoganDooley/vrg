#include <vrg/error.h>
#include "check.h"

// STD Includes
#include <cstdio>
#include <cstdlib>

namespace {
    vrg::ErrorHandler g_errorHandler = nullptr;
}

namespace vrg {
    void SetErrorHandler(ErrorHandler handler) noexcept {
        g_errorHandler = handler;
    }

    namespace detail {
        void ReportError(const char* message) {
            if (g_errorHandler) {
                g_errorHandler(message);
            }

            std::fprintf(stderr, "vrg error: %s\n", message);
            std::abort();
        }
    }
}