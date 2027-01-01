#include <fstream>
#include <iostream>
#include <string>

#include "command_processor.hpp"

// Reads commands from the file given as an argument, or from the keyboard.
int main(int argc, char* argv[]) {
    std::ifstream file;
    if (argc > 1) {
        file.open(argv[1]);
        if (!file) {
            std::cerr << "Cannot open " << argv[1] << '\n';
            return 1;
        }
    }
    std::istream& input = argc > 1 ? file : std::cin;

    CommandProcessor processor;
    for (std::string line; std::getline(input, line);) {
        std::cout << processor.process(line) << std::flush;
    }
}
