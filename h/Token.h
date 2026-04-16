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

#endif //UNTITLED135_TOKEN_H
