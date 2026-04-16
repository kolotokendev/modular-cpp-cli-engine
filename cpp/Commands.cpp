#include "Commands.h"
#include "InputStream.h"
#include "InterpreterExceptions.h"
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

static std::vector<Token> extractWordOrQuotedArgs(const CommandExecutionContext &context) {
    std::vector<Token> args;
    for (size_t i = 1; i < context.tokens.size(); ++i) {
        if (context.tokens[i].type != TokenType::Word && context.tokens[i].type != TokenType::Quoted) {
            int position = -1;
            if (!context.tokens.empty()) {
                position = context.tokens.front().start;
            }

            throw CommandValidationException("Nedozvoljen token u argumentima komande", context.originalLine, position);
        }

        args.push_back(context.tokens[i]);
    }

    return args;
}

static std::istream &resolveBaseInputStream(CommandExecutionContext &context) {
    std::istream *stream = context.inputStream.underlyingIStream();
    if (stream != nullptr) {
        return *stream;
    }

    return std::cin;
}

static bool isConsoleOutput(CommandExecutionContext &context) {
    return &context.output.stream() == &std::cout;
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
        initializeArgumentsOnce();
        std::istream &baseInput = resolveBaseInputStream(context);
        std::string inputText;
        if (hasInputArgument) {
            std::unique_ptr<InputStream> inputStream;
            if (inputArgumentIsQuoted) {
                inputStream = createInputStream(InputMode::String, baseInput, inputArgumentText);
            } else {
                inputStream = createInputStream(InputMode::File, baseInput, inputArgumentText);
            }

            inputText = inputStream->readAll();
        } else {
            inputText = context.inputStream.readAll();
        }

        std::ostream &out = context.output.stream();
        out << inputText;
        if (isConsoleOutput(context) && (inputText.empty() || inputText.back() != '\n')) {
            out << '\n';
        }
    }

private:
    bool hasInputArgument = false;
    bool inputArgumentIsQuoted = false;
    std::string inputArgumentText;

    void setArguments() override {
        const std::vector<Token> args = extractWordOrQuotedArgs(context);
        if (args.size() > 1) {
            printError("echo prima najvise jedan argument");
        }

        if (!args.empty()) {
            hasInputArgument = true;
            inputArgumentIsQuoted = args[0].type == TokenType::Quoted;
            inputArgumentText = args[0].text;
        }
    }
};

class PromptCommand final : public Command {
public:
    explicit PromptCommand(CommandExecutionContext context) : Command(std::move(context)) {
    }

    void execute() override {
        initializeArgumentsOnce();
        PromptState::getInstance().setPrompt(promptText);
    }

private:
    std::string promptText;

    void setArguments() override {
        const std::vector<Token> args = extractWordOrQuotedArgs(context);

        if (args.size() != 1) {
            printError("prompt zahteva tacno jedan argument");
        }

        if (args[0].type != TokenType::Quoted) {
            printError("prompt argument mora biti u navodnicima");
        }

        promptText = args[0].text;
    }
};

class TimeCommand final : public Command {
public:
    explicit TimeCommand(CommandExecutionContext context) : Command(std::move(context)) {
    }

    void execute() override {
        initializeArgumentsOnce();
        const std::time_t now = std::time(nullptr);
        std::tm *tm = std::localtime(&now);
        if (tm == nullptr) {
            printRuntimeError("Nije moguce procitati vreme");
        }

        char buffer[16];
        std::strftime(buffer, sizeof(buffer), "%H:%M:%S", tm);
        std::ostream &out = context.output.stream();
        out << buffer;
        if (isConsoleOutput(context)) {
            out << '\n';
        }
    }

private:
    void setArguments() override {
        const std::vector<std::string> args = extractArguments();
        if (!args.empty()) {
            printError("time ne prima argumente");
        }
    }
};

class DateCommand final : public Command {
public:
    explicit DateCommand(CommandExecutionContext context) : Command(std::move(context)) {
    }

    void execute() override {
        initializeArgumentsOnce();
        const std::time_t now = std::time(nullptr);
        std::tm *tm = std::localtime(&now);
        if (tm == nullptr) {
            printRuntimeError("Nije moguce procitati datum");
        }

        char buffer[16];
        std::strftime(buffer, sizeof(buffer), "%Y-%m-%d", tm);
        std::ostream &out = context.output.stream();
        out << buffer;
        if (isConsoleOutput(context)) {
            out << '\n';
        }
    }

private:
    void setArguments() override {
        const std::vector<std::string> args = extractArguments();
        if (!args.empty()) {
            printError("date ne prima argumente");
        }
    }
};

