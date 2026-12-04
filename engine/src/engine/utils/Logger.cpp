#include "engine/utils/Logger.h"

#include <array>
#include <cstdlib>
#include <ctime>
#include <fstream>
#include <iostream>
#include <mutex>

namespace {
std::mutex sMutex;
std::ofstream sFile;

constexpr std::array<std::string_view, 5> kLevelNames{"TRACE", "INFO", "WARN",
                                                      "ERROR", "FATAL"};

// strftime of the current local time. Callers hold sMutex (localtime is not
// thread safe).
std::string Now(const char* format) {
    const std::time_t now = std::time(nullptr);
    char buffer[32];
    std::strftime(buffer, sizeof(buffer), format, std::localtime(&now));
    return buffer;
}
} // namespace

namespace Utils {

void Logger::Init(const std::filesystem::path& folder) {
    std::filesystem::create_directories(folder);
    std::scoped_lock lock(sMutex);
    sFile.open(folder / (Now("%Y%m%d_%H%M%S") + ".txt"), std::ios::trunc);
}

void Logger::Shutdown() {
    std::scoped_lock lock(sMutex);
    sFile.close();
}

void Logger::Write(LogLevel level, std::string_view message,
                   const std::source_location& location) {
    std::scoped_lock lock(sMutex);
    const auto line = std::format(
        "[{}] [{}] {} ({}:{})", Now("%H:%M:%S"),
        kLevelNames[static_cast<std::size_t>(level)], message,
        std::filesystem::path(location.file_name()).filename().string(),
        location.line());
    (level >= LogLevel::Error ? std::cerr : std::cout) << line << '\n';
    if (sFile.is_open()) {
        sFile << line << '\n';
        sFile.flush();
    }
    if (level == LogLevel::Fatal) {
        std::abort();
    }
}

} // namespace Utils
