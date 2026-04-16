#include "Command.h"

#include "InterpreterExceptions.h"

#include <cctype>
#include <utility>
#include <vector>

Command::Command(CommandExecutionContext context) : context(std::move(context)) {
}

void Command::initializeArgumentsOnce() {
    if (!argumentsInitialized) {
        setArguments();
        argumentsInitialized = true;
    }
}

std::vector<std::string> Command::extractArguments() const {
    std::vector<std::string> args;
    args.clear();

    for (size_t i = 1; i < context.tokens.size(); ++i) {
        const Token &token = context.tokens[i];
        if (token.type == TokenType::Word || token.type == TokenType::Quoted) {
            args.push_back(token.text);
            continue;
        }

        throw CommandValidationException("Nedozvoljen token u argumentima komande", context.originalLine, token.start);
    }

    return args;
}

[[noreturn]] void Command::printError(const std::string &message) const {
    int position = -1;
    if (!context.tokens.empty()) {
        position = context.tokens.front().start;
    }

    throw CommandValidationException(message, context.originalLine, position);
}

[[noreturn]] void Command::printRuntimeError(const std::string &message) const {
    throw CommandValidationException(message);
}
