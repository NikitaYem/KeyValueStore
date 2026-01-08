#include "C:\Users\Nikita\source\repos\CMakeProjectTest\include\Logger.h"
#include <chrono>
#include <iostream>

// get the current timestamp as a string
std::string Logger::get_timestamp()
{
    auto now = std::chrono::system_clock::now();
    auto now_time_t = std::chrono::system_clock::to_time_t(now);
    std::tm now_tm{};

    localtime_s(&now_tm, &now_time_t);

    char buffer[80];
    strftime(buffer, sizeof(buffer), "%Y-%m-%d %H:%M:%S", &now_tm);
    return std::string(buffer);
}

// Convert log level to a string
std::string Logger::log_level_to_string(LogLevel level)
{
    switch (level)
    {
    case LogLevel::INFO: return "INFO";
    case LogLevel::WARN: return "WARN";
    case LogLevel::ERROR: return "ERROR";
    default: return "UNKNOWN";
    }
}

std::string Logger::format_plain_text(LogLevel level, const std::string& message)
{
    return "[" + get_timestamp() + "] [" + log_level_to_string(level) + "] " + message;
}

std::string Logger::format_json(LogLevel level, const std::string& message)
{
    return R"({"timestamp:":")" + get_timestamp() + R"(","level":")" + log_level_to_string(level) + R"(","message":")" + message + R"("})";
}

std::string Logger::format_csv(LogLevel level, const std::string& message)
{
    return get_timestamp() + "," + log_level_to_string(level) + "," + message;
}

Logger::Logger(const std::string& log_filename = "database.log", LogFormat format = LogFormat::PLAIN_TEXT) : log_format{ format }
{
    log_file.open(log_filename, std::ios::app); // Open log file in append mode
    if (!log_file.is_open())
    {
        throw std::runtime_error{ "Failed to open log file: " + log_filename };
    }
}

Logger::~Logger()
{
    if (log_file.is_open())
    {
        log_file.close();
    }
}

void Logger::log(LogLevel level, const std::string& message)
{
    std::unique_lock lock{ log_mutex };

    std::string log_entry{};
    switch (log_format)
    {
    case LogFormat::PLAIN_TEXT:
        log_entry = format_plain_text(level, message);
        break;
    case LogFormat::JSON:
        log_entry = format_json(level, message);
        break;
    case LogFormat::CSV:
        log_entry = format_csv(level, message);
        break;
    default:
        throw std::runtime_error{ "Unsupported log format" };
    }

    // Write to console
    std::cout << log_entry << '\n';

    if (log_file.is_open())
    {
        log_file << log_entry << '\n';
    }
}

    
Logger global_logger{"database.log", LogFormat::PLAIN_TEXT};