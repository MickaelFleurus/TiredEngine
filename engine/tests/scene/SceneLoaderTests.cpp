#include <gtest/gtest.h>

#include "engine/component/ComponentManager.h"
#include "engine/component/Components.h"
#include "engine/core/EntityManager.h"
#include "engine/scene/SceneLoader.h"

namespace {

class SceneLoaderTests : public ::testing::Test {
protected:
    Component::CManager components;
    Core::CEntityManager entities{components};
    Scene::CSceneLoader loader{entities, components};
};

TEST_F(SceneLoaderTests, LoadsTheDebugScene) {
    ASSERT_TRUE(loader.Load(std::filesystem::path(ENGINE_ASSETS_DIR) /
                            "scene/debug.json"));
    EXPECT_EQ(entities.GetEntities().size(), 9u);

    const auto playerStart = entities.Find("PlayerStart");
    const auto group = entities.Find("Group");
    ASSERT_TRUE(playerStart && group);
    EXPECT_EQ(components.TryGet<Component::SHierarchy>(*playerStart)->parent,
              *group);

    const auto sprite = entities.Find("Sprite");
    ASSERT_TRUE(sprite);
    EXPECT_EQ(components.TryGet<Component::SSprite>(*sprite)->spriteName,
              "paddles/Hearts.png");

    const auto goblin = entities.Find("Goblin_01");
    ASSERT_TRUE(goblin);
    EXPECT_EQ(components.TryGet<Component::SText>(*goblin)->fontName, "arial");
}

TEST_F(SceneLoaderTests, SaveRoundTripsKnownAndUnknownComponents) {
    ASSERT_TRUE(loader.Load(std::filesystem::path(ENGINE_ASSETS_DIR) /
                            "scene/debug.json"));
    const auto saved = loader.SaveToJson();

    Component::CManager otherComponents;
    Core::CEntityManager otherEntities{otherComponents};
    Scene::CSceneLoader otherLoader{otherEntities, otherComponents};
    ASSERT_TRUE(otherLoader.LoadFromJson(saved));
    EXPECT_EQ(otherLoader.SaveToJson(), saved);

    // A component the engine does not know survives the round trip.
    const auto& goblin = saved.at("entities").at(3);
    EXPECT_EQ(goblin.at("name"), "Goblin_01");
    EXPECT_TRUE(goblin.at("components").contains("EnemyAI"));
}

TEST_F(SceneLoaderTests, LoadingReplacesTheWorld) {
    const nlohmann::json scene = {
        {"sceneName", "small"},
        {"version", 1},
        {"entities", {{{"name", "Only"}}}},
    };
    entities.Create("Leftover");
    ASSERT_TRUE(loader.LoadFromJson(scene));
    EXPECT_EQ(entities.GetEntities().size(), 1u);
    EXPECT_TRUE(entities.Find("Only"));
}

TEST_F(SceneLoaderTests, MalformedSceneLeavesAnEmptyWorld) {
    const nlohmann::json scene = {{"sceneName", "bad"},
                                  {"entities", {{{"noName", 1}}}}};
    EXPECT_FALSE(loader.LoadFromJson(scene));
    EXPECT_TRUE(entities.GetEntities().empty());
}

TEST_F(SceneLoaderTests, ZeroQuaternionBecomesIdentity) {
    const nlohmann::json scene = {
        {"sceneName", "rot"},
        {"entities",
         {{{"name", "E"}, {"transform", {{"rot", {0.0, 0.0, 0.0, 0.0}}}}}}},
    };
    ASSERT_TRUE(loader.LoadFromJson(scene));
    const auto rotation =
        components.TryGet<Component::SLocalTransform>(*entities.Find("E"))
            ->rotation;
    EXPECT_FLOAT_EQ(rotation.w, 1.0f);
}

} // namespace
