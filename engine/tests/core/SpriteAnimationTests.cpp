#include <gtest/gtest.h>

#include "engine/component/ComponentManager2.h"
#include "engine/component/UiComponents.h"
#include "engine/core/Animation.h"
#include "engine/utils/ComponentParserRegistry.h"

namespace {

std::optional<Core::SSpriteRendering> FakeLookup(const std::string& name) {
    if (!name.starts_with("hero/")) {
        return std::nullopt;
    }
    Core::SSpriteRendering sprite;
    sprite.id = name.back() - '0';
    return sprite;
}

Core::SAnimationClip MakeClip(std::size_t frames) {
    Core::SAnimationClip clip;
    clip.frameDuration = 0.1f;
    for (std::size_t i = 0; i < frames; ++i) {
        clip.frames.push_back({.id = i});
    }
    return clip;
}

TEST(SpriteAnimationTests, ParsesClipsWithAtlasPrefix) {
    const auto json = nlohmann::json::parse(R"({
        "atlas": "hero",
        "clips": {
            "walk": { "frames": ["walk_0", "walk_1", "walk_2"], "fps": 12,
                      "events": [{ "frame": 2, "name": "step", "data": "left" }] },
            "hit": { "frames": ["hit_0"], "fps": 5 }
        }
    })");
    const auto animation = Core::ParseSpriteAnimation(json, FakeLookup);

    ASSERT_EQ(animation.clips.size(), 2u);
    const auto& walk = animation.clips.at(CStringId{"walk"});
    ASSERT_EQ(walk.frames.size(), 3u);
    EXPECT_EQ(walk.frames[2].id, 2u);
    EXPECT_FLOAT_EQ(walk.frameDuration, 1.0f / 12.0f);
    ASSERT_EQ(walk.events.size(), 1u);
    EXPECT_FLOAT_EQ(walk.events[0].time, 2.0f / 12.0f);
    EXPECT_EQ(walk.events[0].data, "left");
}

TEST(SpriteAnimationTests, SkipsMissingFramesAndEmptyClips) {
    const auto json = nlohmann::json::parse(R"({
        "clips": {
            "idle": { "frames": ["hero/idle_0", "other/idle_1"] },
            "broken": { "frames": ["other/x_0"] }
        }
    })");
    const auto animation = Core::ParseSpriteAnimation(json, FakeLookup);

    ASSERT_EQ(animation.clips.size(), 1u);
    EXPECT_EQ(animation.clips.at(CStringId{"idle"}).frames.size(), 1u);
}

TEST(SpriteAnimationTests, FrameFollowsPlaybackTime) {
    const auto clip = MakeClip(4);
    Component::SSpriteAnimator animator;

    Core::AdvanceAnimator(animator, clip, 0.25f);
    ASSERT_TRUE(animator.current);
    EXPECT_EQ(animator.current->id, 2u);

    Core::AdvanceAnimator(animator, clip, 0.2f);
    EXPECT_EQ(animator.current->id, 0u);
}

TEST(SpriteAnimationTests, OnceStopsOnLastFrame) {
    const auto clip = MakeClip(3);
    Component::SSpriteAnimator animator;
    animator.playback.mode = Core::EPlayback::Once;

    Core::AdvanceAnimator(animator, clip, 1.0f);
    EXPECT_EQ(animator.current->id, 2u);
    EXPECT_TRUE(animator.playback.finished);
}

TEST(SpriteAnimationTests, PingPongPlaysBackwards) {
    const auto clip = MakeClip(4);
    Component::SSpriteAnimator animator;
    animator.playback.mode = Core::EPlayback::PingPong;

    Core::AdvanceAnimator(animator, clip, 0.65f);
    EXPECT_EQ(animator.current->id, 1u);
}

TEST(SpriteAnimationTests, PlayRestartsOnlyWhenClipOrModeChanges) {
    Component::CManager components;
    const Core::SEntity entity{0, 0};
    auto& pool = components.GetPool<Component::SSpriteAnimator>();
    auto& animator = pool.Create(entity);
    animator.clip = CStringId{"walk"};
    animator.playback.time = 0.3f;

    Core::PlayAnimation(components, entity, CStringId{"walk"});
    EXPECT_FLOAT_EQ(pool.Get(entity).playback.time, 0.3f);

    Core::PlayAnimation(components, entity, CStringId{"hit"},
                        Core::EPlayback::Once);
    const auto& played = pool.Get(entity);
    EXPECT_EQ(played.clip, CStringId{"hit"});
    EXPECT_EQ(played.playback.mode, Core::EPlayback::Once);
    EXPECT_FLOAT_EQ(played.playback.time, 0.0f);
}

TEST(SpriteAnimationTests, AnimatorLoadsDisplaySettings) {
    Component::CManager components;
    const Core::SEntity entity{0, 0};
    ComponentRegistry::Apply("SpriteAnimator", components, entity,
                             nlohmann::json::parse(R"({
        "animation": "heart", "clip": "fill",
        "size": [96, 48], "anchor": [0.5, 0.5], "color": [1, 0, 0, 1]
    })"));

    const auto& animator =
        components.GetPool<Component::SSpriteAnimator>().Get(entity);
    EXPECT_EQ(animator.clip, CStringId{"fill"});
    EXPECT_EQ(animator.size, glm::vec2(96.0f, 48.0f));
    EXPECT_EQ(animator.anchor, glm::vec2(0.5f, 0.5f));
    EXPECT_EQ(animator.color, glm::vec4(1.0f, 0.0f, 0.0f, 1.0f));
}

TEST(SpriteAnimationTests, AnimatorReplacesSpriteWhenLoaded) {
    Component::CManager components;
    const Core::SEntity entity{0, 0};
    const auto sprite = nlohmann::json::parse(R"({"path": "heart/a.png"})");
    const auto animator = nlohmann::json::parse(R"({"animation": "heart"})");

    ComponentRegistry::Apply("SpriteRenderer", components, entity, sprite);
    ComponentRegistry::Apply("SpriteAnimator", components, entity, animator);
    EXPECT_FALSE(components.GetPool<Component::SSprite>().Has(entity));
    EXPECT_TRUE(components.GetPool<Component::SSpriteAnimator>().Has(entity));

    ComponentRegistry::Apply("SpriteRenderer", components, entity, sprite);
    EXPECT_FALSE(components.GetPool<Component::SSprite>().Has(entity));
}

TEST(SpriteAnimationTests, SystemUsesLibraryAndClearsUnknownClips) {
    Core::CSpriteAnimationLibrary library;
    Core::SSpriteAnimation animation;
    animation.clips.emplace(CStringId{"walk"}, MakeClip(4));
    library.Add(CStringId{"hero"}, std::move(animation));

    Component::CManager components;
    auto& pool = components.GetPool<Component::SSpriteAnimator>();
    const Core::SEntity walking{0, 0};
    const Core::SEntity unknown{1, 0};
    auto& walker = pool.Create(walking);
    walker.animation = CStringId{"hero"};
    walker.clip = CStringId{"walk"};
    auto& missing = pool.Create(unknown);
    missing.animation = CStringId{"hero"};
    missing.clip = CStringId{"jump"};
    missing.current = Core::SSpriteRendering{};

    std::vector<Core::SAnimationEvent> events;
    Core::UpdateSpriteAnimations(components, library, 0.15f, events);

    ASSERT_TRUE(pool.Get(walking).current);
    EXPECT_EQ(pool.Get(walking).current->id, 1u);
    EXPECT_FALSE(pool.Get(unknown).current);
}

} // namespace
