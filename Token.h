#ifndef UNTITLED135_TOKEN_H
#define UNTITLED135_TOKEN_H

#include <string>
#include <vector>

enum class TokenType {
    Word,
    Quoted,
    Pipe,
    RedirectIn,
    RedirectOut,
    RedirectAppend
};

struct Token {
    TokenType type;
    std::string text;
    int start;
    int end;
};

struct LexResult {
    bool ok = true;
    std::vector<Token> tokens;
    int errorPosition = -1;
    std::string errorMessage;
};

#endif //UNTITLED135_TOKEN_H
