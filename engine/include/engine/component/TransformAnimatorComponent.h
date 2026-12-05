#pragma once
#include <string>

#include "engine/component/ComponentManager2.h"
#include "engine/component/TransformComponent.h"
#include "engine/core/Animation.h"
#include "engine/utils/ComponentParserRegistry.h"
#include "engine/utils/StringId.h"

namespace Component {
struct STransformAnimator {
    CStringId clip;
    Core::SPlayback playback;
    SLocalTransform offset;
};

static ComponentRegistrar RegisterTransformAnimator(
    "TransformAnimator",
    [](Component::CManager& manager, Core::SEntity e, const nlohmann::json& j) {
        auto& animator = manager.Emplace<STransformAnimator>(e);
        animator.clip = CStringId{j.value("clip", std::string{})};
        animator.playback = Core::ParsePlaybackSettings(j);
    });
} // namespace Component
