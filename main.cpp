#include "benchmark.h"

#include <exception>
#include <iostream>
#include <string>

int main(int argc, char* argv[]) {
    try {
        const bool quick = argc == 2 && std::string(argv[1]) == "--quick";
        if (argc != 1 && !quick) {
            std::cerr << "Usage: \"Cryptographic Operation Time Test.exe\" [--quick]\n";
            return 2;
        }

        return run_benchmark(quick ? 10 : 10'000, !quick);
    } catch (const std::exception& error) {
        std::cerr << "Fatal error: " << error.what() << '\n';
        return 1;
    }
}

