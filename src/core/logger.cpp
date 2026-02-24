#include "logger.hpp"

#include <filesystem>
#include <iostream>
#include <sstream>

Logger::Logger(const std::string& filename) {
    logsDir = std::filesystem::current_path() / "logs";
    std::filesystem::create_directory(logsDir);
    logFile.open(logsDir / filename, std::ios::app);
    if (!logFile.is_open()) {
        std::cerr << "Error opening log file." << std::endl;
    }
}

Logger::~Logger() { logFile.close(); }

void Logger::log(Loglevel level, const std::string& message) {
    std::ostringstream logEntry;
    logEntry << levelToString(level) << ": " << message << std::endl;

#ifdef DEBUG_MODE
    std::cout << logEntry.str();
#endif

    if (logFile.is_open()) {
        logFile << logEntry.str();
        logFile.flush();
    }
}

std::string Logger::levelToString(Loglevel level) {
    switch (level) {
        case Loglevel::DEBUG:    return "DEBUG";
        case Loglevel::INFO:     return "INFO";
        case Loglevel::WARNING:  return "WARNING";
        case Loglevel::ERROR:    return "ERROR";
        case Loglevel::CRITICAL: return "CRITICAL";
        default:                 return "UNKNOWN";
    }
}