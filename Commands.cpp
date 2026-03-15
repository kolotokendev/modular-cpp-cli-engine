#include "Commands.h"
#include "InputStream.h"
#include "LexicAnalysis.h"
#include "PromptState.h"

#include <cctype>
#include <ctime>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <memory>
#include <utility>
#include <vector>

namespace {

static bool isDigits(const std::string &value) {
    if (value.empty()) {
        return false;
    }

    for (char ch : value) {
        if (!std::isdigit(static_cast<unsigned char>(ch))) {
            return false;
        }
    }

    return true;
}

static std::size_t countWords(const std::string &text) {
    std::size_t words = 0;
    bool insideWord = false;

    for (char ch : text) {
        if (std::isspace(static_cast<unsigned char>(ch))) {
            insideWord = false;
            continue;
        }

        if (!insideWord) {
            ++words;
            insideWord = true;
        }
    }

    return words;
}

static std::size_t countCharsWithoutNewLine(const std::string &text) {
    std::size_t count = 0;

    for (char ch : text) {
        if (ch == '\n' || ch == '\r') {
            continue;
        }
        ++count;
    }

    return count;
}

static std::istream &resolveBaseInputStream(CommandExecutionContext &context) {
    std::istream *stream = context.inputStream.underlyingIStream();
    if (stream != nullptr) {
        return *stream;
    }

    return std::cin;
}

static std::unique_ptr<InputStream> buildInputStreamFromOptionalArgument(
    const std::vector<Token> &args,
    std::size_t sourceIndex,
    std::istream &baseInput
) {
    if (args.size() <= sourceIndex) {
        return nullptr;
    }

    if (args[sourceIndex].type == TokenType::Quoted) {
        return createInputStream(InputMode::String, baseInput, args[sourceIndex].text);
    }

    return createInputStream(InputMode::File, baseInput, args[sourceIndex].text);
}

static std::string firstNLines(const std::string &text, std::size_t lineCount) {
    if (lineCount == 0 || text.empty()) {
        return "";
    }

    std::string result;
    std::size_t copiedLines = 0;

    for (std::size_t i = 0; i < text.size(); ++i) {
        result.push_back(text[i]);
        if (text[i] == '\n') {
            ++copiedLines;
            if (copiedLines >= lineCount) {
                return result;
            }
        }
    }

    if (!text.empty()) {
        ++copiedLines;
    }

    return result;
}

static std::string replaceAllOccurrences(const std::string &text, const std::string &what, const std::string &with) {
    if (what.empty()) {
        return text;
    }

    std::string result;
    std::size_t searchStart = 0;
    while (searchStart < text.size()) {
        const std::size_t found = text.find(what, searchStart);
        if (found == std::string::npos) {
            result.append(text.substr(searchStart));
            break;
        }

        result.append(text.substr(searchStart, found - searchStart));
        result.append(with);
        searchStart = found + what.size();
    }

    return result;
}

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

class EchoCommand final : public Command {
public:
    explicit EchoCommand(CommandExecutionContext context) : Command(std::move(context)) {
    }

    void execute() override {
        std::vector<Token> args;
        for (size_t i = 1; i < context.tokens.size(); ++i) {
            if (context.tokens[i].type != TokenType::Word && context.tokens[i].type != TokenType::Quoted) {
                printError("Nedozvoljen token u argumentima komande");
                return;
            }
            args.push_back(context.tokens[i]);
        }

        if (args.size() > 1) {
            printError("echo prima najvise jedan argument");
            return;
        }

        std::string inputText;
        std::string inputError;
        std::istream &baseInput = resolveBaseInputStream(context);
        std::unique_ptr<InputStream> inputStream = buildInputStreamFromOptionalArgument(args, 0, baseInput);
        if (inputStream) {
            if (!inputStream->readAll(inputText, inputError)) {
                printError(inputError);
                return;
            }
        } else {
            if (!context.inputStream.readAll(inputText, inputError)) {
                printError(inputError);
                return;
            }
        }

        context.output.stream() << inputText;
    }
};

class PromptCommand final : public Command {
public:
    explicit PromptCommand(CommandExecutionContext context) : Command(std::move(context)) {
    }

