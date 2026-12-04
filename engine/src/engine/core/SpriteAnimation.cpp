#include "engine/core/SpriteAnimation.h"

#include <fstream>

#include "engine/utils/Logger.h"

namespace Core {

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
        clip.loop = clipData.value("loop", true);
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
        animation.clips.emplace(CStringId{clipName}, std::move(clip));
    }
    return animation;
}

void CAnimationLibrary::Add(CStringId name, SSpriteAnimation animation) {
    mAnimations.insert_or_assign(name, std::move(animation));
}

void CAnimationLibrary::LoadFolder(const std::filesystem::path& folder,
                                   const SpriteLookup& lookup) {
    mAnimations.clear();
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
            LOG_ERROR("Could not parse animation {}", entry.path().string());
            continue;
        }
        Add(CStringId{entry.path().stem().string()},
            ParseSpriteAnimation(json, lookup));
    }
}

const SSpriteAnimation* CAnimationLibrary::Find(CStringId name) const {
    const auto it = mAnimations.find(name);
    return it == mAnimations.end() ? nullptr : &it->second;
}

const SAnimationClip* CAnimationLibrary::FindClip(CStringId animation,
                                                  CStringId clip) const {
    const auto* found = Find(animation);
    if (!found) {
        return nullptr;
    }
    const auto it = found->clips.find(clip);
    return it == found->clips.end() ? nullptr : &it->second;
}

#ifdef EDITOR_MODE
std::vector<std::string> CAnimationLibrary::GetNames() const {
    std::vector<std::string> names;
    for (const auto& [name, animation] : mAnimations) {
        names.push_back(name.GetName());
    }
    return names;
}
#endif

} // namespace Core
