/// @file Assertions.hpp
/// @brief Keep rejection tests precise about both the exception and the diagnostic.
#pragma once

#include "tester.hpp"

#include <stdexcept>
#include <utility>

template <class E = std::exception, class F>
bool rejected(F &&f, std::string_view message = {}) {
    try {
        std::forward<F>(f)();
    } catch (const E &e) {
        return std::string_view(e.what()).find(message) != std::string_view::npos;
    }
    return false;
}
