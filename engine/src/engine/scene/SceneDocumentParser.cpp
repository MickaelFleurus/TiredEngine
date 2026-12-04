#include "engine/scene/SceneDocumentParser.h"

#include <fstream>
#include <unordered_set>

#include "engine/utils/Logger.h"

namespace Scene {
namespace {
template <std::size_t Size>
bool ReadArray(const nlohmann::json& value, const std::string& fieldName,
               std::array<double, Size>& result) {
    if (!value.is_array() || value.size() != Size) {
        LOG_ERROR("{} must contain {} numbers", fieldName, Size);
        return false;
    }

    for (std::size_t index = 0; index < Size; ++index) {
        if (!value[index].is_number()) {
            LOG_ERROR("{} must contain only numbers", fieldName);
            return false;
        }
        result[index] = value[index].get<double>();
    }
    return true;
}

} // namespace

SSceneDocument CSceneDocumentParser::Parse(const nlohmann::json& data) {
    try {
        if (!data.is_object()) {
            LOG_ERROR("Scene document must be an object");
            return {};
        }
        if (!data.contains("sceneName") || !data.at("sceneName").is_string()) {
            LOG_ERROR("sceneName must be a string");
            return {};
        }
        if (!data.contains("version") ||
            !data.at("version").is_number_integer()) {
            LOG_ERROR("version must be an integer");
            return {};
        }
        if (!data.contains("entities") || !data.at("entities").is_array()) {
            LOG_ERROR("entities must be an array");
            return {};
        }

        SSceneDocument document{};
        document.name = data.at("sceneName").get<std::string>();
        document.version = data.at("version").get<int>();
        if (document.name.empty() || document.version < 1) {
            LOG_ERROR("sceneName must be non-empty and version positive");
            return {};
        }

        std::unordered_set<std::string> entityNames;
        for (const auto& entityData : data.at("entities")) {
            if (!entityData.is_object() || !entityData.contains("name") ||
                !entityData.at("name").is_string()) {
                LOG_ERROR("Each entity must have a string name");
                return {};
            }

            SEntityDefinition entity;
            entity.name = entityData.at("name").get<std::string>();
            if (entity.name.empty() ||
                !entityNames.insert(entity.name).second) {
                LOG_ERROR("Entity names must be non-empty and unique");
                return {};
            }
            if (entityData.contains("hierarchy")) {
                if (!entityData.at("hierarchy").is_object()) {
                    LOG_ERROR("Entity hierarchy must be an object");
                    return {};
                }
                entity.hierarchy = entityData.at("hierarchy");
            }
            if (entityData.contains("transform")) {
                const auto& transform = entityData.at("transform");
                if (!transform.is_object()) {
                    LOG_ERROR("Entity transform must be an object");
                    return {};
                }
                std::array<double, 3> vec3{};
                std::array<double, 4> vec4{};
                if ((transform.contains("pos") &&
                     !ReadArray(transform.at("pos"), "transform.pos", vec3)) ||
                    (transform.contains("rot") &&
                     !ReadArray(transform.at("rot"), "transform.rot", vec4)) ||
                    (transform.contains("scale") &&
                     !ReadArray(transform.at("scale"), "transform.scale",
                                vec3))) {
                    return {};
                }
                entity.transform = transform;
            }
            if (entityData.contains("components")) {
                const auto& components = entityData.at("components");
                if (!components.is_object()) {
                    LOG_ERROR("Entity components must be an object");
                    return {};
                }
                for (auto it = components.begin(); it != components.end();
                     ++it) {
                    if (!it.value().is_object()) {
                        LOG_ERROR("Component data must be an object: {}",
                                  it.key());
                        return {};
                    }
                    entity.components.emplace(it.key(), it.value());
                }
            }
            document.entities.push_back(std::move(entity));
        }

        // Every parent must name an entity of this scene.
        for (const auto& entity : document.entities) {
            if (entity.hierarchy && entity.hierarchy->contains("parent")) {
                const auto& parent = entity.hierarchy->at("parent");
                if (!parent.is_string() ||
                    (!parent.get<std::string>().empty() &&
                     !entityNames.contains(parent.get<std::string>()))) {
                    LOG_ERROR("Entity {} has an unknown parent", entity.name);
                    return {};
                }
            }
        }

        return document;
    } catch (const nlohmann::json::exception& exception) {
        LOG_ERROR("Failed to read scene document: {}", exception.what());
        return {};
    }
}

SSceneDocument CSceneDocumentParser::Load(const std::filesystem::path& path) {
    std::ifstream stream(path);
    if (!stream) {
        LOG_ERROR("Failed to open scene file: {}", path.string());
        return {};
    }
    try {
        return Parse(nlohmann::json::parse(stream));
    } catch (const nlohmann::json::exception& exception) {
        LOG_ERROR("Failed to parse scene file {}: {}", path.string(),
                  exception.what());
        return {};
    }
}
} // namespace Scene
