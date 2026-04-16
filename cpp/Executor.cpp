#include "Executor.h"

#include "Commands.h"
#include "ErrorSink.h"
#include "InputStream.h"
#include "InterpreterExceptions.h"
#include "OutputSink.h"

#include <cctype>
#include <fstream>
#include <memory>
#include <sstream>
#include <unordered_map>
#include <vector>

namespace {

static bool isAllowedCharacter(char ch) {
    const unsigned char uch = static_cast<unsigned char>(ch);
    if (std::isalnum(uch)) {
        return true;
    }

    switch (ch) {
        case ' ':
        case '\t':
        case '\r':
        case '"':
        case '|':
        case '<':
        case '>':
        case '-':
        case '_':
        case '.':
        case '/':
        case '\\':
        case ':':
            return true;
        default:
            return false;
    }
}

static std::vector<int> findInvalidCharacterPositions(const std::string &line) {
    bool inQuotes = false;
    std::vector<int> invalidPositions;

    for (int i = 0; i < static_cast<int>(line.size()); ++i) {
        if (line[i] == '"') {
            inQuotes = !inQuotes;
            continue;
        }

        if (inQuotes) {
            continue;
        }

        if (!isAllowedCharacter(line[i])) {
            invalidPositions.push_back(i);
        }
    }

    return invalidPositions;
}

static bool tokenHasOnlyLetters(const Token &token, int &position) {
    for (int i = 0; i < static_cast<int>(token.text.size()); ++i) {
        if (!std::isalpha(static_cast<unsigned char>(token.text[i]))) {
            position = token.start + i;
            return false;
        }
    }
    return true;
}

static bool toCommandType(const std::string &name, CommandType &commandType) {
    static const std::unordered_map<std::string, CommandType> commandMap = {
        {"echo", CommandType::Echo},
        {"prompt", CommandType::Prompt},
        {"time", CommandType::Time},
        {"date", CommandType::Date},
        {"touch", CommandType::Touch},
        {"truncate", CommandType::Truncate},
        {"rm", CommandType::Rm},
        {"wc", CommandType::Wc},
        {"tr", CommandType::Tr},
        {"head", CommandType::Head},
        {"batch", CommandType::Batch}
    };

    const auto it = commandMap.find(name);
    if (it == commandMap.end()) {
        return false;
    }

    commandType = it->second;
    return true;
}

struct SegmentPlan {
    std::vector<Token> commandTokens;
    bool hasInputRedirect = false;
    std::string inputFile;
    bool hasOutputRedirect = false;
    bool appendOutput = false;
    std::string outputFile;
};

struct CommandSemantics {
    bool hasInputStream = false;
    bool hasOutputStream = false;
    bool hasExplicitInputArgument = false;
};

static bool isTrWhatPrefixAt(const std::vector<Token> &args, std::size_t index) {
    if (index + 1 >= args.size()) {
        return false;
    }

    if (args[index].type != TokenType::Word || args[index].text != "-") {
        return false;
    }

    if (args[index + 1].type != TokenType::Quoted) {
        return false;
    }

    return args[index].end + 1 == args[index + 1].start;
}

static CommandSemantics resolveCommandSemantics(CommandType commandType, const std::vector<Token> &commandTokens) {
    CommandSemantics semantics;

    std::vector<Token> args;
    for (size_t i = 1; i < commandTokens.size(); ++i) {
        if (commandTokens[i].type == TokenType::Word || commandTokens[i].type == TokenType::Quoted) {
            args.push_back(commandTokens[i]);
        }
    }

    switch (commandType) {
        case CommandType::Echo:
            semantics.hasInputStream = true;
            semantics.hasOutputStream = true;
            semantics.hasExplicitInputArgument = !args.empty();
            break;
        case CommandType::Wc:
            semantics.hasInputStream = true;
            semantics.hasOutputStream = true;
            semantics.hasExplicitInputArgument = args.size() >= 2;
            break;
        case CommandType::Tr: {
            semantics.hasInputStream = true;
            semantics.hasOutputStream = true;
            bool hasInputArgument = false;
            if (!args.empty() && !isTrWhatPrefixAt(args, 0)) {
                hasInputArgument = true;
            }
            semantics.hasExplicitInputArgument = hasInputArgument;
            break;
        }
        case CommandType::Head:
            semantics.hasInputStream = true;
            semantics.hasOutputStream = true;
            semantics.hasExplicitInputArgument = args.size() >= 2;
            break;
        case CommandType::Time:
        case CommandType::Date:
            semantics.hasInputStream = false;
            semantics.hasOutputStream = true;
            break;
        case CommandType::Prompt:
        case CommandType::Touch:
        case CommandType::Truncate:
        case CommandType::Rm:
        case CommandType::Batch:
            semantics.hasInputStream = false;
            semantics.hasOutputStream = false;
            break;
    }

    return semantics;
}

static void dispatchCommand(
    CommandType commandType,
    const std::vector<Token> &tokens,
    const std::string &line,
    std::istream &input,
    OutputSink &output,
    ErrorSink &error
) {
    ConsoleInput inputAdapter(input);
    CommandExecutionContext context{inputAdapter, output, error, line, tokens};

    std::unique_ptr<Command> command;
    switch (commandType) {
        case CommandType::Echo:
            command.reset(createCommand(CommandType::Echo, context));
            break;
        case CommandType::Prompt:
            command.reset(createCommand(CommandType::Prompt, context));
            break;
        case CommandType::Time:
            command.reset(createCommand(CommandType::Time, context));
            break;
        case CommandType::Date:
            command.reset(createCommand(CommandType::Date, context));
            break;
        case CommandType::Touch:
            command.reset(createCommand(CommandType::Touch, context));
            break;
        case CommandType::Truncate:
            command.reset(createCommand(CommandType::Truncate, context));
            break;
        case CommandType::Rm:
            command.reset(createCommand(CommandType::Rm, context));
            break;
        case CommandType::Wc:
            command.reset(createCommand(CommandType::Wc, context));
            break;
        case CommandType::Tr:
            command.reset(createCommand(CommandType::Tr, context));
            break;
        case CommandType::Head:
            command.reset(createCommand(CommandType::Head, context));
            break;
        case CommandType::Batch:
            command.reset(createCommand(CommandType::Batch, context));
            break;
    }

    if (!command) {
        throw SemanticException("Greska pri izvrsavanju komande", line, tokens.empty() ? -1 : tokens.front().start);
    }

    command->execute();
}

static void splitSegments(const std::vector<Token> &tokens, std::vector<std::vector<Token>> &segments, const std::string &line) {
    segments.clear();
    std::vector<Token> current;

    for (const Token &token : tokens) {
        if (token.type == TokenType::Pipe) {
            if (current.empty()) {
                throw SyntaxException("Prazna komanda u cevovodu", line, token.start);
            }

            segments.push_back(current);
            current.clear();
            continue;
        }

        current.push_back(token);
    }

    if (current.empty()) {
        throw SyntaxException("Prazna komanda u cevovodu", line, tokens.back().end);
    }

    segments.push_back(current);
}

static void buildSegmentPlan(const std::vector<Token> &segment, SegmentPlan &plan, const std::string &line) {
    plan = {};

    for (size_t i = 0; i < segment.size(); ++i) {
        const Token &token = segment[i];
        if (token.type == TokenType::RedirectIn || token.type == TokenType::RedirectOut || token.type == TokenType::RedirectAppend) {
            if (i + 1 >= segment.size() || (segment[i + 1].type != TokenType::Word && segment[i + 1].type != TokenType::Quoted)) {
                throw SyntaxException("Nedostaje naziv fajla za redirekciju", line, token.start);
            }

            if (token.type == TokenType::RedirectIn) {
                if (plan.hasInputRedirect) {
                    throw SyntaxException("Ulazna redirekcija je vec zadata", line, token.start);
                }
                plan.hasInputRedirect = true;
                plan.inputFile = segment[i + 1].text;
            } else {
                if (plan.hasOutputRedirect) {
                    throw SyntaxException("Izlazna redirekcija je vec zadata", line, token.start);
                }
                plan.hasOutputRedirect = true;
                plan.appendOutput = token.type == TokenType::RedirectAppend;
                plan.outputFile = segment[i + 1].text;
            }

            ++i;
            continue;
        }

        plan.commandTokens.push_back(token);
    }

    if (plan.commandTokens.empty()) {
        throw SyntaxException("Nedostaje naziv komande", line, segment.front().start);
    }
}

} // namespace

