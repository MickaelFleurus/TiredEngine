#include <gtest/gtest.h>

#include "engine/utils/Logger.h"

namespace {

TEST(LoggerTests, FatalStopsAtTheCallSite) {
    EXPECT_DEATH(
        {
            LOG_FATAL("fatal error {}", 42);
            std::fprintf(stderr, "still running");
        },
        "^$");
}

TEST(LoggerTests, MessagesBeforeInitAreNotDropped) {
    testing::internal::CaptureStdout();
    LOG_ERROR("before init {}", 1);
    EXPECT_NE(testing::internal::GetCapturedStdout().find("before init 1"),
              std::string::npos);
}

} // namespace
