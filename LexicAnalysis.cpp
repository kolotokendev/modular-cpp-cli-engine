#include "LexicAnalysis.h"

#include "Executor.h"
#include "InterpreterExceptions.h"

namespace {

static bool isWhite(char ch) {
    return ch == ' ' || ch == '\t' || ch == '\r';
}

static void printLexError(const std::string &line, std::ostream &error, const std::string &message, int errorPosition) {
    error << "Error - " << message;
    if (errorPosition >= 0) {
        error << " (pozicija " << (errorPosition + 1) << ")";
    }
    error << '\n';
    error << line << '\n';
    if (errorPosition >= 0) {
        for (int i = 0; i < errorPosition; ++i) {
            error << ' ';
        }
        error << "^\n";
    }
}

} // namespace

std::vector<Token> LexicAnalysis::tokenize(const std::string &line) {
    std::vector<Token> tokens;

    int index = 0;
    const int n = static_cast<int>(line.size());

    while (index < n) {
        if (isWhite(line[index])) {
            ++index;
            continue;
        }

        if (line[index] == '|') {
            tokens.push_back({TokenType::Pipe, "|", index, index});
            ++index;
            continue;
        }

        if (line[index] == '<') {
            tokens.push_back({TokenType::RedirectIn, "<", index, index});
            ++index;
            continue;
        }

        if (line[index] == '>') {
            if (index + 1 < n && line[index + 1] == '>') {
                tokens.push_back({TokenType::RedirectAppend, ">>", index, index + 1});
                index += 2;
            } else {
                tokens.push_back({TokenType::RedirectOut, ">", index, index});
                ++index;
            }
            continue;
        }

        if (line[index] == '"') {
            const int start = index;
            ++index;

            std::string text;
            bool closed = false;
            while (index < n) {
                if (line[index] == '"') {
                    closed = true;
                    break;
                }

                text.push_back(line[index]);
                ++index;
            }

            if (!closed) {
                throw LexicalException("Nedostaje zatvarajuci navodnik", line, start);
            }

            tokens.push_back({TokenType::Quoted, text, start, index});
            ++index;
            continue;
        }

        const int start = index;
        std::string text;
        while (index < n && !isWhite(line[index]) && line[index] != '|' && line[index] != '<' && line[index] != '>' && line[index] != '"') {
            text.push_back(line[index]);
            ++index;
        }

        if (text.empty()) {
            throw LexicalException("Neocekivan znak", line, start);
        }

        tokens.push_back({TokenType::Word, text, start, index - 1});
    }

    return tokens;
}

void LexicAnalysis::parseLine(const std::string &line) {
    parseLine(line, std::cin, std::cout, std::cerr);
}

void LexicAnalysis::parseLine(const std::string &line, std::istream &input, std::ostream &output, std::ostream &error) {
    try {
        std::vector<Token> tokens = tokenize(line);
        Executor::getInstance().execute(tokens, line, input, output, error);
    } catch (const InterpreterException &exception) {
        printLexError(
            exception.getLine().empty() ? line : exception.getLine(),
            error,
            exception.what(),
            exception.getPosition()
        );
    } catch (const std::exception &exception) {
        printLexError(line, error, exception.what(), -1);
    }
}
