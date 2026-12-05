#include "engine/core/TransformAnimation.h"

#include <algorithm>
#include <array>
#include <cmath>
#include <fstream>
#include <utility>

#include <glm/gtc/quaternion.hpp>

#include "engine/utils/Logger.h"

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

constexpr std::array<std::pair<Core::ECurve, std::string_view>, 2> kCurveNames{{
    {Core::ECurve::Linear, "linear"},
    {Core::ECurve::Smooth, "smooth"},
}};

template <typename Enum, std::size_t N>
std::optional<Enum>
FindByName(const std::array<std::pair<Enum, std::string_view>, N>& names,
           std::string_view name) {
    for (const auto& [value, valueName] : names) {
        if (valueName == name) {
            return value;
        }
    }
    return std::nullopt;
}

template <typename Enum, std::size_t N>
std::string_view
FindName(const std::array<std::pair<Enum, std::string_view>, N>& names,
         Enum value) {
    for (const auto& [candidate, name] : names) {
        if (candidate == value) {
            return name;
        }
    }
    return names.front().second;
}

template <typename T>
T GetTangent(const std::vector<Core::SKey<T>>& keys, std::size_t index) {
    const std::size_t before = index == 0 ? 0 : index - 1;
    const std::size_t after = std::min(index + 1, keys.size() - 1);
    const float span = keys[after].time - keys[before].time;
    if (span <= 0.0f) {
        return T{};
    }
    return (keys[after].value - keys[before].value) / span;
}

template <typename T>
std::optional<T> SampleTrack(const Core::STrack<T>& track, float time) {
    const auto& keys = track.keys;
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
    const auto toIndex = static_cast<std::size_t>(next - keys.begin());
    const auto& to = keys[toIndex];
    const auto& from = keys[toIndex - 1];
    const float span = to.time - from.time;
    const float t = span > 0.0f ? (time - from.time) / span : 1.0f;
    const float u = Core::ApplyEase(from.ease, t);

    if (track.curve == Core::ECurve::Linear) {
        return from.value + (to.value - from.value) * u;
    }
    const float u2 = u * u;
    const float u3 = u2 * u;
    const T startTangent = GetTangent(keys, toIndex - 1) * span;
    const T endTangent = GetTangent(keys, toIndex) * span;
    return from.value * (2.0f * u3 - 3.0f * u2 + 1.0f) +
           startTangent * (u3 - 2.0f * u2 + u) +
           to.value * (-2.0f * u3 + 3.0f * u2) + endTangent * (u3 - u2);
}

glm::vec3 ParseVector(const nlohmann::json& value, float defaultZ) {
    glm::vec3 result{0.0f, 0.0f, defaultZ};
    const std::size_t count = std::min<std::size_t>(value.size(), 3);
    for (std::size_t i = 0; i < count; ++i) {
        result[static_cast<glm::length_t>(i)] = value[i].get<float>();
    }
    return result;
}

template <typename T, typename Parse>
Core::STrack<T> ParseTrack(const nlohmann::json& json, const char* name,
                           Parse parse) {
    Core::STrack<T> track;
    const auto found = json.find(name);
    if (found == json.end()) {
        return track;
    }
    const nlohmann::json* keys = &*found;
    if (found->is_object()) {
        track.curve =
            Core::ParseCurve(found->value("curve", std::string{"linear"}))
                .value_or(Core::ECurve::Linear);
        const auto list = found->find("keys");
        if (list == found->end()) {
            return track;
        }
        keys = &*list;
    }
    for (const auto& key : *keys) {
        Core::SKey<T> parsed;
        parsed.time = key.value("time", 0.0f);
        parsed.value = parse(key.at("value"));
        parsed.ease = Core::ParseEase(key.value("ease", std::string{"linear"}))
                          .value_or(Core::EEase::Linear);
        track.keys.push_back(parsed);
    }
    std::ranges::stable_sort(track.keys, {}, &Core::SKey<T>::time);
    return track;
}

template <typename T, typename Write>
nlohmann::json SerializeTrack(const Core::STrack<T>& track, Write write) {
    nlohmann::json keys = nlohmann::json::array();
    for (const auto& key : track.keys) {
        keys.push_back({{"time", key.time},
                        {"value", write(key.value)},
                        {"ease", Core::EaseName(key.ease)}});
    }
    if (track.curve == Core::ECurve::Linear) {
        return keys;
    }
    return {{"curve", Core::CurveName(track.curve)}, {"keys", keys}};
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
    return FindByName(kEaseNames, name);
}

