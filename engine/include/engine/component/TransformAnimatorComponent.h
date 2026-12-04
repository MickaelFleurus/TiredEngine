#pragma once
#include <algorithm>
#include <optional>
#include <string>

#include "engine/component/ComponentManager2.h"
#include "engine/component/TransformComponent.h"
#include "engine/core/TransformAnimation.h"
#include "engine/utils/ComponentParserRegistry.h"

namespace Component {
struct STransformAnimator {
    Core::STransformTracks tracks;
    Core::EPlayback playback{Core::EPlayback::Loop};
    bool relative{true};
    float speed{1.0f};
    bool playing{true};
    bool finished{false};
    float time{0.0f};
    std::optional<SLocalTransform> rest;
};

inline glm::vec3 ParseKeyVector(const nlohmann::json& value, float defaultZ) {
    glm::vec3 result{0.0f, 0.0f, defaultZ};
    for (std::size_t i = 0; i < std::min<std::size_t>(value.size(), 3); ++i) {
        result[static_cast<glm::length_t>(i)] = value[i].get<float>();
    }
    return result;
}

template <typename T, typename Parse>
std::vector<Core::SKey<T>> ParseKeys(const nlohmann::json& j, const char* track,
                                     Parse parse) {
    std::vector<Core::SKey<T>> keys;
    if (!j.contains(track)) {
        return keys;
    }
    for (const auto& key : j.at(track)) {
        Core::SKey<T> parsed;
        parsed.time = key.value("time", 0.0f);
        parsed.value = parse(key.at("value"));
        parsed.ease = Core::ParseEase(key.value("ease", std::string{"linear"}))
                          .value_or(Core::EEase::Linear);
        keys.push_back(parsed);
    }
    std::ranges::stable_sort(keys, {}, &Core::SKey<T>::time);
    return keys;
}

static ComponentRegistrar RegisterTransformAnimator(
    "TransformAnimator",
    [](Component::CManager& manager, Core::SEntity e, const nlohmann::json& j) {
        auto& animator = manager.Emplace<STransformAnimator>(e);
        animator.playback =
            Core::ParsePlayback(j.value("playback", std::string{"loop"}))
                .value_or(Core::EPlayback::Loop);
        animator.relative = j.value("relative", true);
        animator.speed = j.value("speed", 1.0f);
        animator.playing = j.value("playing", true);
        animator.tracks.position =
            ParseKeys<glm::vec3>(j, "position", [](const nlohmann::json& v) {
                return ParseKeyVector(v, 0.0f);
            });
        animator.tracks.rotation =
            ParseKeys<float>(j, "rotation", [](const nlohmann::json& v) {
                return v.get<float>();
            });
        animator.tracks.scale =
            ParseKeys<glm::vec3>(j, "scale", [](const nlohmann::json& v) {
                return ParseKeyVector(v, 1.0f);
            });
    });
} // namespace Component
