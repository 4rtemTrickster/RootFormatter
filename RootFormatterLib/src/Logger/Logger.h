#pragma once

#include <memory>

#include <spdlog/logger.h>

namespace spdlog
{
    class logger;
} // namespace spdlog

namespace Logging
{

class Logger final
{
public:

    static void Init();

    static std::shared_ptr<spdlog::logger>& GetLogger() { return m_logger; }


    Logger() = delete;
    Logger(const Logger&) = delete;
    Logger(Logger&&) = delete;
    ~Logger() = delete;

    Logger& operator = (const Logger&) = delete;
    Logger& operator = (Logger&&) = delete;

private:
    
    static std::shared_ptr<spdlog::logger> m_logger;
};

}  // namespace Logging

#define LOG_TRACE(...)      do { const auto& logger_ = Logging::Logger::GetLogger(); if (logger_) { logger_->trace(__VA_ARGS__); } } while (false)
#define LOG_INFO(...)       do { const auto& logger_ = Logging::Logger::GetLogger(); if (logger_) { logger_->info(__VA_ARGS__); } } while (false)
#define LOG_WARN(...)       do { const auto& logger_ = Logging::Logger::GetLogger(); if (logger_) { logger_->warn(__VA_ARGS__); } } while (false)
#define LOG_ERROR(...)      do { const auto& logger_ = Logging::Logger::GetLogger(); if (logger_) { logger_->error(__VA_ARGS__); } } while (false)
#define LOG_CRITICAL(...)   do { const auto& logger_ = Logging::Logger::GetLogger(); if (logger_) { logger_->critical(__VA_ARGS__); } } while (false)
