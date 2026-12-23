#include <gtest/gtest.h>

#include "Logger/Logger.h"

namespace
{

/// Shared test resource: FileReader, Settings and Formatter need the logger.
/// Initialized once through the gtest environment mechanism.
class LoggerEnvironment final : public ::testing::Environment
{
public:
    void SetUp() override { Logging::Logger::Init(); }
};

[[maybe_unused]] const ::testing::Environment* const logger_environment = ::testing::AddGlobalTestEnvironment(new LoggerEnvironment);

}  // namespace
