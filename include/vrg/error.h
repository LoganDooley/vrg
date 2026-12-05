#pragma once

namespace vrg {
    // When vrg detects a programming error this will be called
    // The handler could throw or log. If it returns, vrg
    // will print the message and abort.
    using ErrorHandler = void(*)(const char* message);

    void SetErrorHandler(ErrorHandler handler) noexcept;
}