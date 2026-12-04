#include "engine/font/FontHandler.h"

#include <fstream>
#include <future>
#include <memory>

#include <SDL3/SDL_surface.h>
#include <SDL3_image/SDL_image.h>
#include <msdf-atlas-gen/msdf-atlas-gen.h>
#include <nlohmann/json.hpp>

#include "engine/renderer/TextureManager.h"
#include "engine/utils/Logger.h"

namespace {

using SurfacePtr = std::unique_ptr<SDL_Surface, decltype(&SDL_DestroySurface)>;

// Bump when the baking parameters or the cache layout change.
constexpr int kCacheVersion = 3;

struct SBakedFont {
    std::string name;
    SurfacePtr atlas{nullptr, &SDL_DestroySurface};
    std::unordered_map<char, Font::SGlyph> glyphs;
    Font::SMetrics metrics;
};

nlohmann::json ToJson(const SBakedFont& font) {
    nlohmann::json json;
    json["version"] = kCacheVersion;
    const auto& m = font.metrics;
    json["metrics"] = {m.emSize,     m.ascenderY,  m.descenderY,
                       m.lineHeight, m.underlineY, m.underlineThickness};
    for (const auto& [c, glyph] : font.glyphs) {
        const auto& p = glyph.planeBounds;
        json["glyphs"][std::string(1, c)] = {
            p.x,           p.y,           p.z,
            p.w,           glyph.uvMin.x, glyph.uvMin.y,
            glyph.uvMax.x, glyph.uvMax.y, glyph.advance};
    }
    return json;
}

bool FromJson(const nlohmann::json& json, SBakedFont& font) {
    if (json.value("version", 0) != kCacheVersion) {
        return false;
    }
    const auto m = json.at("metrics").get<std::vector<double>>();
    font.metrics = {m.at(0), m.at(1), m.at(2), m.at(3), m.at(4), m.at(5)};
    for (const auto& [key, value] : json.at("glyphs").items()) {
        const auto v = value.get<std::vector<float>>();
        font.glyphs[key.at(0)] = {
            .planeBounds = {v.at(0), v.at(1), v.at(2), v.at(3)},
            .uvMin = {v.at(4), v.at(5)},
            .uvMax = {v.at(6), v.at(7)},
            .advance = v.at(8)};
    }
    return true;
}

std::optional<SBakedFont> LoadFromCache(const std::filesystem::path& png,
                                        const std::filesystem::path& json) {
    std::ifstream stream(json);
    if (!stream || !std::filesystem::exists(png)) {
        return std::nullopt;
    }
    SBakedFont font;
    try {
        if (!FromJson(nlohmann::json::parse(stream), font)) {
            return std::nullopt;
        }
    } catch (const std::exception&) {
        return std::nullopt;
    }
    font.atlas.reset(IMG_Load(png.string().c_str()));
    if (!font.atlas) {
        return std::nullopt;
    }
    return font;
}

// Bakes the ASCII charset of `ttf` into an MSDF atlas.
std::optional<SBakedFont> Bake(const std::filesystem::path& ttf) {
    // FreeType handles are not thread safe: one per bake.
    msdfgen::FreetypeHandle* freetype = msdfgen::initializeFreetype();
    if (!freetype) {
        LOG_ERROR("Failed to initialize FreeType");
        return std::nullopt;
    }
    msdfgen::FontHandle* fontHandle =
        msdfgen::loadFont(freetype, ttf.string().c_str());
    if (!fontHandle) {
        LOG_ERROR("Failed to load font {}", ttf.string());
        msdfgen::deinitializeFreetype(freetype);
        return std::nullopt;
    }

    std::vector<msdf_atlas::GlyphGeometry> glyphs;
    msdf_atlas::FontGeometry geometry(&glyphs);
    geometry.loadCharset(fontHandle, 1.0, msdf_atlas::Charset::ASCII);

    SBakedFont font;
    const auto metrics = geometry.getMetrics();
    font.metrics = {metrics.emSize,     metrics.ascenderY,
                    metrics.descenderY, metrics.lineHeight,
                    metrics.underlineY, metrics.underlineThickness};

    constexpr double kMaxCornerAngle = 3.0;
    for (auto& glyph : glyphs) {
        glyph.edgeColoring(&msdfgen::edgeColoringInkTrap, kMaxCornerAngle, 0);
    }

    msdf_atlas::TightAtlasPacker packer;
    packer.setDimensionsConstraint(
        msdf_atlas::DimensionsConstraint::POWER_OF_TWO_SQUARE);
    packer.setMinimumScale(24.0);
    packer.setPixelRange(2.0);
    packer.setMiterLimit(1.0);
    packer.pack(glyphs.data(), static_cast<int>(glyphs.size()));

    int width = 0;
    int height = 0;
    packer.getDimensions(width, height);

    msdf_atlas::ImmediateAtlasGenerator<
        float, 3, msdf_atlas::msdfGenerator,
        msdf_atlas::BitmapAtlasStorage<msdf_atlas::byte, 3>>
        generator(width, height);
    generator.setAttributes(msdf_atlas::GeneratorAttributes{});
    generator.generate(glyphs.data(), static_cast<int>(glyphs.size()));
    const auto bitmap =
        static_cast<msdfgen::BitmapConstRef<msdf_atlas::byte, 3>>(
            generator.atlasStorage());

    // RGB, bottom-up -> RGBA, top-down.
    font.atlas.reset(SDL_CreateSurface(width, height, SDL_PIXELFORMAT_RGBA32));
    if (font.atlas) {
        SDL_LockSurface(font.atlas.get());
        auto* dst = static_cast<uint8_t*>(font.atlas->pixels);
        for (int y = 0; y < height; ++y) {
            uint8_t* row = dst + y * font.atlas->pitch;
            const auto* src = bitmap.pixels + (height - 1 - y) * width * 3;
            for (int x = 0; x < width; ++x) {
                row[x * 4 + 0] = src[x * 3 + 0];
                row[x * 4 + 1] = src[x * 3 + 1];
                row[x * 4 + 2] = src[x * 3 + 2];
                row[x * 4 + 3] = 255;
            }
        }
        SDL_UnlockSurface(font.atlas.get());
    }

    const auto w = static_cast<float>(width);
    const auto h = static_cast<float>(height);
    for (const auto& glyph : glyphs) {
        double l, b, r, t;
        Font::SGlyph info;
        glyph.getQuadPlaneBounds(l, b, r, t);
        info.planeBounds = {static_cast<float>(l), static_cast<float>(b),
                            static_cast<float>(r), static_cast<float>(t)};
        glyph.getQuadAtlasBounds(l, b, r, t);
        info.uvMin = {static_cast<float>(l) / w,
                      1.0f - static_cast<float>(t) / h};
        info.uvMax = {static_cast<float>(r) / w,
                      1.0f - static_cast<float>(b) / h};
        info.advance = static_cast<float>(glyph.getAdvance());
        font.glyphs[static_cast<char>(glyph.getCodepoint())] = info;
    }

    msdfgen::destroyFont(fontHandle);
    msdfgen::deinitializeFreetype(freetype);
    if (!font.atlas) {
        return std::nullopt;
    }
    return font;
}

} // namespace

