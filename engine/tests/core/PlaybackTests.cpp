#include <gtest/gtest.h>

#include "engine/core/Animation.h"

namespace {

using Core::EPlayback;

Core::SPlayback Make(EPlayback mode, float time = 0.0f) {
    Core::SPlayback playback;
    playback.mode = mode;
    playback.time = time;
    return playback;
}

TEST(PlaybackTests, SampleTimeFollowsMode) {
    EXPECT_FLOAT_EQ(Core::GetSampleTime(Make(EPlayback::Once, 3.0f), 2.0f),
                    2.0f);
    EXPECT_FLOAT_EQ(Core::GetSampleTime(Make(EPlayback::Loop, 2.5f), 2.0f),
                    0.5f);
    EXPECT_FLOAT_EQ(Core::GetSampleTime(Make(EPlayback::PingPong, 2.5f), 2.0f),
                    1.5f);
    EXPECT_FLOAT_EQ(Core::GetSampleTime(Make(EPlayback::Loop, 1.0f), 0.0f),
                    0.0f);
}

TEST(PlaybackTests, OnceStopsAtTheEnd) {
    auto playback = Make(EPlayback::Once);
    Core::Advance(playback, 2.0f, 3.0f);
    EXPECT_FLOAT_EQ(playback.time, 2.0f);
    EXPECT_TRUE(playback.finished);
    EXPECT_FALSE(playback.playing);
}

TEST(PlaybackTests, LoopAndPingPongKeepPlaying) {
    auto loop = Make(EPlayback::Loop);
    Core::Advance(loop, 2.0f, 2.5f);
    EXPECT_FLOAT_EQ(loop.time, 0.5f);
    EXPECT_TRUE(loop.playing);

    auto pingPong = Make(EPlayback::PingPong);
    Core::Advance(pingPong, 2.0f, 5.0f);
    EXPECT_FLOAT_EQ(pingPong.time, 1.0f);
    EXPECT_FALSE(pingPong.finished);
}

TEST(PlaybackTests, SpeedScalesAndPauseHolds) {
    auto playback = Make(EPlayback::Loop);
    playback.speed = 2.0f;
    Core::Advance(playback, 10.0f, 1.0f);
    EXPECT_FLOAT_EQ(playback.time, 2.0f);

    playback.playing = false;
    Core::Advance(playback, 10.0f, 1.0f);
    EXPECT_FLOAT_EQ(playback.time, 2.0f);
}

TEST(PlaybackTests, SettingsRoundTripThroughJson) {
    auto playback = Make(EPlayback::PingPong);
    playback.speed = 0.5f;
    playback.playing = false;
    nlohmann::json json;
    Core::WritePlaybackSettings(json, playback);

    const auto parsed = Core::ParsePlaybackSettings(json);
    EXPECT_EQ(parsed.mode, EPlayback::PingPong);
    EXPECT_FLOAT_EQ(parsed.speed, 0.5f);
    EXPECT_FALSE(parsed.playing);
    EXPECT_EQ(Core::ParsePlaybackSettings(nlohmann::json::object()).mode,
              EPlayback::Loop);
}

} // namespace
