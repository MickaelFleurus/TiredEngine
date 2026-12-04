#pragma once
#include <optional>
#include <string_view>
#include <vector>

#include <glm/vec3.hpp>

#include "engine/component/TransformComponent.h"

namespace Core {
enum class EEase { Linear, Step, In, Out, InOut };
enum class EPlayback { Once, Loop, PingPong };

template <typename T>
struct SKey {
    float time{0.0f};
    T value{};
    EEase ease{EEase::Linear};
};

struct STransformTracks {
    std::vector<SKey<glm::vec3>> position;
    std::vector<SKey<float>> rotation;
    std::vector<SKey<glm::vec3>> scale;
};

float ApplyEase(EEase ease, float t);
std::optional<EEase> ParseEase(std::string_view name);
std::string_view EaseName(EEase ease);
std::optional<EPlayback> ParsePlayback(std::string_view name);
std::string_view PlaybackName(EPlayback playback);

std::optional<glm::vec3> Sample(const std::vector<SKey<glm::vec3>>& keys,
                                float time);
std::optional<float> Sample(const std::vector<SKey<float>>& keys, float time);

float GetDuration(const STransformTracks& tracks);
float GetSampleTime(EPlayback playback, float time, float duration);

Component::SLocalTransform ApplyTracks(const STransformTracks& tracks,
                                       const Component::SLocalTransform& rest,
                                       bool relative, float time);
} // namespace Core