std::string_view EaseName(EEase ease) {
    return FindName(kEaseNames, ease);
}

std::optional<EPlayback> ParsePlayback(std::string_view name) {
    return FindByName(kPlaybackNames, name);
}

std::string_view PlaybackName(EPlayback playback) {
    return FindName(kPlaybackNames, playback);
}

std::optional<ECurve> ParseCurve(std::string_view name) {
    return FindByName(kCurveNames, name);
}

std::string_view CurveName(ECurve curve) {
    return FindName(kCurveNames, curve);
}

std::optional<glm::vec3> Sample(const STrack<glm::vec3>& track, float time) {
    return SampleTrack(track, time);
}

std::optional<float> Sample(const STrack<float>& track, float time) {
    return SampleTrack(track, time);
}

float GetDuration(const STransformTracks& tracks) {
    float duration = 0.0f;
    const auto extend = [&duration](const auto& track) {
        if (!track.keys.empty()) {
            duration = std::max(duration, track.keys.back().time);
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

Component::SLocalTransform ApplyClip(const STransformClip& clip,
                                     const Component::SLocalTransform& rest,
                                     float time) {
    Component::SLocalTransform result = rest;
    const auto& tracks = clip.tracks;
    if (const auto position = Sample(tracks.position, time)) {
        result.position = clip.relative ? rest.position + *position : *position;
    }
    if (const auto angle = Sample(tracks.rotation, time)) {
        const glm::quat twist =
            glm::angleAxis(glm::radians(*angle), glm::vec3{0.0f, 0.0f, 1.0f});
        result.rotation = clip.relative ? rest.rotation * twist : twist;
    }
    if (const auto scale = Sample(tracks.scale, time)) {
        result.scale = clip.relative ? rest.scale * *scale : *scale;
    }
    return result;
}

STransformClip ParseTransformClip(const nlohmann::json& json) {
    STransformClip clip;
    clip.relative = json.value("relative", true);
    clip.tracks.position =
        ParseTrack<glm::vec3>(json, "position", [](const nlohmann::json& v) {
            return ParseVector(v, 0.0f);
        });
    clip.tracks.rotation =
        ParseTrack<float>(json, "rotation", [](const nlohmann::json& v) {
            return v.get<float>();
        });
    clip.tracks.scale =
        ParseTrack<glm::vec3>(json, "scale", [](const nlohmann::json& v) {
            return ParseVector(v, 1.0f);
        });
    return clip;
}

nlohmann::json SerializeTransformClip(const STransformClip& clip) {
    const auto vector = [](const glm::vec3& v) {
        return nlohmann::json{v.x, v.y, v.z};
    };
    nlohmann::json data = {{"relative", clip.relative}};
    const auto& tracks = clip.tracks;
    if (!tracks.position.keys.empty()) {
        data["position"] = SerializeTrack(tracks.position, vector);
    }
    if (!tracks.rotation.keys.empty()) {
        data["rotation"] =
            SerializeTrack(tracks.rotation, [](float v) { return v; });
    }
    if (!tracks.scale.keys.empty()) {
        data["scale"] = SerializeTrack(tracks.scale, vector);
    }
    return data;
}

void CTransformClipLibrary::Add(CStringId name, STransformClip clip) {
    mClips.insert_or_assign(name, std::move(clip));
}

void CTransformClipLibrary::LoadFolder(const std::filesystem::path& folder) {
    mClips.clear();
    std::error_code error;
    if (!std::filesystem::is_directory(folder, error)) {
        return;
    }
    for (const auto& entry : std::filesystem::directory_iterator{folder}) {
        if (entry.path().extension() != ".json") {
            continue;
        }
        std::ifstream input(entry.path());
        const auto json = nlohmann::json::parse(input, nullptr, false);
        if (json.is_discarded()) {
            LOG_ERROR("Could not parse transform clip {}",
                      entry.path().string());
            continue;
        }
        Add(CStringId{entry.path().stem().string()}, ParseTransformClip(json));
    }
}

const STransformClip* CTransformClipLibrary::Find(CStringId name) const {
    const auto it = mClips.find(name);
    return it == mClips.end() ? nullptr : &it->second;
}

#ifdef EDITOR_MODE
std::vector<std::string> CTransformClipLibrary::GetNames() const {
    std::vector<std::string> names;
    for (const auto& [name, clip] : mClips) {
        names.push_back(name.GetName());
    }
    std::ranges::sort(names);
    return names;
}
#endif

} // namespace Core