namespace Font {

CFontHandler::CFontHandler(Renderer::CTextureManager& textureManager,
                           std::filesystem::path cacheFolder)
    : mTextureManager(textureManager), mCacheFolder(std::move(cacheFolder)) {
    std::filesystem::create_directories(mCacheFolder);
}

void CFontHandler::LoadFonts(const std::filesystem::path& folder) {
    if (!std::filesystem::is_directory(folder)) {
        LOG_WARNING("No font folder at {}", folder.string());
        return;
    }

    std::vector<std::future<std::optional<SBakedFont>>> jobs;
    for (const auto& entry :
         std::filesystem::recursive_directory_iterator(folder)) {
        if (entry.path().extension() != ".ttf") {
            continue;
        }
        jobs.push_back(
            std::async(std::launch::async, [this, ttf = entry.path()] {
                const std::string name = ttf.stem().string();
                const auto png = mCacheFolder / (name + ".png");
                const auto json = mCacheFolder / (name + ".json");
                if (auto cached = LoadFromCache(png, json)) {
                    cached->name = name;
                    return cached;
                }
                LOG_INFO("Baking font {}...", name);
                auto baked = Bake(ttf);
                if (baked) {
                    baked->name = name;
                    IMG_SavePNG(baked->atlas.get(), png.string().c_str());
                    std::ofstream(json) << ToJson(*baked).dump();
                }
                return baked;
            }));
    }

    // Textures are uploaded from this thread only.
    for (auto& job : jobs) {
        auto font = job.get();
        if (!font) {
            continue;
        }
        const auto texture =
            mTextureManager.Load(font->name, font->atlas.get());
        if (!texture) {
            continue;
        }
        mPolices.push_back({.name = font->name,
                            .textureIndex = *texture,
                            .glyphs = std::move(font->glyphs),
                            .metrics = font->metrics});
        LOG_INFO("Loaded font {}", font->name);
    }
}

const CPolice* CFontHandler::GetPolice(const std::string& name) const {
    for (const auto& police : mPolices) {
        if (police.name == name) {
            return &police;
        }
    }
    return mPolices.empty() ? nullptr : &mPolices.front();
}

} // namespace Font