    void execute() override {
        std::vector<Token> args;
        for (size_t i = 1; i < context.tokens.size(); ++i) {
            if (context.tokens[i].type != TokenType::Word && context.tokens[i].type != TokenType::Quoted) {
                printError("Nedozvoljen token u argumentima komande");
                return;
            }
            args.push_back(context.tokens[i]);
        }

        if (args.size() != 1) {
            printError("prompt zahteva tacno jedan argument");
            return;
        }

        if (args[0].type != TokenType::Quoted) {
            printError("prompt argument mora biti u navodnicima");
            return;
        }

        PromptState::getInstance().setPrompt(args[0].text);
    }
};

class TimeCommand final : public Command {
public:
    explicit TimeCommand(CommandExecutionContext context) : Command(std::move(context)) {
    }

    void execute() override {
        std::vector<std::string> args;
        int errorPosition;
        std::string errorMessage;
        if (!extractArguments(args, errorPosition, errorMessage)) {
            printError(errorMessage);
            return;
        }

        if (!args.empty()) {
            printError("time ne prima argumente");
            return;
        }

        const std::time_t now = std::time(nullptr);
        std::tm *tm = std::localtime(&now);
        if (tm == nullptr) {
            printError("Nije moguce procitati vreme");
            return;
        }

        char buffer[16];
        std::strftime(buffer, sizeof(buffer), "%H:%M:%S", tm);
        context.output.stream() << buffer << '\n';
    }
};

class DateCommand final : public Command {
public:
    explicit DateCommand(CommandExecutionContext context) : Command(std::move(context)) {
    }

    void execute() override {
        std::vector<std::string> args;
        int errorPosition;
        std::string errorMessage;
        if (!extractArguments(args, errorPosition, errorMessage)) {
            printError(errorMessage);
            return;
        }

        if (!args.empty()) {
            printError("date ne prima argumente");
            return;
        }

        const std::time_t now = std::time(nullptr);
        std::tm *tm = std::localtime(&now);
        if (tm == nullptr) {
            printError("Nije moguce procitati datum");
            return;
        }

        char buffer[16];
        std::strftime(buffer, sizeof(buffer), "%Y-%m-%d", tm);
        context.output.stream() << buffer << '\n';
    }
};

class TouchCommand final : public Command {
public:
    explicit TouchCommand(CommandExecutionContext context) : Command(std::move(context)) {
    }

    void execute() override {
        std::vector<std::string> args;
        int errorPosition;
        std::string errorMessage;
        if (!extractArguments(args, errorPosition, errorMessage)) {
            printError(errorMessage);
            return;
        }

        if (args.size() != 1) {
            printError("touch zahteva tacno jedan argument");
            return;
        }

        const std::filesystem::path filePath(args[0]);
        if (std::filesystem::exists(filePath)) {
            printError("Fajl vec postoji");
            return;
        }

        std::ofstream outputFile(filePath);
        if (!outputFile.is_open()) {
            printError("Nije moguce napraviti fajl");
            return;
        }
    }
};

class TruncateCommand final : public Command {
public:
    explicit TruncateCommand(CommandExecutionContext context) : Command(std::move(context)) {
    }

    void execute() override {
        std::vector<std::string> args;
        int errorPosition;
        std::string errorMessage;
        if (!extractArguments(args, errorPosition, errorMessage)) {
            printError(errorMessage);
            return;
        }

        if (args.size() != 1) {
            printError("truncate zahteva tacno jedan argument");
            return;
        }

        const std::filesystem::path filePath(args[0]);
        if (!std::filesystem::exists(filePath) || !std::filesystem::is_regular_file(filePath)) {
            printError("Fajl ne postoji");
            return;
        }

        std::ofstream outputFile(filePath, std::ios::trunc);
        if (!outputFile.is_open()) {
            printError("Nije moguce obrisati sadrzaj fajla");
            return;
        }
    }
};

class RmCommand final : public Command {
public:
    explicit RmCommand(CommandExecutionContext context) : Command(std::move(context)) {
    }

