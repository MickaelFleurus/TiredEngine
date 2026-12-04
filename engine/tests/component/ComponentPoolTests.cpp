#include <gtest/gtest.h>

#include "engine/component/ComponentManager2.h"
#include "engine/component/TransformComponent.h"
#include "engine/core/EntityManager.h"
#include "engine/utils/ComponentParserRegistry.h"

namespace {

TEST(ComponentPoolTests, CreateReturnsTheExistingComponent) {
    Component::CPool<int> pool;
    const Core::SEntity entity{CStringId{"E"}, 0, 0};
    pool.Create(entity) = 7;
    EXPECT_EQ(pool.Create(entity), 7);
    EXPECT_EQ(pool.Size(), 1u);
}

TEST(ComponentPoolTests, LoadedTransformDoesNotDuplicateTheDefaultOne) {
    Component::CManager components;
    Core::CEntityManager entities(components);
    const auto entity = entities.Create(CStringId{"E"});

    const nlohmann::json transform = {{"pos", {1.0, 2.0, 3.0}}};
    ASSERT_TRUE(
        ComponentRegistry::Apply("Transform", components, entity, transform));

    auto& pool = components.GetPool<Component::SLocalTransform>();
    EXPECT_EQ(pool.Size(), 1u);
    EXPECT_EQ(pool.Get(entity).position.x, 1.0f);
}

} // namespace
