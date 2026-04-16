#include "OutputSink.h"

ConsoleOutput::ConsoleOutput(std::ostream &output) : output(output) {
}

std::ostream &ConsoleOutput::stream() {
    return output;
}

FileOutput::FileOutput(const std::string &fileName, bool append) {
    std::ios_base::openmode mode = std::ios::out;
    mode |= append ? std::ios::app : std::ios::trunc;
    file.open(fileName, mode);
}

std::ostream &FileOutput::stream() {
    return file;
}

bool FileOutput::isValid() const {
    return file.is_open();
}

std::string FileOutput::errorMessage() const {
    return "Ne mogu da otvorim izlazni fajl";
}
