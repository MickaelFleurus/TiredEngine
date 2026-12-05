#pragma once
#include <optional>
#include <string_view>

#include <nlohmann/json.hpp>

namespace Core {
enum class EPlayback { Once, Loop, PingPong };

struct SPlayback {
    EPlayback mode{EPlayback::Loop};
    float speed{1.0f};
    bool playing{true};
    bool finished{false};
    float time{0.0f};
};

std::optional<EPlayback> ParsePlayback(std::string_view name);
std::string_view PlaybackName(EPlayback mode);

void Advance(SPlayback& playback, float duration, float deltaTime);
float GetSampleTime(const SPlayback& playback, float duration);
void Restart(SPlayback& playback);

SPlayback ParsePlaybackSettings(const nlohmann::json& json);
void WritePlaybackSettings(nlohmann::json& json, const SPlayback& playback);
} // namespace Core
