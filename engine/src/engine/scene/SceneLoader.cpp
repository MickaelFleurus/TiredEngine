#include "engine/scene/SceneLoader.h"

#include <cmath>
#include <fstream>

#include "engine/component/ComponentManager.h"
#include "engine/component/Components.h"
#include "engine/core/EntityManager.h"
#include "engine/utils/Logger.h"

namespace {

using json = nlohmann::json;

template <int N>
glm::vec<N, float> ReadVec(const json& object, const char* key,
                           glm::vec<N, float> fallback) {
    const auto it = object.find(key);
    if (it == object.end() || !it->is_array() || it->size() != N) {
        return fallback;
    }
    glm::vec<N, float> value;
    for (int i = 0; i < N; ++i) {
        value[i] = (*it)[i].get<float>();
    }
    return value;
}

template <int N>
json WriteVec(const glm::vec<N, float>& value) {
    json array = json::array();
    for (int i = 0; i < N; ++i) {
        array.push_back(value[i]);
    }
    return array;
}

void LoadTransform(const json& data, Component::SLocalTransform& transform) {
    transform.position = ReadVec<3>(data, "pos", glm::vec3{0.0f});
    transform.scale = ReadVec<3>(data, "scale", glm::vec3{1.0f});
    // Stored as [x, y, z, w]. A zero quaternion means "no rotation". Only
    // normalize when needed, so load/save round trips are exact.
    const glm::vec4 r =
        ReadVec<4>(data, "rot", glm::vec4{0.0f, 0.0f, 0.0f, 1.0f});
    const float lengthSquared = glm::dot(r, r);
    transform.rotation = glm::quat(r.w, r.x, r.y, r.z);
    if (lengthSquared < 1e-6f) {
        transform.rotation = glm::quat(1.0f, 0.0f, 0.0f, 0.0f);
    } else if (std::abs(lengthSquared - 1.0f) > 1e-4f) {
        transform.rotation = glm::normalize(transform.rotation);
    }
}

json SaveTransform(const Component::SLocalTransform& transform) {
    const auto& r = transform.rotation;
    return {{"pos", WriteVec<3>(transform.position)},
            {"rot", {r.x, r.y, r.z, r.w}},
            {"scale", WriteVec<3>(transform.scale)}};
}

void LoadSprite(const json& data, Component::SSprite& sprite) {
    sprite.spriteName = data.value("path", "");
    sprite.size = ReadVec<2>(data, "size", glm::vec2{0.0f});
    sprite.color = ReadVec<4>(data, "color", glm::vec4{1.0f});
    sprite.anchor = ReadVec<2>(data, "anchor", glm::vec2{0.0f});
    sprite.maintainAspectRatio = data.value("maintainAspectRatio", true);
}

json SaveSprite(const Component::SSprite& sprite) {
    return {{"path", sprite.spriteName},
            {"size", WriteVec<2>(sprite.size)},
            {"color", WriteVec<4>(sprite.color)},
            {"anchor", WriteVec<2>(sprite.anchor)},
            {"maintainAspectRatio", sprite.maintainAspectRatio}};
}

void LoadText(const json& data, Component::SText& text) {
    text.content = data.value("value", "");
    text.fontName = data.value("fontName", "");
    text.fontSize = data.value("fontSize", 16.0f);
    text.color = ReadVec<4>(data, "color", glm::vec4{1.0f});
    text.isAnimated = data.value("isAnimated", false);
}

json SaveText(const Component::SText& text) {
    return {{"value", text.content},
            {"fontName", text.fontName},
            {"fontSize", text.fontSize},
            {"color", WriteVec<4>(text.color)},
            {"isAnimated", text.isAnimated}};
}

} // namespace

