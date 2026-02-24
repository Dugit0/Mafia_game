#pragma once

#include <filesystem>
#include <fstream>
#include <string>

// Based on https://www.geeksforgeeks.org/logging-system-in-cpp/

enum class Loglevel { DEBUG, INFO, WARNING, ERROR, CRITICAL };

class Logger {
public:
    explicit Logger(const std::string& filename);
    ~Logger();

    Logger(const Logger&) = delete;
    Logger& operator=(const Logger&) = delete;

    void log(Loglevel level, const std::string& message);

private:
    std::filesystem::path logsDir;
    std::ofstream logFile;

    static std::string levelToString(Loglevel level);
};