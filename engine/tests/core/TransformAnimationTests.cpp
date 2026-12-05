#include <glm/gtc/quaternion.hpp>
#include <gtest/gtest.h>

#include "engine/component/ComponentManager2.h"
#include "engine/component/TransformAnimatorComponent.h"
#include "engine/core/TransformAnimation.h"
#include "engine/core/TransformAnimatorSystem.h"

namespace {

using Core::ECurve;
using Core::EEase;
using Core::EPlayback;

Core::STrack<glm::vec3> TwoKeys(EEase ease = EEase::Linear) {
    return {{{0.0f, glm::vec3{0.0f}, ease}, {2.0f, glm::vec3{100.0f, 0, 0}}}};
}

Core::STrack<float> Track(std::vector<Core::SKey<float>> keys,
                          ECurve curve = ECurve::Linear) {
    return {std::move(keys), curve};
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
    const auto track = TwoKeys();
    EXPECT_FALSE(Core::Sample(Core::STrack<float>{}, 1.0f));
    EXPECT_EQ(*Core::Sample(track, -1.0f), glm::vec3(0.0f));
    EXPECT_EQ(*Core::Sample(track, 0.5f), glm::vec3(25.0f, 0, 0));
    EXPECT_EQ(*Core::Sample(track, 5.0f), glm::vec3(100.0f, 0, 0));
    EXPECT_EQ(*Core::Sample(TwoKeys(EEase::Step), 1.9f), glm::vec3(0.0f));
}

TEST(TransformAnimationTests, SamplesSegmentWithItsStartEase) {
    const auto track = Track({{0.0f, 0.0f, EEase::Linear},
                              {1.0f, 10.0f, EEase::Step},
                              {2.0f, 20.0f}});
    EXPECT_FLOAT_EQ(*Core::Sample(track, 0.5f), 5.0f);
    EXPECT_FLOAT_EQ(*Core::Sample(track, 1.5f), 10.0f);
}

TEST(TransformAnimationTests, SmoothCurvePassesThroughKeys) {
    const auto smooth =
        Track({{0.0f, 0.0f}, {1.0f, 10.0f}, {2.0f, 0.0f}, {3.0f, 10.0f}},
              ECurve::Smooth);
    for (const float time : {0.0f, 1.0f, 2.0f, 3.0f}) {
        const float expected = static_cast<int>(time) % 2 == 0 ? 0.0f : 10.0f;
        EXPECT_NEAR(*Core::Sample(smooth, time), expected, 1e-4f);
    }
}

TEST(TransformAnimationTests, SmoothCurveIsStraightOnEvenSpacing) {
    const auto smooth =
        Track({{0.0f, 0.0f}, {1.0f, 10.0f}, {2.0f, 20.0f}}, ECurve::Smooth);
    EXPECT_NEAR(*Core::Sample(smooth, 0.5f), 5.0f, 1e-4f);
    EXPECT_NEAR(*Core::Sample(smooth, 1.25f), 12.5f, 1e-4f);
}

TEST(TransformAnimationTests, SmoothCurveRoundsCorners) {
    const auto linear = Track({{0.0f, 0.0f}, {1.0f, 10.0f}, {2.0f, 0.0f}});
    auto smooth = linear;
    smooth.curve = ECurve::Smooth;
    EXPECT_FLOAT_EQ(*Core::Sample(linear, 0.9f), 9.0f);
    EXPECT_GT(*Core::Sample(smooth, 0.9f), 9.0f);
    EXPECT_LT(*Core::Sample(smooth, 0.9f), 10.0f);
}

TEST(TransformAnimationTests, PlaybackModesMapTime) {
    EXPECT_FLOAT_EQ(Core::GetSampleTime(EPlayback::Once, 3.0f, 2.0f), 2.0f);
    EXPECT_FLOAT_EQ(Core::GetSampleTime(EPlayback::Loop, 2.5f, 2.0f), 0.5f);
    EXPECT_FLOAT_EQ(Core::GetSampleTime(EPlayback::PingPong, 2.5f, 2.0f), 1.5f);
}

TEST(TransformAnimationTests, RelativeAddsToRestAndAbsoluteReplaces) {
    Core::STransformClip clip;
    clip.tracks.position = TwoKeys();
    clip.tracks.rotation = Track({{0.0f, 0.0f}, {2.0f, 90.0f}});
    clip.tracks.scale = {{{0.0f, glm::vec3{2.0f}}}};
    Component::SLocalTransform rest;
    rest.position = {10.0f, 20.0f, 3.0f};
    rest.scale = {3.0f, 3.0f, 1.0f};

    const auto relative = Core::ApplyClip(clip, rest, 2.0f);
    EXPECT_EQ(relative.position, glm::vec3(110.0f, 20.0f, 3.0f));
    EXPECT_EQ(relative.scale, glm::vec3(6.0f, 6.0f, 2.0f));
    EXPECT_NEAR(glm::degrees(glm::roll(relative.rotation)), 90.0f, 1e-3f);

    clip.relative = false;
    const auto absolute = Core::ApplyClip(clip, rest, 2.0f);
    EXPECT_EQ(absolute.position, glm::vec3(100.0f, 0.0f, 0.0f));
    EXPECT_EQ(absolute.scale, glm::vec3(2.0f));

    clip.tracks.scale.keys.clear();
    EXPECT_EQ(Core::ApplyClip(clip, rest, 1.0f).scale, rest.scale);
}

TEST(TransformAnimationTests, OnceFinishesAndPingPongWraps) {
    Component::STransformAnimator once;
    once.playback = EPlayback::Once;
    Core::AdvanceTransformAnimator(once, 2.0f, 3.0f);
    EXPECT_FLOAT_EQ(once.time, 2.0f);
    EXPECT_TRUE(once.finished);
    EXPECT_FALSE(once.playing);

    Component::STransformAnimator pingPong;
    pingPong.playback = EPlayback::PingPong;
    Core::AdvanceTransformAnimator(pingPong, 2.0f, 5.0f);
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
    animator.inlineClip.tracks.position = TwoKeys();

    const Core::CTransformClipLibrary clips;
    Core::UpdateTransformAnimations(components, clips, 1.0f);
    Core::UpdateTransformAnimations(components, clips, 0.5f);

    const auto& local =
        components.GetPool<Component::SLocalTransform>().Get(entity);
    const auto& after =
        components.GetPool<Component::STransformAnimator>().Get(entity);
    ASSERT_TRUE(after.rest);
    EXPECT_EQ(after.rest->position, glm::vec3(50.0f, 0.0f, 0.0f));
    EXPECT_EQ(local.position, glm::vec3(125.0f, 0.0f, 0.0f));
}

TEST(TransformAnimationTests, SharedClipIsUsedAndMissingClipRestsInPlace) {
    Core::CTransformClipLibrary clips;
    Core::STransformClip shared;
    shared.tracks.position = TwoKeys();
    clips.Add(CStringId{"slide"}, shared);

    Component::CManager components;
    auto& locals = components.GetPool<Component::SLocalTransform>();
    auto& animators = components.GetPool<Component::STransformAnimator>();
    const Core::SEntity sliding{0, 0};
    const Core::SEntity missing{1, 0};
    locals.Create(sliding);
    locals.Create(missing).position = {7.0f, 0.0f, 0.0f};
    animators.Create(sliding).clip = CStringId{"slide"};
    animators.Create(missing).clip = CStringId{"nothing"};

    Core::UpdateTransformAnimations(components, clips, 1.0f);

    EXPECT_EQ(locals.Get(sliding).position, glm::vec3(50.0f, 0.0f, 0.0f));
    EXPECT_EQ(locals.Get(missing).position, glm::vec3(7.0f, 0.0f, 0.0f));
}

TEST(TransformAnimationTests, ParsesComponentFromJson) {
    Component::CManager components;
    const Core::SEntity entity{0, 0};
    ComponentRegistry::Apply("TransformAnimator", components, entity,
                             nlohmann::json::parse(R"({
        "playback": "pingPong", "relative": false, "clip": "bob",
        "position": {"curve": "smooth", "keys": [
            {"time": 1, "value": [5, 6], "ease": "inOut"},
            {"time": 0, "value": [1, 2, 3]}]},
        "rotation": [{"time": 0, "value": 45}],
        "scale": [{"time": 0, "value": [2, 2]}]
    })"));

    const auto& animator =
        components.GetPool<Component::STransformAnimator>().Get(entity);
    const auto& clip = animator.inlineClip;
    EXPECT_EQ(animator.clip, CStringId{"bob"});
    EXPECT_EQ(animator.playback, EPlayback::PingPong);
    EXPECT_FALSE(clip.relative);
    EXPECT_EQ(clip.tracks.position.curve, ECurve::Smooth);
    ASSERT_EQ(clip.tracks.position.keys.size(), 2u);
    EXPECT_EQ(clip.tracks.position.keys[0].value, glm::vec3(1, 2, 3));
    EXPECT_EQ(clip.tracks.position.keys[1].value, glm::vec3(5, 6, 0));
    EXPECT_EQ(clip.tracks.position.keys[1].ease, EEase::InOut);
    EXPECT_EQ(clip.tracks.rotation.curve, ECurve::Linear);
    EXPECT_FLOAT_EQ(clip.tracks.rotation.keys[0].value, 45.0f);
    EXPECT_EQ(clip.tracks.scale.keys[0].value, glm::vec3(2, 2, 1));
}

TEST(TransformAnimationTests, ClipSurvivesSerializeRoundTrip) {
    Core::STransformClip clip;
    clip.relative = false;
    clip.tracks.position = TwoKeys(EEase::Out);
    clip.tracks.position.curve = ECurve::Smooth;
    clip.tracks.rotation = Track({{0.5f, 30.0f, EEase::Step}});

    const auto parsed =
        Core::ParseTransformClip(Core::SerializeTransformClip(clip));

    EXPECT_FALSE(parsed.relative);
    EXPECT_EQ(parsed.tracks.position.curve, ECurve::Smooth);
    ASSERT_EQ(parsed.tracks.position.keys.size(), 2u);
    EXPECT_EQ(parsed.tracks.position.keys[0].ease, EEase::Out);
    EXPECT_EQ(parsed.tracks.position.keys[1].value, glm::vec3(100, 0, 0));
    ASSERT_EQ(parsed.tracks.rotation.keys.size(), 1u);
    EXPECT_EQ(parsed.tracks.rotation.keys[0].ease, EEase::Step);
    EXPECT_TRUE(parsed.tracks.scale.keys.empty());
}

} // namespace
