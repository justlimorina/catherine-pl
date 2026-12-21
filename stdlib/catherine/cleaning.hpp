#pragma once

#include <cstdlib>
#include <iostream>

namespace catherine::cleaning {

inline void cls() {
    std::cout << "\033[2J\033[H" << std::flush;
}

[[noreturn]] inline void end(int code = 0) {
    std::exit(code);
}

} // namespace catherine::cleaning
