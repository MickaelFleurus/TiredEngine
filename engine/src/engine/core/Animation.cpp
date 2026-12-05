#include "engine/core/Animation.h"

#include <algorithm>
#include <cmath>

#include <glm/gtc/quaternion.hpp>

#include "engine/component/ComponentManager2.h"
#include "engine/component/TransformAnimatorComponent.h"
#include "engine/component/UiComponents.h"
#include "engine/utils/Logger.h"

namespace {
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
        track.curve = found->value("curve", Core::ECurve::Linear);
        keys = &found->at("keys");
    }
    for (const auto& key : *keys) {
        track.keys.push_back({key.value("time", 0.0f), parse(key.at("value")),
                              key.value("ease", Core::EEase::Linear)});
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
                        {"ease", key.ease}});
    }
    if (track.curve == Core::ECurve::Linear) {
        return keys;
    }
    return {{"curve", track.curve}, {"keys", keys}};
}
} // namespace

namespace Core {

SStep Advance(SPlayback& playback, float duration, float deltaTime) {
    SStep step{playback.time, playback.time};
    if (!playback.playing || duration <= 0.0f) {
        return step;
    }
    playback.time += deltaTime * playback.speed;
    step.to = playback.time;
    if (playback.mode == EPlayback::Once) {
        if (playback.time >= duration || playback.time <= 0.0f) {
            playback.time = std::clamp(playback.time, 0.0f, duration);
            playback.playing = false;
            playback.finished = true;
        }
        return step;
    }
    const float period =
        playback.mode == EPlayback::PingPong ? 2.0f * duration : duration;
    playback.time = std::fmod(playback.time, period);
    if (playback.time < 0.0f) {
        playback.time += period;
    }
    return step;
}

void CollectEvents(SEntity entity, EPlayback mode, float duration, SStep step,
                   std::span<const SClipEvent> clipEvents,
                   std::vector<SAnimationEvent>& events) {
    if (step.from == step.to || duration <= 0.0f) {
        return;
    }
    const bool forward = step.to > step.from;
    const bool fromStart = forward && step.from == 0.0f;
    const float low = std::min(step.from, step.to);
    const float high = std::max(step.from, step.to);
    const auto crossed = [&](float position, bool includeStart) {
        if (includeStart && fromStart && position == 0.0f) {
            return true;
        }
        return forward ? position > low && position <= high
                       : position >= low && position < high;
    };

    const float period =
        mode == EPlayback::PingPong ? 2.0f * duration : duration;
    struct SHit {
        float position;
        CStringId name;
        const nlohmann::json* data;
    };
    std::vector<SHit> hits;
    const auto add = [&](float base, CStringId name, const nlohmann::json* data,
                         bool includeStart) {
        if (mode == EPlayback::Once) {
            if (crossed(base, includeStart)) {
                hits.push_back({base, name, data});
            }
            return;
        }
        const auto first = static_cast<long>(std::floor((low - base) / period));
        const auto last = static_cast<long>(std::ceil((high - base) / period));
        for (long cycle = first; cycle <= last; ++cycle) {
            const float position = base + static_cast<float>(cycle) * period;
            if (crossed(position, includeStart)) {
                hits.push_back({position, name, data});
            }
        }
    };

    if (mode != EPlayback::Once) {
        add(0.0f, kAnimationLooped, nullptr, false);
    }
    for (const auto& event : clipEvents) {
        add(event.time, event.name, &event.data, true);
        if (mode == EPlayback::PingPong && event.time > 0.0f &&
            event.time < duration) {
            add(period - event.time, event.name, &event.data, false);
        }
    }
    if (mode == EPlayback::Once) {
        add(forward ? duration : 0.0f, kAnimationFinished, nullptr, false);
    }

    std::ranges::stable_sort(hits, [forward](const SHit& a, const SHit& b) {
        return forward ? a.position < b.position : a.position > b.position;
    });
    for (const auto& hit : hits) {
        events.push_back(
            {entity, hit.name, hit.data ? *hit.data : nlohmann::json{}});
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
    playback.mode = json.value("playback", EPlayback::Loop);
    playback.speed = json.value("speed", 1.0f);
    playback.playing = json.value("playing", true);
    return playback;
}

void WritePlaybackSettings(nlohmann::json& json, const SPlayback& playback) {
    json["playback"] = playback.mode;
    json["speed"] = playback.speed;
    json["playing"] = playback.playing || playback.finished;
}

SSpriteAnimation ParseSpriteAnimation(const nlohmann::json& json,
                                      const SpriteLookup& lookup) {
    SSpriteAnimation animation;
    const auto clips = json.find("clips");
    if (clips == json.end() || !clips->is_object()) {
        return animation;
    }
    const std::string atlas = json.value("atlas", std::string{});
    const std::string prefix = atlas.empty() ? std::string{} : atlas + "/";

    for (const auto& [clipName, clipData] : clips->items()) {
        SAnimationClip clip;
        const float fps = clipData.value("fps", 10.0f);
        clip.frameDuration = fps > 0.0f ? 1.0f / fps : 0.0f;

        for (const auto& frame :
             clipData.value("frames", std::vector<std::string>{})) {
            const auto sprite = lookup(prefix + frame);
            if (!sprite) {
                LOG_ERROR("Animation clip '{}' uses unknown sprite '{}'",
                          clipName, prefix + frame);
                continue;
            }
            clip.frames.push_back(*sprite);
        }
        if (clip.frames.empty()) {
            LOG_ERROR("Animation clip '{}' has no usable frames", clipName);
            continue;
        }
        for (const auto& event :
             clipData.value("events", nlohmann::json::array())) {
            clip.events.push_back(
                {event.value("frame", 0.0f) * clip.frameDuration,
                 CStringId{event.value("name", std::string{})},
                 event.value("data", nlohmann::json{})});
        }
        animation.clips.emplace(CStringId{clipName}, std::move(clip));
    }
    return animation;
}

const SAnimationClip* FindClip(const CSpriteAnimationLibrary& animations,
                               CStringId animation, CStringId clip) {
    const auto* found = animations.Find(animation);
    if (!found) {
        return nullptr;
    }
    const auto it = found->clips.find(clip);
    return it == found->clips.end() ? nullptr : &it->second;
}

float GetDuration(const SAnimationClip& clip) {
    return clip.frameDuration * static_cast<float>(clip.frames.size());
}

std::size_t GetFrameIndex(const SPlayback& playback,
                          const SAnimationClip& clip) {
    if (clip.frames.empty() || clip.frameDuration <= 0.0f) {
        return 0;
    }
    const float time = GetSampleTime(playback, GetDuration(clip));
    return std::min(static_cast<std::size_t>(time / clip.frameDuration),
                    clip.frames.size() - 1);
}

SStep AdvanceAnimator(Component::SSpriteAnimator& animator,
                      const SAnimationClip& clip, float deltaTime) {
    if (clip.frames.empty()) {
        animator.current.reset();
        return {};
    }
    const SStep step = Advance(animator.playback, GetDuration(clip), deltaTime);
    animator.current = clip.frames[GetFrameIndex(animator.playback, clip)];
    return step;
}

void UpdateSpriteAnimations(Component::CManager& components,
                            const CSpriteAnimationLibrary& animations,
                            float deltaTime,
                            std::vector<SAnimationEvent>& events) {
    auto& animators = components.GetPool<Component::SSpriteAnimator>();
    for (std::size_t index = 0; index < animators.Size(); ++index) {
        const SEntity entity = animators.GetEntity(index);
        animators.Update(entity, [&](Component::SSpriteAnimator& animator) {
            const auto* clip =
                FindClip(animations, animator.animation, animator.clip);
            if (!clip) {
                animator.current.reset();
                return;
            }
            const SStep step = AdvanceAnimator(animator, *clip, deltaTime);
            CollectEvents(entity, animator.playback.mode, GetDuration(*clip),
                          step, clip->events, events);
        });
    }
}

void PlayAnimation(Component::CManager& components, SEntity entity,
                   CStringId clip, EPlayback mode) {
    auto& animators = components.GetPool<Component::SSpriteAnimator>();
    if (!animators.Has(entity)) {
        return;
    }
    animators.Update(entity, [&](Component::SSpriteAnimator& animator) {
        if (animator.clip == clip && animator.playback.mode == mode &&
            !animator.playback.finished) {
            animator.playback.playing = true;
            return;
        }
        animator.clip = clip;
        animator.playback.mode = mode;
        Restart(animator.playback);
    });
}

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

Component::SLocalTransform SampleOffset(const STransformClip& clip,
                                        float time) {
    Component::SLocalTransform offset;
    const auto& tracks = clip.tracks;
    if (const auto position = Sample(tracks.position, time)) {
        offset.position = *position;
    }
    if (const auto angle = Sample(tracks.rotation, time)) {
        offset.rotation =
            glm::angleAxis(glm::radians(*angle), glm::vec3{0.0f, 0.0f, 1.0f});
    }
    if (const auto scale = Sample(tracks.scale, time)) {
        offset.scale = *scale;
    }
    return offset;
}

STransformClip ParseTransformClip(const nlohmann::json& json) {
    STransformClip clip;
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
    for (const auto& event : json.value("events", nlohmann::json::array())) {
        clip.events.push_back({event.value("time", 0.0f),
                               CStringId{event.value("name", std::string{})},
                               event.value("data", nlohmann::json{})});
    }
    std::ranges::stable_sort(clip.events, {}, &SClipEvent::time);
    return clip;
}

#ifdef EDITOR_MODE
nlohmann::json SerializeTransformClip(const STransformClip& clip) {
    const auto vector = [](const glm::vec3& v) {
        return nlohmann::json{v.x, v.y, v.z};
    };
    nlohmann::json data = nlohmann::json::object();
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
    for (const auto& event : clip.events) {
        nlohmann::json entry = {{"time", event.time},
                                {"name", event.name.GetName()}};
        if (!event.data.is_null()) {
            entry["data"] = event.data;
        }
        data["events"].push_back(std::move(entry));
    }
    return data;
}
#endif

void UpdateTransformAnimations(Component::CManager& components,
                               const CTransformClipLibrary& clips,
                               float deltaTime,
                               std::vector<SAnimationEvent>& events) {
    auto& animators = components.GetPool<Component::STransformAnimator>();
    for (std::size_t index = 0; index < animators.Size(); ++index) {
        const SEntity entity = animators.GetEntity(index);
        animators.Update(entity, [&](Component::STransformAnimator& animator) {
            const STransformClip* clip = clips.Find(animator.clip);
            if (!clip) {
                animator.offset = {};
                return;
            }
            const float duration = GetDuration(clip->tracks);
            const SStep step = Advance(animator.playback, duration, deltaTime);
            animator.offset =
                SampleOffset(*clip, GetSampleTime(animator.playback, duration));
            CollectEvents(entity, animator.playback.mode, duration, step,
                          clip->events, events);
        });
    }
}

} // namespace Core
