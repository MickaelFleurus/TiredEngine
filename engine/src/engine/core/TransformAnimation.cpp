#include "engine/core/TransformAnimation.h"

#include <algorithm>
#include <array>
#include <cmath>
#include <utility>

#include <glm/gtc/quaternion.hpp>

namespace {
constexpr std::array<std::pair<Core::EEase, std::string_view>, 5> kEaseNames{{
    {Core::EEase::Linear, "linear"},
    {Core::EEase::Step, "step"},
    {Core::EEase::In, "in"},
    {Core::EEase::Out, "out"},
    {Core::EEase::InOut, "inOut"},
}};

constexpr std::array<std::pair<Core::EPlayback, std::string_view>, 3>
    kPlaybackNames{{
        {Core::EPlayback::Once, "once"},
        {Core::EPlayback::Loop, "loop"},
        {Core::EPlayback::PingPong, "pingPong"},
    }};

template <typename T>
std::optional<T> SampleKeys(const std::vector<Core::SKey<T>>& keys,
                            float time) {
    if (keys.empty()) {
        return std::nullopt;
    }
    if (time <= keys.front().time) {
        return keys.front().value;
    }
    if (time >= keys.back().time) {
        return keys.back().value;
    }
    const auto next =
        std::ranges::upper_bound(keys, time, {}, &Core::SKey<T>::time);
    const auto& to = *next;
    const auto& from = *std::prev(next);
    const float span = to.time - from.time;
    const float t = span > 0.0f ? (time - from.time) / span : 1.0f;
    const float eased = Core::ApplyEase(from.ease, t);
    return from.value + (to.value - from.value) * eased;
}
} // namespace

namespace Core {

float ApplyEase(EEase ease, float t) {
    t = std::clamp(t, 0.0f, 1.0f);
    switch (ease) {
    case EEase::Step:
        return t < 1.0f ? 0.0f : 1.0f;
    case EEase::In:
        return t * t;
    case EEase::Out:
        return 1.0f - (1.0f - t) * (1.0f - t);
    case EEase::InOut:
        return t * t * (3.0f - 2.0f * t);
    case EEase::Linear:
        break;
    }
    return t;
}

std::optional<EEase> ParseEase(std::string_view name) {
    for (const auto& [ease, easeName] : kEaseNames) {
        if (easeName == name) {
            return ease;
        }
    }
    return std::nullopt;
}

std::string_view EaseName(EEase ease) {
    for (const auto& [value, name] : kEaseNames) {
        if (value == ease) {
            return name;
        }
    }
    return "linear";
}

std::optional<EPlayback> ParsePlayback(std::string_view name) {
    for (const auto& [playback, playbackName] : kPlaybackNames) {
        if (playbackName == name) {
            return playback;
        }
    }
    return std::nullopt;
}

std::string_view PlaybackName(EPlayback playback) {
    for (const auto& [value, name] : kPlaybackNames) {
        if (value == playback) {
            return name;
        }
    }
    return "once";
}

std::optional<glm::vec3> Sample(const std::vector<SKey<glm::vec3>>& keys,
                                float time) {
    return SampleKeys(keys, time);
}

std::optional<float> Sample(const std::vector<SKey<float>>& keys, float time) {
    return SampleKeys(keys, time);
}

float GetDuration(const STransformTracks& tracks) {
    float duration = 0.0f;
    const auto extend = [&duration](const auto& keys) {
        if (!keys.empty()) {
            duration = std::max(duration, keys.back().time);
        }
    };
    extend(tracks.position);
    extend(tracks.rotation);
    extend(tracks.scale);
    return duration;
}

float GetSampleTime(EPlayback playback, float time, float duration) {
    if (duration <= 0.0f) {
        return 0.0f;
    }
    switch (playback) {
    case EPlayback::Loop:
        return time >= duration ? std::fmod(time, duration) : time;
    case EPlayback::PingPong: {
        const float phase = std::fmod(time, 2.0f * duration);
        return phase <= duration ? phase : 2.0f * duration - phase;
    }
    case EPlayback::Once:
        break;
    }
    return std::clamp(time, 0.0f, duration);
}

Component::SLocalTransform ApplyTracks(const STransformTracks& tracks,
                                       const Component::SLocalTransform& rest,
                                       bool relative, float time) {
    Component::SLocalTransform result = rest;
    if (const auto position = Sample(tracks.position, time)) {
        result.position = relative ? rest.position + *position : *position;
    }
    if (const auto angle = Sample(tracks.rotation, time)) {
        const glm::quat twist =
            glm::angleAxis(glm::radians(*angle), glm::vec3{0.0f, 0.0f, 1.0f});
        result.rotation = relative ? rest.rotation * twist : twist;
    }
    if (const auto scale = Sample(tracks.scale, time)) {
        result.scale = relative ? rest.scale * *scale : *scale;
    }
    return result;
}

} // namespace Core
