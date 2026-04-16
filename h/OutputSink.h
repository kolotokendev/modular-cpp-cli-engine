#ifndef UNTITLED135_OUTPUTSINK_H
#define UNTITLED135_OUTPUTSINK_H

#include <fstream>
#include <ostream>
#include <string>

class OutputSink {
public:
    virtual ~OutputSink() = default;
    virtual std::ostream &stream() = 0;
    virtual bool isValid() const { return true; }
    virtual std::string errorMessage() const { return ""; }
};

class ConsoleOutput final : public OutputSink {
public:
    explicit ConsoleOutput(std::ostream &output);
    std::ostream &stream() override;

private:
    std::ostream &output;
};

class FileOutput final : public OutputSink {
public:
    FileOutput(const std::string &fileName, bool append);
    std::ostream &stream() override;
    bool isValid() const override;
    std::string errorMessage() const override;

private:
    std::ofstream file;
};

#endif //UNTITLED135_OUTPUTSINK_H
