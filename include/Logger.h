#pragma once
#include <string>
#include <fstream>
#include <mutex>

enum class LogLevel { INFO, WARN, ERROR };
enum class LogFormat { PLAIN_TEXT, JSON, CSV };

class Logger {
private:
    std::ofstream log_file{};
    std::mutex log_mutex{}; // Mutex to ensure thread safe logging
    LogFormat log_format{};

    std::string get_timestamp();
    std::string log_level_to_string(LogLevel level);
    std::string format_plain_text(LogLevel level, const std::string& message);
    std::string format_json(LogLevel level, const std::string& message);
    std::string format_csv(LogLevel level, const std::string& message);
public:
    Logger(const std::string& log_filename, LogFormat format);
    ~Logger();
    void log(LogLevel level, const std::string& message);
};

extern Logger global_logger;  // Declaration only