    void execute() override {
        std::vector<std::string> args;
        int errorPosition;
        std::string errorMessage;
        if (!extractArguments(args, errorPosition, errorMessage)) {
            printError(errorMessage);
            return;
        }

        if (args.size() != 1) {
            printError("rm zahteva tacno jedan argument");
            return;
        }

        const std::filesystem::path filePath(args[0]);
        if (!std::filesystem::exists(filePath) || !std::filesystem::is_regular_file(filePath)) {
            printError("Fajl ne postoji");
            return;
        }

        std::error_code ec;
        const bool removed = std::filesystem::remove(filePath, ec);
        if (!removed || ec) {
            printError("Nije moguce obrisati fajl");
            return;
        }
    }
};

class WcCommand final : public Command {
public:
    explicit WcCommand(CommandExecutionContext context) : Command(std::move(context)) {
    }

    void execute() override {
        if (context.tokens.empty()) {
            printError("Nedostaje komanda");
            return;
        }

        std::vector<Token> args;
        for (size_t i = 1; i < context.tokens.size(); ++i) {
            if (context.tokens[i].type != TokenType::Word && context.tokens[i].type != TokenType::Quoted) {
                printError("Nedozvoljen token u argumentima komande");
                return;
            }
            args.push_back(context.tokens[i]);
        }

        if (args.empty() || args.size() > 2) {
            printError("wc format: wc -w|-c [argument]");
            return;
        }

        if (args[0].type != TokenType::Word || (args[0].text != "-w" && args[0].text != "-c")) {
            printError("wc opcija mora biti -w ili -c");
            return;
        }

        std::string inputText;
        std::string inputError;
        std::istream &baseInput = resolveBaseInputStream(context);
        std::unique_ptr<InputStream> inputStream = buildInputStreamFromOptionalArgument(args, 1, baseInput);
        if (inputStream) {
            if (!inputStream->readAll(inputText, inputError)) {
                printError(inputError);
                return;
            }
        } else {
            if (!context.inputStream.readAll(inputText, inputError)) {
                printError(inputError);
                return;
            }
        }

        if (args[0].text == "-w") {
            context.output.stream() << countWords(inputText) << '\n';
            return;
        }

        context.output.stream() << countCharsWithoutNewLine(inputText) << '\n';
    }
};

class TrCommand final : public Command {
public:
    explicit TrCommand(CommandExecutionContext context) : Command(std::move(context)) {
    }

    void execute() override {
        if (context.tokens.empty()) {
            printError("Nedostaje komanda");
            return;
        }

        std::vector<Token> args;
        for (size_t i = 1; i < context.tokens.size(); ++i) {
            if (context.tokens[i].type != TokenType::Word && context.tokens[i].type != TokenType::Quoted) {
                printError("Nedozvoljen token u argumentima komande");
                return;
            }
            args.push_back(context.tokens[i]);
        }

        if (args.size() < 2 || args.size() > 4) {
            printError("tr format: tr [argument] -what [with]");
            return;
        }

        std::size_t index = 0;
        bool hasInputArgument = false;
        if (!isTrWhatPrefixAt(args, index)) {
            hasInputArgument = true;
            ++index;
        }

        if (!isTrWhatPrefixAt(args, index)) {
            printError("tr zahteva -\"what\" bez razmaka");
            return;
        }

        const std::string what = args[index + 1].text;
        if (what.empty()) {
            printError("tr what ne sme biti prazan");
            return;
        }

        index += 2;
        std::string with;
        if (index < args.size()) {
            if (args[index].type != TokenType::Quoted) {
                printError("tr with argument mora biti u navodnicima");
                return;
            }

            with = args[index].text;
            ++index;
        }

        if (index != args.size()) {
            printError("tr ima previse argumenata");
            return;
        }

        std::vector<Token> inputArgs;
        if (hasInputArgument) {
            inputArgs.push_back(args[0]);
        }

        std::string inputText;
        std::string inputError;
        std::istream &baseInput = resolveBaseInputStream(context);
        std::unique_ptr<InputStream> inputStream = buildInputStreamFromOptionalArgument(inputArgs, 0, baseInput);
        if (inputStream) {
            if (!inputStream->readAll(inputText, inputError)) {
                printError(inputError);
                return;
            }
        } else {
            if (!context.inputStream.readAll(inputText, inputError)) {
                printError(inputError);
                return;
            }
        }

        context.output.stream() << replaceAllOccurrences(inputText, what, with);
    }
};

class HeadCommand final : public Command {
public:
    explicit HeadCommand(CommandExecutionContext context) : Command(std::move(context)) {
    }

