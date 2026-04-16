#include "PromptState.h"

PromptState &PromptState::getInstance() {
    static PromptState instance;
    return instance;
}

const std::string &PromptState::getPrompt() const {
    return prompt;
}

void PromptState::setPrompt(const std::string &newPrompt) {
    if (newPrompt.empty()) {
        prompt = "$";
        return;
    }

    prompt = newPrompt;
}
