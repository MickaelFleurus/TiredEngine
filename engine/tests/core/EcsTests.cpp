#include <gtest/gtest.h>

#include "engine/component/ComponentManager.h"
#include "engine/component/Components.h"
#include "engine/core/EntityManager.h"

namespace {

struct SHealth {
    int value = 10;
};

TEST(EcsTests, EntitiesGetUniqueNamesAndATransform) {
    Component::CManager components;
    Core::CEntityManager entities(components);

    const auto a = entities.Create("Brick");
    const auto b = entities.Create("Brick");
    EXPECT_EQ(entities.GetName(a), "Brick");
    EXPECT_EQ(entities.GetName(b), "Brick (2)");
    EXPECT_TRUE(components.Has<Component::SLocalTransform>(a));
    EXPECT_EQ(entities.Find("Brick (2)"), b);
}

TEST(EcsTests, StaleHandlesDoNotSeeReusedIds) {
    Component::CManager components;
    Core::CEntityManager entities(components);

    const auto old = entities.Create("Old");
    components.Add<SHealth>(old).value = 3;
    entities.Destroy(old);
    const auto reused = entities.Create("New");

    ASSERT_EQ(reused.id, old.id);
    EXPECT_FALSE(entities.IsAlive(old));
    EXPECT_FALSE(components.Has<SHealth>(old));
    EXPECT_FALSE(components.Has<SHealth>(reused));
}

TEST(EcsTests, AddReturnsTheExistingComponent) {
    Component::CManager components;
    Core::CEntityManager entities(components);
    const auto entity = entities.Create("E");

    components.Add<SHealth>(entity).value = 42;
    EXPECT_EQ(components.Add<SHealth>(entity).value, 42);
    EXPECT_EQ(components.GetPool<SHealth>().Size(), 1u);
}

TEST(EcsTests, ForEachVisitsEntitiesWithAllComponents) {
    Component::CManager components;
    Core::CEntityManager entities(components);
    const auto withHealth = entities.Create("A");
    entities.Create("B");
    components.Add<SHealth>(withHealth).value = 7;

    int visited = 0;
    components.ForEach<SHealth, Component::SLocalTransform>(
        [&](Core::SEntity entity, SHealth& health,
            Component::SLocalTransform&) {
            EXPECT_EQ(entity, withHealth);
            EXPECT_EQ(health.value, 7);
            ++visited;
        });
    EXPECT_EQ(visited, 1);
}

TEST(EcsTests, RemoveKeepsOtherComponentsReachable) {
    Component::CManager components;
    Core::CEntityManager entities(components);
    const auto a = entities.Create("A");
    const auto b = entities.Create("B");
    const auto c = entities.Create("C");
    components.Add<SHealth>(a).value = 1;
    components.Add<SHealth>(b).value = 2;
    components.Add<SHealth>(c).value = 3;

    components.Remove<SHealth>(a); // c is swapped into a's slot
    EXPECT_FALSE(components.Has<SHealth>(a));
    EXPECT_EQ(components.TryGet<SHealth>(b)->value, 2);
    EXPECT_EQ(components.TryGet<SHealth>(c)->value, 3);
}

TEST(EcsTests, RenameRejectsDuplicates) {
    Component::CManager components;
    Core::CEntityManager entities(components);
    const auto a = entities.Create("A");
    entities.Create("B");

    EXPECT_FALSE(entities.Rename(a, "B"));
    EXPECT_FALSE(entities.Rename(a, ""));
    EXPECT_TRUE(entities.Rename(a, "C"));
    EXPECT_EQ(entities.GetName(a), "C");
}

} // namespace
