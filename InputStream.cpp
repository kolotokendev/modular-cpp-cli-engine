#include "InputStream.h"

#include <utility>

ConsoleInput::ConsoleInput(std::istream &input) : input(input) {
}

std::istream *ConsoleInput::underlyingIStream() {
    return &input;
}

bool ConsoleInput::hasMore() {
    if (input.eof()) {
        return false;
    }

    if (input.fail()) {
        return false;
    }

    const int next = input.peek();
    return next != std::char_traits<char>::eof();
}

bool ConsoleInput::getChar(char &ch) {
    return static_cast<bool>(input.get(ch));
}

bool ConsoleInput::readAll(std::string &output, std::string &errorMessage) {
    output.clear();

    char ch;
    while (hasMore()) {
        if (!getChar(ch)) {
            break;
        }
        output.push_back(ch);
    }

    if (!input.eof() && input.fail()) {
        errorMessage = "Greska pri citanju ulaza";
        return false;
    }

    if (input.eof()) {
        input.clear();
    }

    errorMessage.clear();
    return true;
}

FileInput::FileInput(std::string fileName) : fileName(std::move(fileName)), file(this->fileName) {
}

bool FileInput::hasMore() {
    if (!file.is_open()) {
        return false;
    }

    if (file.eof()) {
        return false;
    }

    if (file.fail()) {
        return false;
    }

    const int next = file.peek();
    return next != std::char_traits<char>::eof();
}

bool FileInput::getChar(char &ch) {
    if (!file.is_open()) {
        return false;
    }

    return static_cast<bool>(file.get(ch));
}

bool FileInput::readAll(std::string &output, std::string &errorMessage) {
    if (!file.is_open()) {
        errorMessage = "Ne mogu da otvorim ulazni fajl";
        return false;
    }

    output.clear();
    char ch;
    while (hasMore()) {
        if (!getChar(ch)) {
            break;
        }
        output.push_back(ch);
    }

    if (!file.eof() && file.fail()) {
        errorMessage = "Greska pri citanju ulaznog fajla";
        return false;
    }

    errorMessage.clear();
    return true;
}

StringInput::StringInput(std::string content) : content(std::move(content)) {
}

bool StringInput::hasMore() {
    return position < content.size();
}

bool StringInput::getChar(char &ch) {
    if (!hasMore()) {
        return false;
    }

    ch = content[position];
    ++position;
    return true;
}

bool StringInput::readAll(std::string &output, std::string &errorMessage) {
    output.clear();

    char ch;
    while (hasMore()) {
        if (!getChar(ch)) {
            break;
        }
        output.push_back(ch);
    }

    errorMessage.clear();
    return true;
}

std::unique_ptr<InputStream> createInputStream(InputMode mode, std::istream &consoleInput, const std::string &source) {
    switch (mode) {
        case InputMode::Console:
            return std::make_unique<ConsoleInput>(consoleInput);
        case InputMode::File:
            return std::make_unique<FileInput>(source);
        case InputMode::String:
            return std::make_unique<StringInput>(source);
    }

    return nullptr;
}
