#pragma once
#include <filesystem>
#include <optional>
#include <string>
#include <string_view>
#include <unordered_map>
#include <vector>

#include <glm/vec3.hpp>
#include <nlohmann/json.hpp>

#include "engine/component/TransformComponent.h"
#include "engine/utils/StringId.h"

namespace Core {
enum class EEase { Linear, Step, In, Out, InOut };
enum class EPlayback { Once, Loop, PingPong };
enum class ECurve { Linear, Smooth };

template <typename T>
struct SKey {
    float time{0.0f};
    T value{};
    EEase ease{EEase::Linear};
};

template <typename T>
struct STrack {
    std::vector<SKey<T>> keys;
    ECurve curve{ECurve::Linear};
};

struct STransformTracks {
    STrack<glm::vec3> position;
    STrack<float> rotation;
    STrack<glm::vec3> scale;
};

struct STransformClip {
    STransformTracks tracks;
};

float ApplyEase(EEase ease, float t);
std::optional<EEase> ParseEase(std::string_view name);
std::string_view EaseName(EEase ease);
std::optional<EPlayback> ParsePlayback(std::string_view name);
std::string_view PlaybackName(EPlayback playback);
std::optional<ECurve> ParseCurve(std::string_view name);
std::string_view CurveName(ECurve curve);

std::optional<glm::vec3> Sample(const STrack<glm::vec3>& track, float time);
std::optional<float> Sample(const STrack<float>& track, float time);

float GetDuration(const STransformTracks& tracks);
float GetSampleTime(EPlayback playback, float time, float duration);

Component::SLocalTransform SampleOffset(const STransformClip& clip, float time);

STransformClip ParseTransformClip(const nlohmann::json& json);
nlohmann::json SerializeTransformClip(const STransformClip& clip);

class CTransformClipLibrary {
public:
    void Add(CStringId name, STransformClip clip);
    void LoadFolder(const std::filesystem::path& folder);
    const STransformClip* Find(CStringId name) const;
    STransformClip* Find(CStringId name);
    const std::filesystem::path& GetFolder() const {
        return mFolder;
    }
#ifdef EDITOR_MODE
    std::vector<std::string> GetNames() const;
#endif

private:
    std::unordered_map<CStringId, STransformClip, CStringIdHash> mClips;
    std::filesystem::path mFolder;
};
} // namespace Core
