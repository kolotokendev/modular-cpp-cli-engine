#include "Executor.h"

#include "Commands.h"
#include "ErrorSink.h"
#include "InputStream.h"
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

static int findFirstInvalidCharacterPosition(const std::string &line) {
    bool inQuotes = false;

    for (int i = 0; i < static_cast<int>(line.size()); ++i) {
        if (line[i] == '"') {
            inQuotes = !inQuotes;
            continue;
        }

        if (inQuotes) {
            continue;
        }

        if (!isAllowedCharacter(line[i])) {
            return i;
        }
    }
    return -1;
}

static void printError(std::ostream &error, const std::string &line, const std::string &message, int position) {
    error << "Error - " << message;
    if (position >= 0) {
        error << " (pozicija " << (position + 1) << ")";
    }
    error << '\n';
    error << line << '\n';
    if (position >= 0) {
        for (int i = 0; i < position; ++i) {
            error << ' ';
        }
        error << "^\n";
    }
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

static bool dispatchCommand(
    CommandType commandType,
    const std::vector<Token> &tokens,
    const std::string &line,
    std::istream &input,
    OutputSink &output,
    ErrorSink &error
) {
    ConsoleInput inputAdapter(input);
    CommandExecutionContext context{inputAdapter, output, error, line, tokens};

    switch (commandType) {
        case CommandType::Echo: {
            Command *command = createCommand(CommandType::Echo, context);
            command->execute();
            delete command;
            return true;
        }
        case CommandType::Prompt: {
            Command *command = createCommand(CommandType::Prompt, context);
            command->execute();
            delete command;
            return true;
        }
        case CommandType::Time: {
            Command *command = createCommand(CommandType::Time, context);
            command->execute();
            delete command;
            return true;
        }
        case CommandType::Date: {
            Command *command = createCommand(CommandType::Date, context);
            command->execute();
            delete command;
            return true;
        }
        case CommandType::Touch: {
            Command *command = createCommand(CommandType::Touch, context);
            command->execute();
            delete command;
            return true;
        }
        case CommandType::Truncate: {
            Command *command = createCommand(CommandType::Truncate, context);
            command->execute();
            delete command;
            return true;
        }
        case CommandType::Rm: {
            Command *command = createCommand(CommandType::Rm, context);
            command->execute();
            delete command;
            return true;
        }
        case CommandType::Wc: {
            Command *command = createCommand(CommandType::Wc, context);
            command->execute();
            delete command;
            return true;
        }
        case CommandType::Tr: {
            Command *command = createCommand(CommandType::Tr, context);
            command->execute();
            delete command;
            return true;
        }
        case CommandType::Head: {
            Command *command = createCommand(CommandType::Head, context);
            command->execute();
            delete command;
            return true;
        }
        case CommandType::Batch: {
            Command *command = createCommand(CommandType::Batch, context);
            command->execute();
            delete command;
            return true;
        }
    }

    return false;
}

static bool splitSegments(const std::vector<Token> &tokens, std::vector<std::vector<Token>> &segments, std::ostream &error, const std::string &line) {
    segments.clear();
    std::vector<Token> current;

    for (const Token &token : tokens) {
        if (token.type == TokenType::Pipe) {
            if (current.empty()) {
                printError(error, line, "Prazna komanda u cevovodu", token.start);
                return false;
            }

            segments.push_back(current);
            current.clear();
            continue;
        }

        current.push_back(token);
    }

    if (current.empty()) {
        printError(error, line, "Prazna komanda u cevovodu", tokens.back().end);
        return false;
    }

    segments.push_back(current);
    return true;
}

static bool buildSegmentPlan(const std::vector<Token> &segment, SegmentPlan &plan, std::ostream &error, const std::string &line) {
    plan = {};

    for (size_t i = 0; i < segment.size(); ++i) {
        const Token &token = segment[i];
        if (token.type == TokenType::RedirectIn || token.type == TokenType::RedirectOut || token.type == TokenType::RedirectAppend) {
            if (i + 1 >= segment.size() || (segment[i + 1].type != TokenType::Word && segment[i + 1].type != TokenType::Quoted)) {
                printError(error, line, "Nedostaje naziv fajla za redirekciju", token.start);
                return false;
            }

            if (token.type == TokenType::RedirectIn) {
                if (plan.hasInputRedirect) {
                    printError(error, line, "Ulazna redirekcija je vec zadata", token.start);
                    return false;
                }
                plan.hasInputRedirect = true;
                plan.inputFile = segment[i + 1].text;
            } else {
                if (plan.hasOutputRedirect) {
                    printError(error, line, "Izlazna redirekcija je vec zadata", token.start);
                    return false;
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
        printError(error, line, "Nedostaje naziv komande", segment.front().start);
        return false;
    }

    return true;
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

    const int invalidPosition = findFirstInvalidCharacterPosition(line);
    if (invalidPosition >= 0) {
        printError(error, line, "Nedozvoljen znak", invalidPosition);
        return;
    }

    std::vector<std::vector<Token>> segments;
    if (!splitSegments(tokens, segments, error, line)) {
        return;
    }

    std::string pipelineBuffer;
    ConsoleError errorSink(error);

    for (size_t segmentIndex = 0; segmentIndex < segments.size(); ++segmentIndex) {
        const bool isLastSegment = segmentIndex + 1 == segments.size();

        SegmentPlan plan;
        if (!buildSegmentPlan(segments[segmentIndex], plan, error, line)) {
            return;
        }

        const Token &commandToken = plan.commandTokens.front();
        if (commandToken.type != TokenType::Word) {
            printError(error, line, "Prvi token mora biti naziv komande", commandToken.start);
            return;
        }

        int invalidNamePosition = -1;
        if (!tokenHasOnlyLetters(commandToken, invalidNamePosition)) {
            printError(error, line, "Neispravan naziv komande", invalidNamePosition);
            return;
        }

        CommandType commandType;
        if (!toCommandType(commandToken.text, commandType)) {
            printError(error, line, "Nepostojeca komanda", commandToken.start);
            return;
        }

        const CommandSemantics semantics = resolveCommandSemantics(commandType, plan.commandTokens);

        if (plan.hasInputRedirect && !semantics.hasInputStream) {
            printError(error, line, "Komanda ne podrzava ulazni tok", commandToken.start);
            return;
        }

        if (plan.hasInputRedirect && semantics.hasExplicitInputArgument) {
            printError(error, line, "Komanda sa argumentom za ulaz ne moze imati < redirekciju", commandToken.start);
            return;
        }

        if (segmentIndex > 0 && !semantics.hasInputStream) {
            printError(error, line, "Komanda bez ulaznog toka moze biti samo prva u cevovodu", commandToken.start);
            return;
        }

        if (segmentIndex > 0 && semantics.hasExplicitInputArgument) {
            printError(error, line, "Komanda u cevovodu ne sme definisati ulaz argumentom", commandToken.start);
            return;
        }

        if (!isLastSegment && !semantics.hasOutputStream) {
            printError(error, line, "Komanda bez izlaznog toka moze biti samo poslednja u cevovodu", commandToken.start);
            return;
        }

        if (segmentIndex > 0 && plan.hasInputRedirect) {
            printError(error, line, "Ulazna redirekcija nije dozvoljena u sredini cevovoda", commandToken.start);
            return;
        }

        if (!isLastSegment && plan.hasOutputRedirect) {
            printError(error, line, "Izlazna redirekcija je dozvoljena samo na kraju cevovoda", commandToken.start);
            return;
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
                printError(error, line, "Ne mogu da otvorim ulazni fajl", commandToken.start);
                return;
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
                printError(error, line, segmentOutput->errorMessage(), commandToken.start);
                return;
            }
        } else {
            segmentOutput = std::make_unique<ConsoleOutput>(output);
        }

        if (!dispatchCommand(commandType, plan.commandTokens, line, *segmentInput, *segmentOutput, errorSink)) {
            printError(error, line, "Greska pri izvrsavanju komande", commandToken.start);
            return;
        }

        if (!isLastSegment) {
            pipelineBuffer = pipelineOutput.str();
        }
    }
}
