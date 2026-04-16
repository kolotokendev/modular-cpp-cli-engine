#include "ErrorSink.h"

ConsoleError::ConsoleError(std::ostream &error) : error(error) {
}

std::ostream &ConsoleError::stream() {
    return error;
}

FileError::FileError(const std::string &fileName, bool append) {
    std::ios_base::openmode mode = std::ios::out;
    mode |= append ? std::ios::app : std::ios::trunc;
    file.open(fileName, mode);
}

std::ostream &FileError::stream() {
    return file;
}

bool FileError::isValid() const {
    return file.is_open();
}

std::string FileError::errorMessage() const {
    return "Ne mogu da otvorim error izlazni fajl";
}
