#pragma once

#include <atomic>
#include <chrono>
#include <filesystem>
#include <fstream>
#include <mutex>
#include <stdexcept>
#include <string>
#include <string_view>
#include <system_error>

#include "Logger/Logger.h"

namespace TestUtils
{

/// Инициализирует логгер один раз на процесс тестов.
/// FileReader и Settings пишут в лог, а до Init() логгера ещё нет.
inline void EnsureLogger()
{
    static std::once_flag flag;
    std::call_once(flag, [] { Logging::Logger::Init(); });
}

/// Временный файл, удаляемый при разрушении объекта.
class TempFile final
{
public:
    explicit TempFile(std::string_view content, std::string_view extension = ".tmp")
    {
        static std::atomic<unsigned> counter{0};

        // Метка времени + счётчик: имя не конфликтует между параллельными тестовыми процессами.
        const auto stamp = std::chrono::steady_clock::now().time_since_epoch().count();
        m_path = std::filesystem::temp_directory_path() /
            ("rootformatter_test_" + std::to_string(stamp) + "_" +
             std::to_string(++counter) + std::string(extension));

        std::ofstream out(m_path, std::ios::binary);
        if (!out)
        {
            throw std::runtime_error("Cannot create temp file: " + m_path.string());
        }

        out.write(content.data(), static_cast<std::streamsize>(content.size()));
        if (!out)
        {
            std::error_code error;
            std::filesystem::remove(m_path, error);
            throw std::runtime_error("Cannot write temp file: " + m_path.string());
        }
    }

    ~TempFile()
    {
        std::error_code error;
        std::filesystem::remove(m_path, error);
    }

    TempFile(const TempFile&) = delete;
    TempFile(TempFile&&) = delete;
    TempFile& operator = (const TempFile&) = delete;
    TempFile& operator = (TempFile&&) = delete;

    [[nodiscard]] const std::filesystem::path& path() const noexcept { return m_path; }

private:
    std::filesystem::path m_path;
};

}  // namespace TestUtils
