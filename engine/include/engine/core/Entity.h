#pragma once

#include <cstdint>
#include <limits>

namespace Core {

// A handle to an entity. `generation` changes every time the id is reused, so
// a stale handle never matches a newer entity.
struct SEntity {
    uint32_t id = std::numeric_limits<uint32_t>::max();
    uint32_t generation = std::numeric_limits<uint32_t>::max();

    bool operator==(const SEntity&) const = default;
};

constexpr SEntity kNullEntity{};

} // namespace Core
