#pragma once

#include <cstdint>
#include <limits>

namespace Core {
// A handle to an entity. Its name lives in CEntityManager (GetName), so a
// rename is seen by every copy of the handle.
struct SEntity {
    uint32_t id;
    uint32_t generation;

    bool operator==(const SEntity&) const = default;
};

constexpr SEntity kNullEntity{std::numeric_limits<uint32_t>().max(),
                              std::numeric_limits<uint32_t>().max()};
} // namespace Core
