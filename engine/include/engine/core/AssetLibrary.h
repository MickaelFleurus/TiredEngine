#pragma once
#include <algorithm>
#include <filesystem>
#include <fstream>
#include <functional>
#include <string>
#include <unordered_map>
#include <vector>

#include <nlohmann/json.hpp>

#include "engine/utils/Logger.h"
#include "engine/utils/StringId.h"

namespace Core {
template <typename T>
class CAssetLibrary {
public:
    using Parser = std::function<T(const nlohmann::json&)>;

    void LoadFolder(const std::filesystem::path& folder, const Parser& parse) {
        mAssets.clear();
        mFolder = folder;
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
                LOG_ERROR("Could not parse {}", entry.path().string());
                continue;
            }
            Add(CStringId{entry.path().stem().string()}, parse(json));
        }
    }

    void Add(CStringId name, T asset) {
        mAssets.insert_or_assign(name, std::move(asset));
    }

    const T* Find(CStringId name) const {
        const auto it = mAssets.find(name);
        return it == mAssets.end() ? nullptr : &it->second;
    }

    T* Find(CStringId name) {
        const auto it = mAssets.find(name);
        return it == mAssets.end() ? nullptr : &it->second;
    }

    const std::filesystem::path& GetFolder() const {
        return mFolder;
    }

#ifdef EDITOR_MODE
    std::vector<std::string> GetNames() const {
        std::vector<std::string> names;
        for (const auto& [name, asset] : mAssets) {
            names.push_back(name.GetName());
        }
        std::ranges::sort(names);
        return names;
    }
#endif

private:
    std::unordered_map<CStringId, T, CStringIdHash> mAssets;
    std::filesystem::path mFolder;
};
} // namespace Core
