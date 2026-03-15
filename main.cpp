#include <iostream>
#include <limits>

#include "LexicAnalysis.h"
#include "PromptState.h"

int main() {
    constexpr std::streamsize MAX_LINE_LENGTH = 512;
    char line[MAX_LINE_LENGTH + 1];
    bool isFirstPrompt = true;

    while (true) {
        if (!isFirstPrompt) {
            std::cout << '\n';
        }
        std::cout << PromptState::getInstance().getPrompt() << ' ';
        std::cout.flush();
        isFirstPrompt = false;
        std::cin.getline(line, MAX_LINE_LENGTH + 1);

        if (std::cin.good()) {
            LexicAnalysis::parseLine(line);
            continue;
        }

        if (std::cin.eof()) {
            if (!std::cin.fail() && std::cin.gcount() > 0) {
                LexicAnalysis::parseLine(line);
            }
            break;
        }

        if (std::cin.fail()) {
            LexicAnalysis::parseLine(line);
            std::cin.clear();
            std::cin.ignore((std::numeric_limits<std::streamsize>::max)(), '\n');
        }
    }

    return 0;
}
