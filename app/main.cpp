// SPDX-License-Identifier: MIT
// Command-line entry point of the Highway Perception Viewer.
#include <iostream>
#include <string>

#include "hwp/version.hpp"

namespace {

void printUsage() {
    std::cout << "hwp_sim - Highway Perception Viewer\n\n"
                 "Usage: hwp_sim [options]\n"
                 "  -h, --help       Show this help\n"
                 "  -v, --version    Show the version\n";
}

}  // namespace

int main(int argc, char** argv) {
    for (int i = 1; i < argc; ++i) {
        const std::string arg = argv[i];
        if (arg == "-h" || arg == "--help") {
            printUsage();
            return 0;
        }
        if (arg == "-v" || arg == "--version") {
            std::cout << "hwp_sim " << hwp::version() << "\n";
            return 0;
        }
        std::cerr << "Unknown option: " << arg << "\n\n";
        printUsage();
        return 1;
    }

    std::cout << "hwp_sim " << hwp::version() << " - simulation not implemented yet\n";
    return 0;
}
