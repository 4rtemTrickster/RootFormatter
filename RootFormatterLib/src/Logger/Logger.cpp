#include "Logger.h"

#include <memory>
#include <string>
#include <spdlog/common.h>
#include <spdlog/logger.h>
#include <spdlog/sinks/rotating_file_sink.h>
#include <spdlog/spdlog.h>

namespace
{

constexpr std::size_t MAX_LOG_FILE_SIZE = 1024 * 1024;
constexpr std::size_t MAX_LOG_FILES = 3;

}  // namespace

namespace Logging
{

std::shared_ptr<spdlog::logger> Logger::m_logger;

void Logger::Init()
{
    if (m_logger)
    {
        return;
    }

    using spdlog::sinks::rotating_file_sink_mt;

    // TODO(4rtemTrickster): Add normal place and settings for logs
    std::shared_ptr<rotating_file_sink_mt> file_sink = std::make_shared<rotating_file_sink_mt>("RF.log", MAX_LOG_FILE_SIZE, MAX_LOG_FILES);
    file_sink->set_pattern("%^[%T] [%l]: %v%$");

    m_logger = std::make_shared<spdlog::logger>("Logger", file_sink);

    spdlog::register_logger(m_logger);

    m_logger->set_level(spdlog::level::trace);
    // Сброс на диск только для предупреждений и ошибок: flush на каждый trace
    // заметно тормозит горячие пути форматирования.
    m_logger->flush_on(spdlog::level::warn);

    LOG_TRACE("Logger initialized");
}

} // namespace Logging
