#pragma once
#include <optional>
#include <string>

#include "engine/component/ComponentManager2.h"
#include "engine/component/TransformComponent.h"
#include "engine/core/TransformAnimation.h"
#include "engine/utils/ComponentParserRegistry.h"
#include "engine/utils/StringId.h"

namespace Component {
struct STransformAnimator {
    CStringId clip;
    Core::STransformClip inlineClip;
    Core::EPlayback playback{Core::EPlayback::Loop};
    float speed{1.0f};
    bool playing{true};
    bool finished{false};
    float time{0.0f};
    std::optional<SLocalTransform> rest;
};

static ComponentRegistrar RegisterTransformAnimator(
    "TransformAnimator",
    [](Component::CManager& manager, Core::SEntity e, const nlohmann::json& j) {
        auto& animator = manager.Emplace<STransformAnimator>(e);
        animator.clip = CStringId{j.value("clip", std::string{})};
        animator.inlineClip = Core::ParseTransformClip(j);
        animator.playback =
            Core::ParsePlayback(j.value("playback", std::string{"loop"}))
                .value_or(Core::EPlayback::Loop);
        animator.speed = j.value("speed", 1.0f);
        animator.playing = j.value("playing", true);
    });
} // namespace Component
