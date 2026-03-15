#include "LexicAnalysis.h"

#include "Executor.h"

namespace {

static bool isWhite(char ch) {
    return ch == ' ' || ch == '\t' || ch == '\r';
}

static void printLexError(const std::string &line, std::ostream &error, const LexResult &lexResult) {
    error << "Error - " << lexResult.errorMessage;
    if (lexResult.errorPosition >= 0) {
        error << " (pozicija " << (lexResult.errorPosition + 1) << ")";
    }
    error << '\n';
    error << line << '\n';
    if (lexResult.errorPosition >= 0) {
        for (int i = 0; i < lexResult.errorPosition; ++i) {
            error << ' ';
        }
        error << "^\n";
    }
}

} // namespace

LexResult LexicAnalysis::tokenize(const std::string &line) {
    LexResult result;

    int index = 0;
    const int n = static_cast<int>(line.size());

    while (index < n) {
        if (isWhite(line[index])) {
            ++index;
            continue;
        }

        if (line[index] == '|') {
            result.tokens.push_back({TokenType::Pipe, "|", index, index});
            ++index;
            continue;
        }

        if (line[index] == '<') {
            result.tokens.push_back({TokenType::RedirectIn, "<", index, index});
            ++index;
            continue;
        }

        if (line[index] == '>') {
            if (index + 1 < n && line[index + 1] == '>') {
                result.tokens.push_back({TokenType::RedirectAppend, ">>", index, index + 1});
                index += 2;
            } else {
                result.tokens.push_back({TokenType::RedirectOut, ">", index, index});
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
                result.ok = false;
                result.errorPosition = start;
                result.errorMessage = "Nedostaje zatvarajuci navodnik";
                return result;
            }

            result.tokens.push_back({TokenType::Quoted, text, start, index});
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
            result.ok = false;
            result.errorPosition = start;
            result.errorMessage = "Neocekivan znak";
            return result;
        }

        result.tokens.push_back({TokenType::Word, text, start, index - 1});
    }

    return result;
}

void LexicAnalysis::parseLine(const std::string &line) {
    parseLine(line, std::cin, std::cout, std::cerr);
}

void LexicAnalysis::parseLine(const std::string &line, std::istream &input, std::ostream &output, std::ostream &error) {
    LexResult lexResult = tokenize(line);
    if (!lexResult.ok) {
        printLexError(line, error, lexResult);
        return;
    }

    Executor::getInstance().execute(lexResult.tokens, line, input, output, error);
}
