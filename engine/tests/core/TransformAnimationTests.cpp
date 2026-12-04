#include <glm/gtc/quaternion.hpp>
#include <gtest/gtest.h>

#include "engine/component/ComponentManager2.h"
#include "engine/component/TransformAnimatorComponent.h"
#include "engine/core/TransformAnimation.h"
#include "engine/core/TransformAnimatorSystem.h"

namespace {

using Core::EEase;
using Core::EPlayback;

std::vector<Core::SKey<glm::vec3>> TwoKeys(EEase ease = EEase::Linear) {
    return {{0.0f, glm::vec3{0.0f}, ease}, {2.0f, glm::vec3{100.0f, 0, 0}}};
}

TEST(TransformAnimationTests, EasesKeepEndpoints) {
    for (const auto ease :
         {EEase::Linear, EEase::In, EEase::Out, EEase::InOut}) {
        EXPECT_FLOAT_EQ(Core::ApplyEase(ease, 0.0f), 0.0f);
        EXPECT_FLOAT_EQ(Core::ApplyEase(ease, 1.0f), 1.0f);
    }
    EXPECT_LT(Core::ApplyEase(EEase::In, 0.5f), 0.5f);
    EXPECT_GT(Core::ApplyEase(EEase::Out, 0.5f), 0.5f);
    EXPECT_FLOAT_EQ(Core::ApplyEase(EEase::InOut, 0.5f), 0.5f);
    EXPECT_FLOAT_EQ(Core::ApplyEase(EEase::Step, 0.99f), 0.0f);
}

TEST(TransformAnimationTests, SamplesBetweenAndOutsideKeys) {
    const auto keys = TwoKeys();
    EXPECT_FALSE(Core::Sample(std::vector<Core::SKey<float>>{}, 1.0f));
    EXPECT_EQ(*Core::Sample(keys, -1.0f), glm::vec3(0.0f));
    EXPECT_EQ(*Core::Sample(keys, 0.5f), glm::vec3(25.0f, 0, 0));
    EXPECT_EQ(*Core::Sample(keys, 5.0f), glm::vec3(100.0f, 0, 0));
    EXPECT_EQ(*Core::Sample(TwoKeys(EEase::Step), 1.9f), glm::vec3(0.0f));
}

TEST(TransformAnimationTests, SamplesSegmentWithItsStartEase) {
    const std::vector<Core::SKey<float>> keys{
        {0.0f, 0.0f, EEase::Linear}, {1.0f, 10.0f, EEase::Step}, {2.0f, 20.0f}};
    EXPECT_FLOAT_EQ(*Core::Sample(keys, 0.5f), 5.0f);
    EXPECT_FLOAT_EQ(*Core::Sample(keys, 1.5f), 10.0f);
}

TEST(TransformAnimationTests, PlaybackModesMapTime) {
    EXPECT_FLOAT_EQ(Core::GetSampleTime(EPlayback::Once, 3.0f, 2.0f), 2.0f);
    EXPECT_FLOAT_EQ(Core::GetSampleTime(EPlayback::Loop, 2.5f, 2.0f), 0.5f);
    EXPECT_FLOAT_EQ(Core::GetSampleTime(EPlayback::PingPong, 2.5f, 2.0f), 1.5f);
}

TEST(TransformAnimationTests, RelativeAddsToRestAndAbsoluteReplaces) {
    Core::STransformTracks tracks;
    tracks.position = TwoKeys();
    tracks.rotation = {{0.0f, 0.0f}, {2.0f, 90.0f}};
    tracks.scale = {{0.0f, glm::vec3{2.0f}}};
    Component::SLocalTransform rest;
    rest.position = {10.0f, 20.0f, 3.0f};
    rest.scale = {3.0f, 3.0f, 1.0f};

    const auto relative = Core::ApplyTracks(tracks, rest, true, 2.0f);
    EXPECT_EQ(relative.position, glm::vec3(110.0f, 20.0f, 3.0f));
    EXPECT_EQ(relative.scale, glm::vec3(6.0f, 6.0f, 2.0f));
    EXPECT_NEAR(glm::degrees(glm::roll(relative.rotation)), 90.0f, 1e-3f);

    const auto absolute = Core::ApplyTracks(tracks, rest, false, 2.0f);
    EXPECT_EQ(absolute.position, glm::vec3(100.0f, 0.0f, 0.0f));
    EXPECT_EQ(absolute.scale, glm::vec3(2.0f));

    tracks.scale.clear();
    EXPECT_EQ(Core::ApplyTracks(tracks, rest, false, 1.0f).scale, rest.scale);
}

TEST(TransformAnimationTests, OnceFinishesAndPingPongWraps) {
    Component::STransformAnimator once;
    once.playback = EPlayback::Once;
    once.tracks.position = TwoKeys();
    Core::AdvanceTransformAnimator(once, 3.0f);
    EXPECT_FLOAT_EQ(once.time, 2.0f);
    EXPECT_TRUE(once.finished);
    EXPECT_FALSE(once.playing);

    Component::STransformAnimator pingPong;
    pingPong.playback = EPlayback::PingPong;
    pingPong.tracks.position = TwoKeys();
    Core::AdvanceTransformAnimator(pingPong, 5.0f);
    EXPECT_FLOAT_EQ(pingPong.time, 1.0f);
    EXPECT_TRUE(pingPong.playing);
}

TEST(TransformAnimationTests, SystemCapturesRestAndWritesLocal) {
    Component::CManager components;
    const Core::SEntity entity{0, 0};
    components.GetPool<Component::SLocalTransform>().Create(entity).position = {
        50.0f, 0.0f, 0.0f};
    auto& animator =
        components.GetPool<Component::STransformAnimator>().Create(entity);
    animator.tracks.position = TwoKeys();

    Core::UpdateTransformAnimations(components, 1.0f);
    Core::UpdateTransformAnimations(components, 0.5f);

    const auto& local =
        components.GetPool<Component::SLocalTransform>().Get(entity);
    const auto& after =
        components.GetPool<Component::STransformAnimator>().Get(entity);
    ASSERT_TRUE(after.rest);
    EXPECT_EQ(after.rest->position, glm::vec3(50.0f, 0.0f, 0.0f));
    EXPECT_EQ(local.position, glm::vec3(125.0f, 0.0f, 0.0f));
}

TEST(TransformAnimationTests, ParsesComponentFromJson) {
    Component::CManager components;
    const Core::SEntity entity{0, 0};
    ComponentRegistry::Apply("TransformAnimator", components, entity,
                             nlohmann::json::parse(R"({
        "playback": "pingPong", "relative": false,
        "position": [{"time": 1, "value": [5, 6], "ease": "inOut"},
                     {"time": 0, "value": [1, 2, 3]}],
        "rotation": [{"time": 0, "value": 45}],
        "scale": [{"time": 0, "value": [2, 2]}]
    })"));

    const auto& animator =
        components.GetPool<Component::STransformAnimator>().Get(entity);
    EXPECT_EQ(animator.playback, EPlayback::PingPong);
    EXPECT_FALSE(animator.relative);
    ASSERT_EQ(animator.tracks.position.size(), 2u);
    EXPECT_EQ(animator.tracks.position[0].value, glm::vec3(1, 2, 3));
    EXPECT_EQ(animator.tracks.position[1].value, glm::vec3(5, 6, 0));
    EXPECT_EQ(animator.tracks.position[1].ease, EEase::InOut);
    EXPECT_FLOAT_EQ(animator.tracks.rotation[0].value, 45.0f);
    EXPECT_EQ(animator.tracks.scale[0].value, glm::vec3(2, 2, 1));
}

} // namespace