class TouchCommand final : public Command {
public:
    explicit TouchCommand(CommandExecutionContext context) : Command(std::move(context)) {
    }

    void execute() override {
        initializeArgumentsOnce();
        const std::filesystem::path filePath(filePathText);
        if (std::filesystem::exists(filePath)) {
            printRuntimeError("Fajl vec postoji");
        }

        std::ofstream outputFile(filePath);
        if (!outputFile.is_open()) {
            printRuntimeError("Nije moguce napraviti fajl");
        }
    }

private:
    std::string filePathText;

    void setArguments() override {
        const std::vector<Token> args = extractWordOrQuotedArgs(context);

        if (args.size() != 1) {
            int position = context.tokens.empty() ? -1 : context.tokens.front().start;
            if (args.size() > 1) {
                position = args[1].start;
            }

            throw CommandValidationException("touch zahteva tacno jedan argument", context.originalLine, position);
        }

        filePathText = args[0].text;
    }
};

class TruncateCommand final : public Command {
public:
    explicit TruncateCommand(CommandExecutionContext context) : Command(std::move(context)) {
    }

    void execute() override {
        initializeArgumentsOnce();
        const std::filesystem::path filePath(filePathText);
        if (!std::filesystem::exists(filePath) || !std::filesystem::is_regular_file(filePath)) {
            printRuntimeError("Fajl ne postoji");
        }

        std::ofstream outputFile(filePath, std::ios::trunc);
        if (!outputFile.is_open()) {
            printRuntimeError("Nije moguce obrisati sadrzaj fajla");
        }
    }

private:
    std::string filePathText;

    void setArguments() override {
        const std::vector<std::string> args = extractArguments();

        if (args.size() != 1) {
            printError("truncate zahteva tacno jedan argument");
        }

        filePathText = args[0];
    }
};

class RmCommand final : public Command {
public:
    explicit RmCommand(CommandExecutionContext context) : Command(std::move(context)) {
    }

    void execute() override {
        initializeArgumentsOnce();
        const std::filesystem::path filePath(filePathText);
        if (!std::filesystem::exists(filePath) || !std::filesystem::is_regular_file(filePath)) {
            printRuntimeError("Fajl ne postoji");
        }

        std::error_code ec;
        const bool removed = std::filesystem::remove(filePath, ec);
        if (!removed || ec) {
            printRuntimeError("Nije moguce obrisati fajl");
        }
    }

private:
    std::string filePathText;

    void setArguments() override {
        const std::vector<std::string> args = extractArguments();

        if (args.size() != 1) {
            printError("rm zahteva tacno jedan argument");
        }

        filePathText = args[0];
    }
};

class WcCommand final : public Command {
public:
    explicit WcCommand(CommandExecutionContext context) : Command(std::move(context)) {
    }

    void execute() override {
        initializeArgumentsOnce();
        std::istream &baseInput = resolveBaseInputStream(context);
        std::string inputText;
        if (hasInputArgument) {
            std::unique_ptr<InputStream> inputStream;
            if (inputArgumentIsQuoted) {
                inputStream = createInputStream(InputMode::String, baseInput, inputArgumentText);
            } else {
                inputStream = createInputStream(InputMode::File, baseInput, inputArgumentText);
            }
            inputText = inputStream->readAll();
        } else {
            inputText = context.inputStream.readAll();
        }

        if (countWordsMode) {
            std::ostream &out = context.output.stream();
            out << countWords(inputText);
            if (isConsoleOutput(context)) {
                out << '\n';
            }
            return;
        }

        std::ostream &out = context.output.stream();
        out << countCharsWithoutNewLine(inputText);
        if (isConsoleOutput(context)) {
            out << '\n';
        }
    }

private:
    bool countWordsMode = false;
    bool hasInputArgument = false;
    bool inputArgumentIsQuoted = false;
    std::string inputArgumentText;

    void setArguments() override {
        if (context.tokens.empty()) {
            printError("Nedostaje komanda");
        }

        const std::vector<Token> args = extractWordOrQuotedArgs(context);

        if (args.empty() || args.size() > 2) {
            printError("wc format: wc -w|-c [argument]");
        }

        if (args[0].type != TokenType::Word || (args[0].text != "-w" && args[0].text != "-c")) {
            printError("wc opcija mora biti -w ili -c");
        }

        countWordsMode = args[0].text == "-w";

        if (args.size() == 2) {
            hasInputArgument = true;
            inputArgumentIsQuoted = args[1].type == TokenType::Quoted;
            inputArgumentText = args[1].text;
        }
    }
};

class TrCommand final : public Command {
public:
    explicit TrCommand(CommandExecutionContext context) : Command(std::move(context)) {
    }

