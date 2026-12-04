#pragma once
#include <string>

#include "engine/utils/Hashing.h"

// A name used as an identifier. There used to be a hash-only variant for
// non-editor builds, but it could not compile (const member, no default
// constructor) and could not give names back, which scene saving and sprite
// lookups need. Swap the implementation here if string compares ever show up
// in profiles.
class CStringId {
public:
    explicit CStringId() = default;
    explicit CStringId(std::string name) : mName(std::move(name)) {
    }

    const std::string& GetName() const {
        return mName;
    }

    void SetName(const std::string& name) {
        mName = name;
    }

    CStringId operator+(const std::string& append) {
        return CStringId{mName + append};
    }

    CStringId operator+(const CStringId& append) {
        return CStringId{mName + append.mName};
    }

    bool operator==(const CStringId& other) const {
        return mName == other.mName;
    }

private:
    std::string mName;
};

struct CStringIdHash {
    size_t operator()(const CStringId& k) const {
        return Utils::CreateHash(k.GetName());
    }
};

