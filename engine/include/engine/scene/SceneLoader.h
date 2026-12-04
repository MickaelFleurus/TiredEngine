#pragma once

#include <cstdint>
#include <filesystem>
#include <unordered_map>
#include <utility>

#include <nlohmann/json.hpp>

namespace Core {
class CEntityManager;
}

namespace Component {
class CManager;
}

namespace Scene {

// Loads/saves the scene JSON format:
//
// { "sceneName": "debug", "version": 1, "entities": [
//     { "name": "Player",
//       "transform": { "pos": [x,y,z], "rot": [x,y,z,w], "scale": [x,y,z] },
//       "hierarchy": { "parent": "Group" },
//       "components": { "SpriteRenderer": {...}, "Text": {...}, ... } } ] }
//
// Components the engine does not know are kept as-is and written back on save.
class CSceneLoader {
public:
    CSceneLoader(Core::CEntityManager& entities,
                 Component::CManager& components);

    // Replaces every entity with the scene's. Returns false on a malformed
    // file, leaving the world empty.
    bool Load(const std::filesystem::path& path);
    bool LoadFromJson(const nlohmann::json& document);

    nlohmann::json SaveToJson() const;
    // Writes the scene to `path` (atomically).
    bool Save(const std::filesystem::path& path) const;

    // The file the current scene was loaded from, if any.
    const std::filesystem::path& GetCurrentPath() const {
        return mCurrentPath;
    }

private:
    Core::CEntityManager& mEntities;
    Component::CManager& mComponents;
    std::filesystem::path mCurrentPath;
    std::string mSceneName;
    // Entity JSON as loaded, keyed by entity id, with the generation it
    // belongs to. Keeps unknown components alive across a save.
    std::unordered_map<uint32_t, std::pair<uint32_t, nlohmann::json>>
        mSourceData;
};

} // namespace Scene
