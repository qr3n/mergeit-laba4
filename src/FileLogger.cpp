#include "FileLogger.h"

FileLogger::FileLogger(const std::string& path)
    : file_(path, std::ios::out | std::ios::app) {
    if (!file_) {
        throw std::ios_base::failure("Cannot open log file: " + path);
    }
}

void FileLogger::write(std::string_view record) {
    writeLine(file_, record);
}