    void execute() override {
        initializeArgumentsOnce();
        std::istream &baseInput = resolveBaseInputStream(context);
        std::string inputText;
        if (hasInputArgument) {
            std::unique_ptr<InputStream> inputStream;
            if (inputArgumentIsQuoted) {
                inputStream = createInputStream(InputMode::String, baseInput, inputArgumentText);
            } else {
                inputStream = createInputStream(InputMode::File, baseInput, inputArgumentText);
            }
            inputText = inputStream->readAll();
        } else {
            inputText = context.inputStream.readAll();
        }

        const std::string replacedText = replaceAllOccurrences(inputText, whatText, withText);
        std::ostream &out = context.output.stream();
        out << replacedText;
        if (isConsoleOutput(context) && (replacedText.empty() || replacedText.back() != '\n')) {
            out << '\n';
        }
    }

private:
    bool hasInputArgument = false;
    bool inputArgumentIsQuoted = false;
    std::string inputArgumentText;
    std::string whatText;
    std::string withText;

    void setArguments() override {
        if (context.tokens.empty()) {
            printError("Nedostaje komanda");
        }

        const std::vector<Token> args = extractWordOrQuotedArgs(context);

        if (args.size() < 2 || args.size() > 4) {
            printError("tr format: tr [argument] -what [with]");
        }

        std::size_t index = 0;
        if (!isTrWhatPrefixAt(args, index)) {
            hasInputArgument = true;
            inputArgumentIsQuoted = args[index].type == TokenType::Quoted;
            inputArgumentText = args[index].text;
            ++index;
        }

        if (!isTrWhatPrefixAt(args, index)) {
            printError("tr zahteva -\"what\" bez razmaka");
        }

        whatText = args[index + 1].text;
        if (whatText.empty()) {
            printError("tr what ne sme biti prazan");
        }

        index += 2;
        withText.clear();
        if (index < args.size()) {
            if (args[index].type != TokenType::Quoted) {
                printError("tr with argument mora biti u navodnicima");
            }

            withText = args[index].text;
            ++index;
        }

        if (index != args.size()) {
            printError("tr ima previse argumenata");
        }
    }
};

class HeadCommand final : public Command {
public:
    explicit HeadCommand(CommandExecutionContext context) : Command(std::move(context)) {
    }

    void execute() override {
        initializeArgumentsOnce();
        std::istream &baseInput = resolveBaseInputStream(context);
        std::string inputText;
        if (hasInputArgument) {
            std::unique_ptr<InputStream> inputStream;
            if (inputArgumentIsQuoted) {
                inputStream = createInputStream(InputMode::String, baseInput, inputArgumentText);
            } else {
                inputStream = createInputStream(InputMode::File, baseInput, inputArgumentText);
            }
            inputText = inputStream->readAll();
        } else {
            inputText = context.inputStream.readAll();
        }

        const std::string headText = firstNLines(inputText, lineCount);
        std::ostream &out = context.output.stream();
        out << headText;
        if (isConsoleOutput(context) && (headText.empty() || headText.back() != '\n')) {
            out << '\n';
        }
    }

private:
    std::size_t lineCount = 0;
    bool hasInputArgument = false;
    bool inputArgumentIsQuoted = false;
    std::string inputArgumentText;

    void setArguments() override {
        if (context.tokens.empty()) {
            printError("Nedostaje komanda");
        }

        const std::vector<Token> args = extractWordOrQuotedArgs(context);

        if (args.empty() || args.size() > 2) {
            printError("head format: head -ncount [argument]");
        }

        if (args[0].type != TokenType::Word || args[0].text.rfind("-n", 0) != 0) {
            printError("head zahteva opciju -ncount");
        }

        const std::string countText = args[0].text.substr(2);
        if (countText.empty() || countText.size() > 5 || !isDigits(countText)) {
            printError("head count mora imati do 5 cifara");
        }

        lineCount = static_cast<std::size_t>(std::stoul(countText));

        if (args.size() == 2) {
            hasInputArgument = true;
            inputArgumentIsQuoted = args[1].type == TokenType::Quoted;
            inputArgumentText = args[1].text;
        }
    }
};

class BatchCommand final : public Command {
public:
    explicit BatchCommand(CommandExecutionContext context) : Command(std::move(context)) {
    }

    void execute() override {
        initializeArgumentsOnce();
        std::ifstream batchFile(batchFilePath);
        if (!batchFile.is_open()) {
            printRuntimeError("Ne mogu da otvorim batch fajl");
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

private:
    std::string batchFilePath;

    void setArguments() override {
        const std::vector<std::string> args = extractArguments();

        if (args.size() != 1) {
            printError("batch zahteva tacno jedan argument");
        }

        batchFilePath = args[0];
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
