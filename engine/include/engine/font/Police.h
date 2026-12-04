#pragma once

#include <cstdint>
#include <string>
#include <unordered_map>

#include <glm/vec2.hpp>
#include <glm/vec4.hpp>

namespace Font {

struct SGlyph {
    glm::vec4 planeBounds{}; // left, bottom, right, top in em space
    glm::vec2 uvMin{};
    glm::vec2 uvMax{};
    float advance = 0.0f;
};

struct SMetrics {
    double emSize = 0.0;
    double ascenderY = 0.0;
    double descenderY = 0.0;
    double lineHeight = 0.0;
    double underlineY = 0.0;
    double underlineThickness = 0.0;
};

// A font ("police") baked into an MSDF atlas.
struct CPolice {
    std::string name;
    uint32_t textureIndex = 0; // bindless index of the MSDF atlas
    std::unordered_map<char, SGlyph> glyphs;
    SMetrics metrics;

    const SGlyph* GetGlyph(char c) const {
        auto it = glyphs.find(c);
        return it != glyphs.end() ? &it->second : nullptr;
    }
};

} // namespace Font
