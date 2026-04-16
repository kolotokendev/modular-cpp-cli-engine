//
// Created by mlade on 3/15/2026.
//

#ifndef UNTITLED135_LEXICANALYSIS_H
#define UNTITLED135_LEXICANALYSIS_H

#include <iostream>
#include <string>
#include <vector>

#include "Token.h"

class LexicAnalysis {
public:
    static std::vector<Token> tokenize(const std::string &line);
    static void parseLine(const std::string &line);
    static void parseLine(const std::string &line, std::istream &input, std::ostream &output, std::ostream &error);

};


#endif //UNTITLED135_LEXICANALYSIS_H
