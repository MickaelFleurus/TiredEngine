#include <glm/gtc/quaternion.hpp>
#include <gtest/gtest.h>

#include "engine/component/ComponentManager2.h"
#include "engine/component/TransformAnimatorComponent.h"
#include "engine/core/Animation.h"
#include "engine/core/EntityManager.h"
#include "engine/core/TransformSystem.h"

namespace {

using Core::ECurve;
using Core::EEase;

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

TEST(TransformAnimationTests, SampleOffsetLeavesMissingTracksAtIdentity) {
    Core::STransformClip clip;
    clip.tracks.position = TwoKeys();
    clip.tracks.rotation = Track({{0.0f, 0.0f}, {2.0f, 90.0f}});

    const auto offset = Core::SampleOffset(clip, 2.0f);
    EXPECT_EQ(offset.position, glm::vec3(100.0f, 0.0f, 0.0f));
    EXPECT_NEAR(glm::degrees(glm::roll(offset.rotation)), 90.0f, 1e-3f);
    EXPECT_EQ(offset.scale, glm::vec3(1.0f));
}

TEST(TransformAnimationTests, OffsetIsAppliedOnTopOfLocalTransform) {
    Component::CManager components;
    Core::CEntityManager entities{components};
    const auto entity = entities.Create(CStringId{"Heart"});
    auto& local =
        components.GetPool<Component::SLocalTransform>().Create(entity);
    local.position = {50.0f, 0.0f, 0.0f};
    local.scale = {2.0f, 2.0f, 1.0f};
    components.GetPool<Component::SWorldTransform>().Create(entity);
    auto& animator =
        components.GetPool<Component::STransformAnimator>().Create(entity);
    animator.clip = CStringId{"slide"};
    Core::STransformClip clip;
    clip.tracks.position = TwoKeys();
    clip.tracks.scale = {{{0.0f, glm::vec3{1.5f}}}};
    Core::CTransformClipLibrary clips;
    clips.Add(CStringId{"slide"}, clip);
    std::vector<Core::SAnimationEvent> events;
    Core::UpdateTransformAnimations(components, clips, 1.5f, events);
    Core::UpdateWorldTransforms(entities, components);

    EXPECT_EQ(
        components.GetPool<Component::SLocalTransform>().Get(entity).position,
        glm::vec3(50.0f, 0.0f, 0.0f));
    const auto& world =
        components.GetPool<Component::SWorldTransform>().Get(entity);
    EXPECT_EQ(world.position, glm::vec3(125.0f, 0.0f, 0.0f));
    EXPECT_EQ(world.scale, glm::vec3(3.0f, 3.0f, 1.5f));
}

TEST(TransformAnimationTests, SharedClipIsUsedAndMissingClipHasNoOffset) {
    Core::CTransformClipLibrary clips;
    Core::STransformClip shared;
    shared.tracks.position = TwoKeys();
    clips.Add(CStringId{"slide"}, shared);

    Component::CManager components;
    auto& animators = components.GetPool<Component::STransformAnimator>();
    const Core::SEntity sliding{0, 0};
    const Core::SEntity missing{1, 0};
    animators.Create(sliding).clip = CStringId{"slide"};
    animators.Create(missing).clip = CStringId{"nothing"};

    std::vector<Core::SAnimationEvent> events;
    Core::UpdateTransformAnimations(components, clips, 1.0f, events);

    EXPECT_EQ(animators.Get(sliding).offset.position,
              glm::vec3(50.0f, 0.0f, 0.0f));
    EXPECT_EQ(animators.Get(missing).offset.position, glm::vec3(0.0f));
}

TEST(TransformAnimationTests, SystemReportsClipEventsWithTheirEntity) {
    Core::CTransformClipLibrary clips;
    Core::STransformClip clip;
    clip.tracks.position = TwoKeys();
    clip.events = {{0.5f, CStringId{"step"}}};
    clips.Add(CStringId{"walk"}, clip);

    Component::CManager components;
    const Core::SEntity entity{4, 0};
    auto& animator =
        components.GetPool<Component::STransformAnimator>().Create(entity);
    animator.clip = CStringId{"walk"};
    animator.playback.mode = Core::EPlayback::Once;

    std::vector<Core::SAnimationEvent> events;
    Core::UpdateTransformAnimations(components, clips, 1.0f, events);
    Core::UpdateTransformAnimations(components, clips, 1.5f, events);

    ASSERT_EQ(events.size(), 2u);
    EXPECT_EQ(events[0].entity, entity);
    EXPECT_EQ(events[0].name, CStringId{"step"});
    EXPECT_EQ(events[1].name, Core::kAnimationFinished);
}

TEST(TransformAnimationTests, ParsesComponentFromJson) {
    Component::CManager components;
    const Core::SEntity entity{0, 0};
    ComponentRegistry::Apply(
        "TransformAnimator", components, entity,
        nlohmann::json::parse(R"({"clip": "bob", "playback": "pingPong"})"));

    const auto& animator =
        components.GetPool<Component::STransformAnimator>().Get(entity);
    EXPECT_EQ(animator.clip, CStringId{"bob"});
    EXPECT_EQ(animator.playback.mode, Core::EPlayback::PingPong);
}

TEST(TransformAnimationTests, ParsesClipFile) {
    const auto clip = Core::ParseTransformClip(nlohmann::json::parse(R"({
        "position": {"curve": "smooth", "keys": [
            {"time": 1, "value": [5, 6], "ease": "inOut"},
            {"time": 0, "value": [1, 2, 3]}]},
        "rotation": [{"time": 0, "value": 45}],
        "scale": [{"time": 0, "value": [2, 2]}],
        "events": [{"time": 0.8, "name": "late", "data": {"sound": "boing"}},
                   {"time": 0.2, "name": "early"}]
    })"));

    ASSERT_EQ(clip.events.size(), 2u);
    EXPECT_EQ(clip.events[0].name, CStringId{"early"});
    EXPECT_FLOAT_EQ(clip.events[1].time, 0.8f);
    EXPECT_TRUE(clip.events[0].data.is_null());
    EXPECT_EQ(clip.events[1].data.value("sound", ""), "boing");
    EXPECT_EQ(clip.tracks.position.curve, ECurve::Smooth);
    ASSERT_EQ(clip.tracks.position.keys.size(), 2u);
    EXPECT_EQ(clip.tracks.position.keys[0].value, glm::vec3(1, 2, 3));
    EXPECT_EQ(clip.tracks.position.keys[1].value, glm::vec3(5, 6, 0));
    EXPECT_EQ(clip.tracks.position.keys[1].ease, EEase::InOut);
    EXPECT_EQ(clip.tracks.rotation.curve, ECurve::Linear);
    EXPECT_FLOAT_EQ(clip.tracks.rotation.keys[0].value, 45.0f);
    EXPECT_EQ(clip.tracks.scale.keys[0].value, glm::vec3(2, 2, 1));
}

#ifdef EDITOR_MODE
TEST(TransformAnimationTests, ClipSurvivesSerializeRoundTrip) {
    Core::STransformClip clip;
    clip.tracks.position = TwoKeys(EEase::Out);
    clip.tracks.position.curve = ECurve::Smooth;
    clip.tracks.rotation = Track({{0.5f, 30.0f, EEase::Step}});
    clip.events = {{0.5f, CStringId{"ping"}, 7},
                   {0.6f, CStringId{"pong"}, nullptr}};

    const auto parsed =
        Core::ParseTransformClip(Core::SerializeTransformClip(clip));

    EXPECT_EQ(parsed.tracks.position.curve, ECurve::Smooth);
    ASSERT_EQ(parsed.tracks.position.keys.size(), 2u);
    EXPECT_EQ(parsed.tracks.position.keys[0].ease, EEase::Out);
    EXPECT_EQ(parsed.tracks.position.keys[1].value, glm::vec3(100, 0, 0));
    ASSERT_EQ(parsed.tracks.rotation.keys.size(), 1u);
    EXPECT_EQ(parsed.tracks.rotation.keys[0].ease, EEase::Step);
    EXPECT_TRUE(parsed.tracks.scale.keys.empty());
    ASSERT_EQ(parsed.events.size(), 2u);
    EXPECT_EQ(parsed.events[0].name, CStringId{"ping"});
    EXPECT_EQ(parsed.events[0].data, 7);
    EXPECT_TRUE(parsed.events[1].data.is_null());
}
#endif

} // namespace
