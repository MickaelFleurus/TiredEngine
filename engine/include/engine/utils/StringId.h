#pragma once
#include <cstdint>
#include <string_view>

#ifdef EDITOR_MODE
#include <string>
#endif

// An identifier built from a name. It always holds a 64-bit hash of the
// name, and comparisons and hashing only use that, so editor and game builds
// behave the same. The name itself is kept only in EDITOR_MODE builds, for
// the editor and debugging: GetName() does not exist in the game, so code
// that needs names has to be editor-only.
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

    // 64-bit FNV-1a: fixed across platforms and compilers, unlike std::hash.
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
