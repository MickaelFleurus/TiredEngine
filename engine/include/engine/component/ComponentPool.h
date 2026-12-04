#pragma once
#include <cstddef>
#include <cstdint>
#include <functional>
#include <limits>
#include <list>
#include <vector>

#include "engine/core/Entity.h"
#include "engine/utils/GuardedContainer.h"
#include "engine/utils/Token.h"

namespace Component {
class IPool {
public:
    virtual ~IPool() = default;

    virtual void Remove(Core::SEntity entity) = 0;
    virtual bool Has(Core::SEntity entity) const = 0;
    virtual std::size_t Size() const = 0;
    virtual Core::SEntity GetEntity(std::size_t index) const = 0;
};

template <typename T>
class CPool : public IPool {

public:
    CPool() = default;

    // Creates the entity's component, or returns the existing one (the
    // arguments are then ignored): an entity has at most one T.
    template <typename... Args>
    T& Create(Core::SEntity entity, Args... args) {
        if (Has(entity)) {
            return mData[mEntityToDataId[entity.id]];
        }
        if (entity.id >= mEntityToDataId.size())
            mEntityToDataId.resize(entity.id + 1, kInvalidId);

        mEntityToDataId[entity.id] = static_cast<uint32_t>(mData.size());
        mData.emplace_back(std::forward<Args>(args)...);
        mDataToEntity.push_back(entity);
        return mData.back();
    }

    void Remove(Core::SEntity entity) override {
        if (!Has(entity))
            return;

        uint32_t denseIdx = mEntityToDataId[entity.id];
        uint32_t lastIdx = mData.size() - 1;
        auto lastEntity = mDataToEntity[lastIdx];

        // swap-and-pop
        mData[denseIdx] = std::move(mData[lastIdx]);
        mDataToEntity[denseIdx] = lastEntity;
        mEntityToDataId[lastEntity.id] = denseIdx;

        mData.pop_back();
        mDataToEntity.pop_back();
        mEntityToDataId[entity.id] = kInvalidId;
    }

    bool Has(Core::SEntity entity) const override {
        return entity.id < mEntityToDataId.size() &&
               mEntityToDataId[entity.id] != kInvalidId;
    }

    std::size_t Size() const override {
        return mData.size();
    }

    Core::SEntity GetEntity(std::size_t index) const override {
        return mDataToEntity[index];
    }

    const T& Get(Core::SEntity e) const {
        // TODO ENGINE_ASSERT(Has(e), "Tried to retrieve Entity ")
        return mData[mEntityToDataId[e.id]];
    }

    void Update(Core::SEntity e, std::function<void(T&)> update) {
        T& obj = mData[mEntityToDataId[e.id]];
        update(obj);
        for (auto& observer : mToNotify)
            observer(e);
    }

    void RegisterUpdateListener(std::function<void(Core::SEntity)> fn,
                                CToken& token) {
        // The guarded container only keeps a reference, so the function must
        // live in the pool (std::list keeps element addresses stable). `fn`
        // itself is destroyed when this call returns.
        mListeners.push_back(std::move(fn));
        mToNotify.Add(mListeners.back(), token);
    }

private:
    inline static constexpr uint32_t kInvalidId =
        std::numeric_limits<uint32_t>().max();
    std::vector<T> mData;
    std::vector<Core::SEntity> mDataToEntity;
    std::vector<uint32_t> mEntityToDataId;
    std::list<std::function<void(Core::SEntity)>> mListeners;
    CGuardedContainer<std::function<void(Core::SEntity)>> mToNotify;
};
} // namespace Component
