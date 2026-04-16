#ifndef UNTITLED135_INTERPRETEREXCEPTIONS_H
#define UNTITLED135_INTERPRETEREXCEPTIONS_H

#include <stdexcept>
#include <string>
#include <vector>

class InterpreterException : public std::runtime_error {
public:
    InterpreterException(std::string message, std::string line = "", int position = -1)
        : std::runtime_error(std::move(message)), line(std::move(line)), position(position) {
    }

    const std::string &getLine() const {
        return line;
    }

    int getPosition() const {
        return position;
    }

private:
    std::string line;
    int position;
};

class LexicalException final : public InterpreterException {
public:
    using InterpreterException::InterpreterException;
};

class InvalidCharactersException final : public InterpreterException {
public:
    InvalidCharactersException(std::string message, std::string line, std::vector<int> positions)
        : InterpreterException(std::move(message), std::move(line), -1), positions(std::move(positions)) {
    }

    const std::vector<int> &getPositions() const {
        return positions;
    }

private:
    std::vector<int> positions;
};

class SyntaxException final : public InterpreterException {
public:
    using InterpreterException::InterpreterException;
};

class SemanticException final : public InterpreterException {
public:
    using InterpreterException::InterpreterException;
};

class CommandValidationException final : public InterpreterException {
public:
    using InterpreterException::InterpreterException;
};

class IoException final : public InterpreterException {
public:
    using InterpreterException::InterpreterException;
};

#endif //UNTITLED135_INTERPRETEREXCEPTIONS_H
