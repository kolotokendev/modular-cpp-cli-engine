#ifndef UNTITLED135_ERRORSINK_H
#define UNTITLED135_ERRORSINK_H

#include <fstream>
#include <ostream>
#include <string>

class ErrorSink {
public:
    virtual ~ErrorSink() = default;
    virtual std::ostream &stream() = 0;
    virtual bool isValid() const { return true; }
    virtual std::string errorMessage() const { return ""; }
};

class ConsoleError final : public ErrorSink {
public:
    explicit ConsoleError(std::ostream &error);
    std::ostream &stream() override;

private:
    std::ostream &error;
};

class FileError final : public ErrorSink {
public:
    FileError(const std::string &fileName, bool append);
    std::ostream &stream() override;
    bool isValid() const override;
    std::string errorMessage() const override;

private:
    std::ofstream file;
};

#endif //UNTITLED135_ERRORSINK_H