Executor &Executor::getInstance() {
    static Executor instance;
    return instance;
}

void Executor::execute(const std::vector<Token> &tokens, const std::string &line, std::istream &input, std::ostream &output, std::ostream &error) {
    if (tokens.empty()) {
        return;
    }

    const std::vector<int> invalidPositions = findInvalidCharacterPositions(line);
    if (!invalidPositions.empty()) {
        throw InvalidCharactersException("unexpected characters:", line, invalidPositions);
    }

    std::vector<std::vector<Token>> segments;
    splitSegments(tokens, segments, line);

    std::string pipelineBuffer;
    ConsoleError errorSink(error);

    for (size_t segmentIndex = 0; segmentIndex < segments.size(); ++segmentIndex) {
        const bool isLastSegment = segmentIndex + 1 == segments.size();

        SegmentPlan plan;
        buildSegmentPlan(segments[segmentIndex], plan, line);

        const Token &commandToken = plan.commandTokens.front();
        if (commandToken.type != TokenType::Word) {
            throw SyntaxException("Prvi token mora biti naziv komande", line, commandToken.start);
        }

        int invalidNamePosition = -1;
        if (!tokenHasOnlyLetters(commandToken, invalidNamePosition)) {
            throw LexicalException("Neispravan naziv komande", line, invalidNamePosition);
        }

        CommandType commandType;
        if (!toCommandType(commandToken.text, commandType)) {
            throw SemanticException("Nepostojeca komanda", line, commandToken.start);
        }

        const CommandSemantics semantics = resolveCommandSemantics(commandType, plan.commandTokens);

        if (plan.hasInputRedirect && !semantics.hasInputStream) {
            throw SemanticException("Komanda ne podrzava ulazni tok", line, commandToken.start);
        }

        if (plan.hasInputRedirect && semantics.hasExplicitInputArgument) {
            throw SemanticException("Komanda sa argumentom za ulaz ne moze imati < redirekciju", line, commandToken.start);
        }

        if (segmentIndex > 0 && !semantics.hasInputStream) {
            throw SemanticException("Komanda bez ulaznog toka moze biti samo prva u cevovodu", line, commandToken.start);
        }

        if (segmentIndex > 0 && semantics.hasExplicitInputArgument) {
            throw SemanticException("Komanda u cevovodu ne sme definisati ulaz argumentom", line, commandToken.start);
        }

        if (!isLastSegment && !semantics.hasOutputStream) {
            throw SemanticException("Komanda bez izlaznog toka moze biti samo poslednja u cevovodu", line, commandToken.start);
        }

        if (segmentIndex > 0 && plan.hasInputRedirect) {
            throw SemanticException("Ulazna redirekcija nije dozvoljena u sredini cevovoda", line, commandToken.start);
        }

        if (!isLastSegment && plan.hasOutputRedirect) {
            throw SemanticException("Izlazna redirekcija je dozvoljena samo na kraju cevovoda", line, commandToken.start);
        }

        std::ifstream inputFile;
        std::istringstream pipelineInput;
        std::istream *segmentInput = &input;

        if (segmentIndex > 0) {
            pipelineInput.str(pipelineBuffer);
            segmentInput = &pipelineInput;
        }

        if (plan.hasInputRedirect) {
            inputFile.open(plan.inputFile);
            if (!inputFile.is_open()) {
                throw IoException("Ne mogu da otvorim ulazni fajl", line, commandToken.start);
            }
            segmentInput = &inputFile;
        }

        std::ostringstream pipelineOutput;
        std::unique_ptr<OutputSink> segmentOutput;

        if (!isLastSegment) {
            segmentOutput = std::make_unique<ConsoleOutput>(pipelineOutput);
        } else if (plan.hasOutputRedirect) {
            segmentOutput = std::make_unique<FileOutput>(plan.outputFile, plan.appendOutput);
            if (!segmentOutput->isValid()) {
                throw IoException(segmentOutput->errorMessage(), line, commandToken.start);
            }
        } else {
            segmentOutput = std::make_unique<ConsoleOutput>(output);
        }

        dispatchCommand(commandType, plan.commandTokens, line, *segmentInput, *segmentOutput, errorSink);

        if (!isLastSegment) {
            pipelineBuffer = pipelineOutput.str();
        }
    }
}
