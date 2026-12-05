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

namespace {

std::vector<CStringId> Collect(Core::EPlayback mode, float from, float to,
                               std::vector<Core::SClipEvent> clipEvents,
                               float duration = 1.0f) {
    std::vector<Core::SAnimationEvent> events;
    Core::CollectEvents({3, 0}, mode, duration, {from, to}, clipEvents, events);
    std::vector<CStringId> names;
    for (const auto& event : events) {
        EXPECT_EQ(event.entity.id, 3u);
        names.push_back(event.name);
    }
    return names;
}

const CStringId kHit{"hit"};
const CStringId kStart{"start"};

std::vector<CStringId> Names(std::initializer_list<const char*> names) {
    std::vector<CStringId> ids;
    for (const char* name : names) {
        ids.emplace_back(name);
    }
    return ids;
}

TEST(AnimationEventTests, FiresEventsCrossedThisStep) {
    EXPECT_EQ(Collect(EPlayback::Loop, 0.1f, 0.3f, {{0.25f, kHit}}),
              Names({"hit"}));
    EXPECT_EQ(Collect(EPlayback::Loop, 0.25f, 0.3f, {{0.25f, kHit}}),
              Names({}));
    EXPECT_EQ(Collect(EPlayback::Loop, 0.4f, 0.4f, {{0.25f, kHit}}), Names({}));
}

TEST(AnimationEventTests, EventAtStartFiresWhenPlaybackStarts) {
    EXPECT_EQ(Collect(EPlayback::Loop, 0.0f, 0.1f, {{0.0f, kStart}}),
              Names({"start"}));
}

TEST(AnimationEventTests, LoopFiresLoopedThenRestartEvents) {
    EXPECT_EQ(
        Collect(EPlayback::Loop, 0.9f, 1.3f, {{0.0f, kStart}, {0.25f, kHit}}),
        Names({"looped", "start", "hit"}));
}

TEST(AnimationEventTests, LongStepCoversEveryLoop) {
    EXPECT_EQ(Collect(EPlayback::Loop, 0.5f, 2.6f, {{0.25f, kHit}}),
              Names({"looped", "hit", "looped", "hit"}));
}

TEST(AnimationEventTests, PingPongFiresOnTheWayThereAndBack) {
    EXPECT_EQ(Collect(EPlayback::PingPong, 0.2f, 1.9f, {{0.25f, kHit}}),
              Names({"hit", "hit"}));
    EXPECT_EQ(Collect(EPlayback::PingPong, 1.9f, 2.3f, {{0.25f, kHit}}),
              Names({"looped", "hit"}));
    EXPECT_EQ(Collect(EPlayback::PingPong, 0.9f, 1.1f, {{1.0f, kHit}}),
              Names({"hit"}));
}

TEST(AnimationEventTests, OnceFiresEndEventThenFinished) {
    EXPECT_EQ(Collect(EPlayback::Once, 0.8f, 1.2f, {{1.0f, kHit}}),
              Names({"hit", "finished"}));
    EXPECT_EQ(Collect(EPlayback::Once, 0.5f, -0.1f, {{0.25f, kHit}}),
              Names({"hit", "finished"}));
}

TEST(AnimationEventTests, EventsCarryTheirData) {
    std::vector<Core::SAnimationEvent> events;
    const std::vector<Core::SClipEvent> clipEvents{
        {0.25f, kHit, nlohmann::json{{"damage", 3}}}};
    Core::CollectEvents({1, 0}, EPlayback::Loop, 1.0f, {0.9f, 1.3f}, clipEvents,
                        events);

    ASSERT_EQ(events.size(), 2u);
    EXPECT_EQ(events[0].name, Core::kAnimationLooped);
    EXPECT_TRUE(events[0].data.is_null());
    EXPECT_EQ(events[1].data.value("damage", 0), 3);
}

TEST(AnimationEventTests, AdvanceReportsTheUnwrappedStep) {
    auto playback = Make(EPlayback::Loop, 0.9f);
    const auto step = Core::Advance(playback, 1.0f, 0.3f);
    EXPECT_FLOAT_EQ(step.from, 0.9f);
    EXPECT_FLOAT_EQ(step.to, 1.2f);
    EXPECT_NEAR(playback.time, 0.2f, 1e-5f);
}

} // namespace
