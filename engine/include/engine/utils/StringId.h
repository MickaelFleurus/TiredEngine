#pragma once
#include <cstdint>
#include <string_view>

#ifdef EDITOR_MODE
#include <string>
#endif

class CStringId {
public:
    constexpr CStringId() = default;
    constexpr explicit CStringId(std::string_view name)
        : mHash(Hash(name))
#ifdef EDITOR_MODE
        , mName(name)
#endif
    {
    }

    constexpr uint64_t GetHash() const {
        return mHash;
    }

    constexpr bool IsEmpty() const {
        return mHash == Hash({});
    }

#ifdef EDITOR_MODE
    const std::string& GetName() const {
        return mName;
    }
#endif

    constexpr bool operator==(const CStringId& other) const {
        return mHash == other.mHash;
    }

    static constexpr uint64_t Hash(std::string_view name) {
        uint64_t hash = 0xcbf29ce484222325ull;
        for (const char c : name) {
            hash ^= static_cast<unsigned char>(c);
            hash *= 0x100000001b3ull;
        }
        return hash;
    }

private:
    uint64_t mHash = Hash({});
#ifdef EDITOR_MODE
    std::string mName;
#endif
};

struct CStringIdHash {
    size_t operator()(const CStringId& id) const {
        return static_cast<size_t>(id.GetHash());
    }
};
