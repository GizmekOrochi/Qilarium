/// @file main.cpp
/// @brief Select tests by source path or suite name, independently of registration order.
#include "tester.hpp"

int main(int argc, char** argv) {
    bool list = argc > 1 && std::string_view(argv[1]) == "--list";
    int index = list ? 2 : 1;
    if (argc > index + 1) {
        std::cerr << "Usage: bin/tests [--list] [path-or-name]\n";
        return 2;
    }
    return tester::run_all_tests(argc > index ? argv[index] : "", list);
}
