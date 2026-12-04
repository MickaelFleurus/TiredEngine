#include <gtest/gtest.h>

#include <glm/gtc/quaternion.hpp>

#include "engine/component/ComponentManager2.h"
#include "engine/component/TransformComponent.h"
#include "engine/component/UiComponents.h"
#include "engine/core/EntityManager.h"
#include "engine/core/TransformSystem.h"

namespace {

class TransformSystemTests : public ::testing::Test {
protected:
    Core::SEntity Make(const char* name, glm::vec3 position,
                       const char* parent = nullptr) {
        const auto entity = entities.Create(CStringId{name});
        components.GetPool<Component::SLocalTransform>().Update(
            entity, [&](auto& local) { local.position = position; });
        if (parent) {
            auto& hierarchy =
                components.GetPool<Component::SHierarchy>().Create(entity);
            hierarchy.parent = CStringId{parent};
        }
        return entity;
    }

    glm::vec3 WorldPosition(Core::SEntity entity) {
        return components.GetPool<Component::SWorldTransform>()
            .Get(entity)
            .position;
    }

    void SetLocal(Core::SEntity entity, glm::quat rotation, glm::vec3 scale) {
        components.GetPool<Component::SLocalTransform>().Update(
            entity, [&](auto& local) {
                local.rotation = rotation;
                local.scale = scale;
            });
    }

    Component::CManager components;
    Core::CEntityManager entities{components};
};

void ExpectNear(glm::vec3 actual, glm::vec3 expected) {
    EXPECT_NEAR(actual.x, expected.x, 1e-4f);
    EXPECT_NEAR(actual.y, expected.y, 1e-4f);
    EXPECT_NEAR(actual.z, expected.z, 1e-4f);
}

TEST_F(TransformSystemTests, RootsUseTheirLocalTransform) {
    const auto root = Make("Root", {10.0f, 20.0f, 3.0f});
    Core::UpdateWorldTransforms(entities, components);
    ExpectNear(WorldPosition(root), {10.0f, 20.0f, 3.0f});
}

TEST_F(TransformSystemTests, ChildrenFollowTheirParents) {
    Make("Parent", {100.0f, 50.0f, 2.0f});
    const auto child = Make("Child", {10.0f, 5.0f, 1.0f}, "Parent");
    const auto grandChild = Make("GrandChild", {1.0f, 1.0f, 1.0f}, "Child");
    Core::UpdateWorldTransforms(entities, components);
    ExpectNear(WorldPosition(child), {110.0f, 55.0f, 3.0f});
    ExpectNear(WorldPosition(grandChild), {111.0f, 56.0f, 4.0f});
}

TEST_F(TransformSystemTests, ChildrenCreatedBeforeTheirParentStillFollowIt) {
    const auto child = Make("Child", {10.0f, 0.0f, 0.0f}, "Parent");
    Make("Parent", {100.0f, 0.0f, 0.0f});
    Core::UpdateWorldTransforms(entities, components);
    ExpectNear(WorldPosition(child), {110.0f, 0.0f, 0.0f});
}

TEST_F(TransformSystemTests, ParentRotationAndScaleApplyToChildren) {
    const auto parent = Make("Parent", {100.0f, 100.0f, 0.0f});
    SetLocal(parent,
             glm::angleAxis(glm::radians(90.0f), glm::vec3{0.0f, 0.0f, 1.0f}),
             {2.0f, 2.0f, 1.0f});
    const auto child = Make("Child", {10.0f, 0.0f, 0.0f}, "Parent");
    Core::UpdateWorldTransforms(entities, components);
    ExpectNear(WorldPosition(child), {100.0f, 120.0f, 0.0f});
    const auto& world =
        components.GetPool<Component::SWorldTransform>().Get(child);
    ExpectNear(world.scale, {2.0f, 2.0f, 1.0f});
}

TEST_F(TransformSystemTests, MissingParentMeansRoot) {
    const auto orphan = Make("Orphan", {5.0f, 5.0f, 0.0f}, "Nobody");
    Core::UpdateWorldTransforms(entities, components);
    ExpectNear(WorldPosition(orphan), {5.0f, 5.0f, 0.0f});
}

TEST_F(TransformSystemTests, CyclesDoNotHang) {
    const auto a = Make("A", {1.0f, 0.0f, 0.0f}, "B");
    const auto b = Make("B", {0.0f, 1.0f, 0.0f}, "A");
    Core::UpdateWorldTransforms(entities, components);
    const glm::vec3 both{1.0f, 1.0f, 0.0f};
    const bool aIsRoot = WorldPosition(a) == glm::vec3{1.0f, 0.0f, 0.0f} &&
                         WorldPosition(b) == both;
    const bool bIsRoot = WorldPosition(b) == glm::vec3{0.0f, 1.0f, 0.0f} &&
                         WorldPosition(a) == both;
    EXPECT_TRUE(aIsRoot || bIsRoot);
}

} // namespace
