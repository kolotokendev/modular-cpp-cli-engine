#ifndef UNTITLED135_EXECUTOR_H
#define UNTITLED135_EXECUTOR_H

#include "Command.h"

class Executor {
public:
    static Executor &getInstance();

    void execute(const std::vector<Token> &tokens, const std::string &line, std::istream &input, std::ostream &output, std::ostream &error);

private:
    Executor() = default;
};

#endif //UNTITLED135_EXECUTOR_H
