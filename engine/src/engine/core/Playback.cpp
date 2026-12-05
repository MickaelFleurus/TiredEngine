#include "engine/core/Playback.h"

#include <algorithm>
#include <array>
#include <cmath>
#include <string>
#include <utility>

namespace {
constexpr std::array<std::pair<Core::EPlayback, std::string_view>, 3> kNames{{
    {Core::EPlayback::Once, "once"},
    {Core::EPlayback::Loop, "loop"},
    {Core::EPlayback::PingPong, "pingPong"},
}};
} // namespace

namespace Core {

std::optional<EPlayback> ParsePlayback(std::string_view name) {
    for (const auto& [mode, modeName] : kNames) {
        if (modeName == name) {
            return mode;
        }
    }
    return std::nullopt;
}

std::string_view PlaybackName(EPlayback mode) {
    for (const auto& [value, name] : kNames) {
        if (value == mode) {
            return name;
        }
    }
    return "loop";
}

void Advance(SPlayback& playback, float duration, float deltaTime) {
    if (!playback.playing || duration <= 0.0f) {
        return;
    }
    playback.time += deltaTime * playback.speed;
    if (playback.mode == EPlayback::Once) {
        if (playback.time >= duration || playback.time <= 0.0f) {
            playback.time = std::clamp(playback.time, 0.0f, duration);
            playback.playing = false;
            playback.finished = true;
        }
        return;
    }
    const float period =
        playback.mode == EPlayback::PingPong ? 2.0f * duration : duration;
    playback.time = std::fmod(playback.time, period);
    if (playback.time < 0.0f) {
        playback.time += period;
    }
}

float GetSampleTime(const SPlayback& playback, float duration) {
    if (duration <= 0.0f) {
        return 0.0f;
    }
    if (playback.mode == EPlayback::PingPong) {
        const float phase = std::fmod(playback.time, 2.0f * duration);
        return phase <= duration ? phase : 2.0f * duration - phase;
    }
    if (playback.mode == EPlayback::Loop && playback.time >= duration) {
        return std::fmod(playback.time, duration);
    }
    return std::clamp(playback.time, 0.0f, duration);
}

void Restart(SPlayback& playback) {
    playback.time = 0.0f;
    playback.finished = false;
    playback.playing = true;
}

SPlayback ParsePlaybackSettings(const nlohmann::json& json) {
    SPlayback playback;
    playback.mode = ParsePlayback(json.value("playback", std::string{"loop"}))
                        .value_or(EPlayback::Loop);
    playback.speed = json.value("speed", 1.0f);
    playback.playing = json.value("playing", true);
    return playback;
}

void WritePlaybackSettings(nlohmann::json& json, const SPlayback& playback) {
    json["playback"] = PlaybackName(playback.mode);
    json["speed"] = playback.speed;
    json["playing"] = playback.playing || playback.finished;
}

} // namespace Core
