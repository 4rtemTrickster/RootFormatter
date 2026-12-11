#include <gtest/gtest.h>

#include "Logger/Logger.h"

namespace
{

/// Общий ресурс тестов: логгер нужен FileReader, Settings и Formatter.
/// Инициализируется один раз через механизм gtest environment.
class LoggerEnvironment final : public ::testing::Environment
{
public:
    void SetUp() override { Logging::Logger::Init(); }
};

[[maybe_unused]] const ::testing::Environment* const logger_environment = ::testing::AddGlobalTestEnvironment(new LoggerEnvironment);

}  // namespace
