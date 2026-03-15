#ifndef UNTITLED135_INPUTSTREAM_H
#define UNTITLED135_INPUTSTREAM_H

#include <cstddef>
#include <fstream>
#include <istream>
#include <memory>
#include <string>

enum class InputMode {
    Console,
    File,
    String
};

class InputStream {
public:
    virtual ~InputStream() = default;
    virtual bool hasMore() = 0;
    virtual bool getChar(char &ch) = 0;
    virtual bool readAll(std::string &output, std::string &errorMessage) = 0;
    virtual std::istream *underlyingIStream() { return nullptr; }
};

class ConsoleInput final : public InputStream {
public:
    explicit ConsoleInput(std::istream &input);
    bool hasMore() override;
    bool getChar(char &ch) override;
    bool readAll(std::string &output, std::string &errorMessage) override;
    std::istream *underlyingIStream() override;

private:
    std::istream &input;
};

class FileInput final : public InputStream {
public:
    explicit FileInput(std::string fileName);
    bool hasMore() override;
    bool getChar(char &ch) override;
    bool readAll(std::string &output, std::string &errorMessage) override;

private:
    std::string fileName;
    std::ifstream file;
};

class StringInput final : public InputStream {
public:
    explicit StringInput(std::string content);
    bool hasMore() override;
    bool getChar(char &ch) override;
    bool readAll(std::string &output, std::string &errorMessage) override;

private:
    std::string content;
    std::size_t position = 0;
};

std::unique_ptr<InputStream> createInputStream(InputMode mode, std::istream &consoleInput, const std::string &source);

#endif //UNTITLED135_INPUTSTREAM_H
