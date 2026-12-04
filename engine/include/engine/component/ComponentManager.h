#pragma once

#include <cstdint>
#include <limits>
#include <memory>
#include <vector>

#include "engine/core/Entity.h"

namespace Component {

class IPool {
public:
    virtual ~IPool() = default;
    virtual void Remove(Core::SEntity entity) = 0;
    virtual void Clear() = 0;
};

// Dense storage for one component type: components are contiguous, and
// removal swaps the last component into the hole.
template <typename T>
class CPool final : public IPool {
public:
    // Returns the entity's component, default-constructing it if missing.
    T& Add(Core::SEntity entity) {
        if (T* existing = TryGet(entity)) {
            return *existing;
        }
        if (entity.id >= mSparse.size()) {
            mSparse.resize(entity.id + 1, kNone);
        }
        mSparse[entity.id] = static_cast<uint32_t>(mDense.size());
        mEntities.push_back(entity);
        return mDense.emplace_back();
    }

    void Remove(Core::SEntity entity) override {
        if (!Has(entity)) {
            return;
        }
        const uint32_t index = mSparse[entity.id];
        const Core::SEntity last = mEntities.back();
        mDense[index] = std::move(mDense.back());
        mEntities[index] = last;
        mSparse[last.id] = index;
        mDense.pop_back();
        mEntities.pop_back();
        mSparse[entity.id] = kNone;
    }

    void Clear() override {
        mDense.clear();
        mEntities.clear();
        mSparse.clear();
    }

    bool Has(Core::SEntity entity) const {
        return entity.id < mSparse.size() && mSparse[entity.id] != kNone &&
               mEntities[mSparse[entity.id]] == entity;
    }

    T* TryGet(Core::SEntity entity) {
        return Has(entity) ? &mDense[mSparse[entity.id]] : nullptr;
    }
    const T* TryGet(Core::SEntity entity) const {
        return Has(entity) ? &mDense[mSparse[entity.id]] : nullptr;
    }
    // Precondition: Has(entity).
    T& Get(Core::SEntity entity) {
        return mDense[mSparse[entity.id]];
    }
    const T& Get(Core::SEntity entity) const {
        return mDense[mSparse[entity.id]];
    }

    std::size_t Size() const {
        return mDense.size();
    }
    Core::SEntity EntityAt(std::size_t index) const {
        return mEntities[index];
    }
    T& At(std::size_t index) {
        return mDense[index];
    }

private:
    static constexpr uint32_t kNone = std::numeric_limits<uint32_t>::max();
    std::vector<T> mDense;
    std::vector<Core::SEntity> mEntities; // parallel to mDense
    std::vector<uint32_t> mSparse;        // entity id -> index in mDense
};

class CManager {
public:
    template <typename T>
    CPool<T>& GetPool() {
        const uint32_t id = TypeId<T>();
        if (id >= mPools.size()) {
            mPools.resize(id + 1);
        }
        if (!mPools[id]) {
            mPools[id] = std::make_unique<CPool<T>>();
        }
        return static_cast<CPool<T>&>(*mPools[id]);
    }

    template <typename T>
    T& Add(Core::SEntity entity) {
        return GetPool<T>().Add(entity);
    }
    template <typename T>
    bool Has(Core::SEntity entity) {
        return GetPool<T>().Has(entity);
    }
    template <typename T>
    T* TryGet(Core::SEntity entity) {
        return GetPool<T>().TryGet(entity);
    }
    template <typename T>
    void Remove(Core::SEntity entity) {
        GetPool<T>().Remove(entity);
    }

    // Calls fn(entity, First&, Rest&...) for every entity that has all the
    // listed components. Do not add or remove `First` components inside fn.
    template <typename First, typename... Rest, typename Fn>
    void ForEach(Fn&& fn) {
        auto& first = GetPool<First>();
        for (std::size_t i = 0; i < first.Size(); ++i) {
            const Core::SEntity entity = first.EntityAt(i);
            if ((GetPool<Rest>().Has(entity) && ...)) {
                fn(entity, first.At(i), GetPool<Rest>().Get(entity)...);
            }
        }
    }

    void RemoveAll(Core::SEntity entity) {
        for (auto& pool : mPools) {
            if (pool) {
                pool->Remove(entity);
            }
        }
    }

    void Clear() {
        for (auto& pool : mPools) {
            if (pool) {
                pool->Clear();
            }
        }
    }

private:
    template <typename T>
    static uint32_t TypeId() {
        static const uint32_t id = sNextTypeId++;
        return id;
    }
    static inline uint32_t sNextTypeId = 0;

    std::vector<std::unique_ptr<IPool>> mPools;
};

} // namespace Component
