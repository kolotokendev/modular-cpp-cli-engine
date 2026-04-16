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

static void printLexErrorPositions(
    const std::string &line,
    std::ostream &error,
    const std::string &message,
    const std::vector<int> &errorPositions
) {
    error << "Error - " << message << '\n';
    error << line << '\n';

    if (errorPositions.empty()) {
        return;
    }

    std::string markers(line.size(), ' ');
    int lastMarked = -1;
    for (int position : errorPositions) {
        if (position < 0 || position >= static_cast<int>(markers.size())) {
            continue;
        }

        markers[static_cast<std::size_t>(position)] = '^';
        if (position > lastMarked) {
            lastMarked = position;
        }
    }

    if (lastMarked >= 0) {
        error << markers.substr(0, static_cast<std::size_t>(lastMarked + 1)) << '\n';
    }
}

static void printSimpleError(std::ostream &error, const std::string &message) {
    error << "Error - " << message << '\n';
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
    } catch (const InvalidCharactersException &exception) {
        printLexErrorPositions(
            exception.getLine().empty() ? line : exception.getLine(),
            error,
            exception.what(),
            exception.getPositions()
        );
    } catch (const LexicalException &exception) {
        printLexError(
            exception.getLine().empty() ? line : exception.getLine(),
            error,
            exception.what(),
            exception.getPosition()
        );
    } catch (const SyntaxException &exception) {
        printLexError(
            exception.getLine().empty() ? line : exception.getLine(),
            error,
            exception.what(),
            exception.getPosition()
        );
    } catch (const SemanticException &exception) {
        printLexError(
            exception.getLine().empty() ? line : exception.getLine(),
            error,
            exception.what(),
            exception.getPosition()
        );
    } catch (const CommandValidationException &exception) {
        if (exception.getPosition() >= 0) {
            printLexError(
                exception.getLine().empty() ? line : exception.getLine(),
                error,
                exception.what(),
                exception.getPosition()
            );
        } else {
            printSimpleError(error, exception.what());
        }
    } catch (const IoException &exception) {
        printSimpleError(error, exception.what());
    } catch (const InterpreterException &exception) {
        printSimpleError(error, exception.what());
    } catch (const std::exception &exception) {
        printSimpleError(error, exception.what());
    }
}
