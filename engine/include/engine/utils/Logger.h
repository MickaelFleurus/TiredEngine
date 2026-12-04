#pragma once

#include <filesystem>
#include <format>
#include <source_location>
#include <string_view>

namespace Utils {
enum class LogLevel { Trace, Info, Warning, Error, Fatal };

// Synchronous, thread-safe logger writing to stdout and, once Init() has been
// called, to a timestamped file. A Fatal message aborts the program.
class Logger {
public:
    static void Init(const std::filesystem::path& folder);
    static void Shutdown();

#ifndef NDEBUG
    static constexpr LogLevel kMinLevel = LogLevel::Trace;
#else
    static constexpr LogLevel kMinLevel = LogLevel::Warning;
#endif

    template <LogLevel Level, typename... Args>
    static void Log(const std::source_location& location,
                    std::format_string<Args...> fmt, Args&&... args) {
        if constexpr (Level >= kMinLevel || Level == LogLevel::Fatal) {
            Write(Level, std::format(fmt, std::forward<Args>(args)...),
                  location);
        }
    }

private:
    static void Write(LogLevel level, std::string_view message,
                      const std::source_location& location);
};
} // namespace Utils

#define LOG_TRACE(fmt, ...)                                                    \
    Utils::Logger::Log<Utils::LogLevel::Trace>(                                \
        std::source_location::current(), fmt __VA_OPT__(, ) __VA_ARGS__)
#define LOG_INFO(fmt, ...)                                                     \
    Utils::Logger::Log<Utils::LogLevel::Info>(std::source_location::current(), \
                                              fmt __VA_OPT__(, ) __VA_ARGS__)
#define LOG_WARNING(fmt, ...)                                                  \
    Utils::Logger::Log<Utils::LogLevel::Warning>(                              \
        std::source_location::current(), fmt __VA_OPT__(, ) __VA_ARGS__)
#define LOG_ERROR(fmt, ...)                                                    \
    Utils::Logger::Log<Utils::LogLevel::Error>(                                \
        std::source_location::current(), fmt __VA_OPT__(, ) __VA_ARGS__)
#define LOG_FATAL(fmt, ...)                                                    \
    Utils::Logger::Log<Utils::LogLevel::Fatal>(                                \
        std::source_location::current(), fmt __VA_OPT__(, ) __VA_ARGS__)
