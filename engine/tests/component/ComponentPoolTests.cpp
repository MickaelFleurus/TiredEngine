#include <gtest/gtest.h>

#include "engine/component/ComponentManager2.h"
#include "engine/component/TransformComponent.h"
#include "engine/core/EntityManager.h"
#include "engine/utils/ComponentParserRegistry.h"

namespace {

TEST(ComponentPoolTests, CreateReturnsTheExistingComponent) {
    Component::CPool<int> pool;
    const Core::SEntity entity{0, 0};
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

namespace {

TEST(EntityManagerTests, RenameIsSeenThroughEveryHandle) {
    Component::CManager components;
    Core::CEntityManager entities(components);
    const auto entity = entities.Create(CStringId{"Old"});
    const auto copy = entity;
    components.GetPool<Component::SLocalTransform>();

    ASSERT_TRUE(entities.Rename(entity, "New"));
    EXPECT_EQ(entities.GetName(copy), CStringId{"New"});
    EXPECT_EQ(entities.GetEntity(CStringId{"New"}), entity);
    EXPECT_FALSE(entities.GetEntity(CStringId{"Old"}).has_value());
}

TEST(EntityManagerTests, DestroyedEntityHasNoName) {
    Component::CManager components;
    Core::CEntityManager entities(components);
    const auto entity = entities.Create(CStringId{"Gone"});
    entities.Destroy(entity);
    EXPECT_TRUE(entities.GetName(entity).IsEmpty());
    EXPECT_FALSE(entities.GetEntity(CStringId{"Gone"}).has_value());
}

} // namespace

namespace {

TEST(ComponentPoolTests, UpdateListenersOutliveTheRegistrationCall) {
    Component::CPool<int> pool;
    const Core::SEntity entity{0, 0};
    pool.Create(entity);

    CToken token;
    int notifications = 0;
    pool.RegisterUpdateListener(
        [&notifications](Core::SEntity) { ++notifications; }, token);
    volatile char scratch[512] = {};
    (void)scratch;

    pool.Update(entity, [](int& value) { value = 3; });
    EXPECT_EQ(notifications, 1);
    EXPECT_EQ(pool.Get(entity), 3);
}

} // namespace

namespace {

TEST(EntityManagerTests, ClearDestroysEntitiesAndTheirComponents) {
    Component::CManager components;
    Core::CEntityManager entities(components);
    const auto a = entities.Create(CStringId{"A"});
    entities.Create(CStringId{"B"});

    entities.Clear();
    EXPECT_TRUE(entities.GetEntities().empty());
    EXPECT_FALSE(entities.IsAlive(a));
    EXPECT_EQ(components.GetPool<Component::SLocalTransform>().Size(), 0u);
    entities.Create(CStringId{"A"});
    EXPECT_TRUE(entities.GetEntity(CStringId{"A"}).has_value());
}

} // namespace

namespace {

TEST(EntityManagerTests, DuplicateNamesDoNotStealTheFirstEntity) {
    Component::CManager components;
    Core::CEntityManager entities(components);
    const auto first = entities.Create(CStringId{"Brick"});
    const auto second = entities.Create(CStringId{"Brick"});

    EXPECT_EQ(entities.GetEntity(CStringId{"Brick"}), first);
#ifdef EDITOR_MODE
    EXPECT_EQ(entities.GetName(second).GetName(), "Brick (2)");
    EXPECT_EQ(entities.GetEntity(CStringId{"Brick (2)"}), second);
#endif
    entities.Destroy(second);
    EXPECT_EQ(entities.GetEntity(CStringId{"Brick"}), first);
}

} // namespace

namespace {

TEST(TransformTests, DefaultRotationIsIdentity) {
    Component::CManager components;
    Core::CEntityManager entities(components);
    const auto entity = entities.Create(CStringId{"E"});
    const auto& rotation =
        components.GetPool<Component::SLocalTransform>().Get(entity).rotation;
    EXPECT_EQ(rotation, glm::identity<glm::quat>());
}

TEST(TransformTests, ZeroRotationInAFileMeansNoRotation) {
    Component::CManager components;
    Core::CEntityManager entities(components);
    const auto entity = entities.Create(CStringId{"E"});
    const nlohmann::json transform = {{"rot", {0.0, 0.0, 0.0, 0.0}}};
    ASSERT_TRUE(
        ComponentRegistry::Apply("Transform", components, entity, transform));
    EXPECT_EQ(
        components.GetPool<Component::SLocalTransform>().Get(entity).rotation,
        glm::identity<glm::quat>());
}

} // namespace
