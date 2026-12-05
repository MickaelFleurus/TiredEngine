#pragma once
#include <cstddef>
#include <functional>
#include <optional>
#include <span>
#include <string>
#include <unordered_map>
#include <vector>

#include <glm/vec3.hpp>
#include <nlohmann/json.hpp>

#include "engine/component/TransformComponent.h"
#include "engine/core/AssetLibrary.h"
#include "engine/core/Entity.h"
#include "engine/core/Sprite.h"
#include "engine/utils/StringId.h"

namespace Component {
class CManager;
struct SSpriteAnimator;
} // namespace Component

namespace Core {
enum class EPlayback { Loop, Once, PingPong };
enum class EEase { Linear, Step, In, Out, InOut };
enum class ECurve { Linear, Smooth };

NLOHMANN_JSON_SERIALIZE_ENUM(EPlayback, {{EPlayback::Loop, "loop"},
                                         {EPlayback::Once, "once"},
                                         {EPlayback::PingPong, "pingPong"}})
NLOHMANN_JSON_SERIALIZE_ENUM(EEase, {{EEase::Linear, "linear"},
                                     {EEase::Step, "step"},
                                     {EEase::In, "in"},
                                     {EEase::Out, "out"},
                                     {EEase::InOut, "inOut"}})
NLOHMANN_JSON_SERIALIZE_ENUM(ECurve, {{ECurve::Linear, "linear"},
                                      {ECurve::Smooth, "smooth"}})

template <typename Enum>
std::string EnumName(Enum value) {
    return nlohmann::json(value).get<std::string>();
}

struct SClipEvent {
    float time{0.0f};
    CStringId name;
    nlohmann::json data;
};

struct SAnimationEvent {
    SEntity entity;
    CStringId name;
    nlohmann::json data;
};

inline const CStringId kAnimationLooped{"looped"};
inline const CStringId kAnimationFinished{"finished"};

struct SPlayback {
    EPlayback mode{EPlayback::Loop};
    float speed{1.0f};
    bool playing{true};
    bool finished{false};
    float time{0.0f};
};

struct SStep {
    float from{0.0f};
    float to{0.0f};
};

SStep Advance(SPlayback& playback, float duration, float deltaTime);
float GetSampleTime(const SPlayback& playback, float duration);
void Restart(SPlayback& playback);
SPlayback ParsePlaybackSettings(const nlohmann::json& json);
void WritePlaybackSettings(nlohmann::json& json, const SPlayback& playback);
void CollectEvents(SEntity entity, EPlayback mode, float duration, SStep step,
                   std::span<const SClipEvent> clipEvents,
                   std::vector<SAnimationEvent>& events);

struct SAnimationClip {
    std::vector<SSpriteRendering> frames;
    float frameDuration{0.1f};
    std::vector<SClipEvent> events;
};

struct SSpriteAnimation {
    std::unordered_map<CStringId, SAnimationClip, CStringIdHash> clips;
};

using CSpriteAnimationLibrary = CAssetLibrary<SSpriteAnimation>;
using SpriteLookup =
    std::function<std::optional<SSpriteRendering>(const std::string&)>;

SSpriteAnimation ParseSpriteAnimation(const nlohmann::json& json,
                                      const SpriteLookup& lookup);
const SAnimationClip* FindClip(const CSpriteAnimationLibrary& animations,
                               CStringId animation, CStringId clip);
float GetDuration(const SAnimationClip& clip);
std::size_t GetFrameIndex(const SPlayback& playback,
                          const SAnimationClip& clip);
SStep AdvanceAnimator(Component::SSpriteAnimator& animator,
                      const SAnimationClip& clip, float deltaTime);
void UpdateSpriteAnimations(Component::CManager& components,
                            const CSpriteAnimationLibrary& animations,
                            float deltaTime,
                            std::vector<SAnimationEvent>& events);
void PlayAnimation(Component::CManager& components, SEntity entity,
                   CStringId clip, EPlayback mode = EPlayback::Loop);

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
    std::vector<SClipEvent> events;
};

using CTransformClipLibrary = CAssetLibrary<STransformClip>;

float ApplyEase(EEase ease, float t);
std::optional<glm::vec3> Sample(const STrack<glm::vec3>& track, float time);
std::optional<float> Sample(const STrack<float>& track, float time);
float GetDuration(const STransformTracks& tracks);
Component::SLocalTransform SampleOffset(const STransformClip& clip, float time);
STransformClip ParseTransformClip(const nlohmann::json& json);
#ifdef EDITOR_MODE
nlohmann::json SerializeTransformClip(const STransformClip& clip);
#endif
void UpdateTransformAnimations(Component::CManager& components,
                               const CTransformClipLibrary& clips,
                               float deltaTime,
                               std::vector<SAnimationEvent>& events);
} // namespace Core
