#include "Command.h"

#include <cctype>
#include <utility>
#include <vector>

Command::Command(CommandExecutionContext context) : context(std::move(context)) {
}

bool Command::extractArguments(std::vector<std::string> &args, int &errorPosition, std::string &errorMessage) const {
    args.clear();

    for (size_t i = 1; i < context.tokens.size(); ++i) {
        const Token &token = context.tokens[i];
        if (token.type == TokenType::Word || token.type == TokenType::Quoted) {
            args.push_back(token.text);
            continue;
        }

        errorPosition = token.start;
        errorMessage = "Nedozvoljen token u argumentima komande";
        return false;
    }

    errorPosition = -1;
    errorMessage.clear();
    return true;
}

void Command::printError(const std::string &message) const {
    context.error.stream() << "Error - " << message << '\n';
}
