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
    PromptState(const PromptState &) = delete;
    PromptState &operator=(const PromptState &) = delete;
    PromptState(PromptState &&) = delete;
    PromptState &operator=(PromptState &&) = delete;

    std::string prompt = "$";
};

#endif //UNTITLED135_PROMPTSTATE_H
