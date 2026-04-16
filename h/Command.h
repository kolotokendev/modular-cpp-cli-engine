#ifndef UNTITLED135_COMMAND_H
#define UNTITLED135_COMMAND_H

#include "InputStream.h"
#include "ErrorSink.h"
#include "OutputSink.h"
#include "Token.h"

#include <iostream>
#include <string>
#include <vector>

enum class CommandType {
    Echo,
    Prompt,
    Time,
    Date,
    Touch,
    Truncate,
    Rm,
    Wc,
    Tr,
    Head,
    Batch
};

struct CommandExecutionContext {
    InputStream &inputStream;
    OutputSink &output;
    ErrorSink &error;
    std::string originalLine;
    const std::vector<Token> &tokens;
};

class Command {
public:
    explicit Command(CommandExecutionContext context);
    virtual ~Command() = default;

    virtual void execute() = 0;

protected:
    CommandExecutionContext context;
    void initializeArgumentsOnce();
    virtual void setArguments() = 0;

    std::vector<std::string> extractArguments() const;
    [[noreturn]] void printError(const std::string &message) const;
    [[noreturn]] void printRuntimeError(const std::string &message) const;

private:
    bool argumentsInitialized = false;
};

#endif //UNTITLED135_COMMAND_H