    void execute() override {
        if (context.tokens.empty()) {
            printError("Nedostaje komanda");
            return;
        }

        std::vector<Token> args;
        for (size_t i = 1; i < context.tokens.size(); ++i) {
            if (context.tokens[i].type != TokenType::Word && context.tokens[i].type != TokenType::Quoted) {
                printError("Nedozvoljen token u argumentima komande");
                return;
            }
            args.push_back(context.tokens[i]);
        }

        if (args.empty() || args.size() > 2) {
            printError("head format: head -ncount [argument]");
            return;
        }

        if (args[0].type != TokenType::Word || args[0].text.rfind("-n", 0) != 0) {
            printError("head zahteva opciju -ncount");
            return;
        }

        const std::string countText = args[0].text.substr(2);
        if (countText.empty() || countText.size() > 5 || !isDigits(countText)) {
            printError("head count mora imati do 5 cifara");
            return;
        }

        const std::size_t lineCount = static_cast<std::size_t>(std::stoul(countText));

        std::string inputText;
        std::string inputError;
        std::istream &baseInput = resolveBaseInputStream(context);
        std::unique_ptr<InputStream> inputStream = buildInputStreamFromOptionalArgument(args, 1, baseInput);
        if (inputStream) {
            if (!inputStream->readAll(inputText, inputError)) {
                printError(inputError);
                return;
            }
        } else {
            if (!context.inputStream.readAll(inputText, inputError)) {
                printError(inputError);
                return;
            }
        }

        context.output.stream() << firstNLines(inputText, lineCount);
    }
};

class BatchCommand final : public Command {
public:
    explicit BatchCommand(CommandExecutionContext context) : Command(std::move(context)) {
    }

    void execute() override {
        std::vector<std::string> args;
        int errorPosition;
        std::string errorMessage;
        if (!extractArguments(args, errorPosition, errorMessage)) {
            printError(errorMessage);
            return;
        }

        if (args.size() != 1) {
            printError("batch zahteva tacno jedan argument");
            return;
        }

        std::ifstream batchFile(args[0]);
        if (!batchFile.is_open()) {
            printError("Ne mogu da otvorim batch fajl");
            return;
        }

        std::string line;
        while (std::getline(batchFile, line)) {
            if (line.size() > 512) {
                line = line.substr(0, 512);
            }

            std::istream &baseInput = resolveBaseInputStream(context);
            LexicAnalysis::parseLine(line, baseInput, context.output.stream(), context.error.stream());
        }
    }
};

} // namespace

Command *createCommand(CommandType commandType, const CommandExecutionContext &context) {
    switch (commandType) {
        case CommandType::Echo:
            return new EchoCommand(context);
        case CommandType::Prompt:
            return new PromptCommand(context);
        case CommandType::Time:
            return new TimeCommand(context);
        case CommandType::Date:
            return new DateCommand(context);
        case CommandType::Touch:
            return new TouchCommand(context);
        case CommandType::Truncate:
            return new TruncateCommand(context);
        case CommandType::Rm:
            return new RmCommand(context);
        case CommandType::Wc:
            return new WcCommand(context);
        case CommandType::Tr:
            return new TrCommand(context);
        case CommandType::Head:
            return new HeadCommand(context);
        case CommandType::Batch:
            return new BatchCommand(context);
    }

    return nullptr;
}
