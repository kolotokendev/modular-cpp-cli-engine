#ifndef UNTITLED135_PROMPTSTATE_H
#define UNTITLED135_PROMPTSTATE_H

#include <string>

class PromptState {
public:
    static PromptState &getInstance();

    const std::string &getPrompt() const;
    void setPrompt(const std::string &newPrompt);

private:
    PromptState() = default;

    std::string prompt = "$";
};

#endif //UNTITLED135_PROMPTSTATE_H
