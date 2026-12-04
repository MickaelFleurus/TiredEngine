#pragma once
#include <filesystem>
#include <functional>
#include <optional>
#include <string>
#include <unordered_map>
#include <vector>

#include <nlohmann/json.hpp>

#include "engine/core/Sprite.h"
#include "engine/utils/StringId.h"

namespace Core {
struct SAnimationClip {
    std::vector<SSpriteRendering> frames;
    float frameDuration{0.1f};
    bool loop{true};
};

struct SSpriteAnimation {
    std::unordered_map<CStringId, SAnimationClip, CStringIdHash> clips;
};

using SpriteLookup =
    std::function<std::optional<SSpriteRendering>(const std::string&)>;

SSpriteAnimation ParseSpriteAnimation(const nlohmann::json& json,
                                      const SpriteLookup& lookup);

class CAnimationLibrary {
public:
    void Add(CStringId name, SSpriteAnimation animation);
    void LoadFolder(const std::filesystem::path& folder,
                    const SpriteLookup& lookup);

    const SSpriteAnimation* Find(CStringId name) const;
    const SAnimationClip* FindClip(CStringId animation, CStringId clip) const;
#ifdef EDITOR_MODE
    std::vector<std::string> GetNames() const;
#endif

private:
    std::unordered_map<CStringId, SSpriteAnimation, CStringIdHash> mAnimations;
};
} // namespace Core