namespace Scene {

CSceneLoader::CSceneLoader(Core::CEntityManager& entities,
                           Component::CManager& components)
    : mEntities(entities), mComponents(components) {
}

bool CSceneLoader::Load(const std::filesystem::path& path) {
    std::ifstream stream(path);
    if (!stream) {
        LOG_ERROR("Cannot open scene {}", path.string());
        return false;
    }
    json document;
    try {
        document = json::parse(stream);
    } catch (const json::exception& error) {
        LOG_ERROR("Cannot parse scene {}: {}", path.string(), error.what());
        return false;
    }
    if (!LoadFromJson(document)) {
        LOG_ERROR("Invalid scene {}", path.string());
        return false;
    }
    mCurrentPath = path;
    return true;
}

bool CSceneLoader::LoadFromJson(const json& document) {
    mEntities.Clear();
    mSourceData.clear();
    mCurrentPath.clear();

    try {
        mSceneName = document.at("sceneName").get<std::string>();
        std::vector<std::pair<Core::SEntity, std::string>> parents;
        for (const json& data : document.at("entities")) {
            const auto entity =
                mEntities.Create(data.at("name").get<std::string>());
            mSourceData[entity.id] = {entity.generation, data};

            if (auto it = data.find("transform"); it != data.end()) {
                LoadTransform(
                    *it, mComponents.Add<Component::SLocalTransform>(entity));
            }
            if (auto it = data.find("hierarchy"); it != data.end()) {
                parents.emplace_back(entity, it->value("parent", ""));
            }
            const json components = data.value("components", json::object());
            if (auto it = components.find("SpriteRenderer");
                it != components.end()) {
                LoadSprite(*it, mComponents.Add<Component::SSprite>(entity));
            }
            if (auto it = components.find("Text"); it != components.end()) {
                LoadText(*it, mComponents.Add<Component::SText>(entity));
            }
        }
        // Parents are resolved once every entity exists.
        for (const auto& [entity, parentName] : parents) {
            if (auto parent = mEntities.Find(parentName)) {
                mComponents.Add<Component::SHierarchy>(entity).parent = *parent;
            }
        }
    } catch (const json::exception& error) {
        LOG_ERROR("Malformed scene: {}", error.what());
        mEntities.Clear();
        mSourceData.clear();
        return false;
    }
    return true;
}

json CSceneLoader::SaveToJson() const {
    json entities = json::array();
    for (const Core::SEntity entity : mEntities.GetEntities()) {
        json data = json::object();
        if (auto it = mSourceData.find(entity.id);
            it != mSourceData.end() && it->second.first == entity.generation) {
            data = it->second.second;
        }
        data["name"] = mEntities.GetName(entity);

        if (const auto* transform =
                mComponents.TryGet<Component::SLocalTransform>(entity)) {
            data["transform"] = SaveTransform(*transform);
        }

        data.erase("hierarchy");
        if (const auto* hierarchy =
                mComponents.TryGet<Component::SHierarchy>(entity);
            hierarchy && mEntities.IsAlive(hierarchy->parent)) {
            data["hierarchy"] = {
                {"parent", mEntities.GetName(hierarchy->parent)}};
        }

        json components = data.value("components", json::object());
        components.erase("SpriteRenderer");
        components.erase("Text");
        if (const auto* sprite =
                mComponents.TryGet<Component::SSprite>(entity)) {
            components["SpriteRenderer"] = SaveSprite(*sprite);
        }
        if (const auto* text = mComponents.TryGet<Component::SText>(entity)) {
            components["Text"] = SaveText(*text);
        }
        if (components.empty()) {
            data.erase("components");
        } else {
            data["components"] = std::move(components);
        }
        entities.push_back(std::move(data));
    }
    return {{"sceneName", mSceneName.empty() ? "scene" : mSceneName},
            {"version", 1},
            {"entities", std::move(entities)}};
}

bool CSceneLoader::Save(const std::filesystem::path& path) const {
    auto temporary = path;
    temporary += ".tmp";
    {
        std::ofstream stream(temporary, std::ios::trunc);
        stream << SaveToJson().dump(4) << '\n';
        if (!stream) {
            return false;
        }
    }
    std::error_code error;
    std::filesystem::rename(temporary, path, error);
    if (error) {
        std::filesystem::remove(temporary, error);
        return false;
    }
    return true;
}

} // namespace Scene
