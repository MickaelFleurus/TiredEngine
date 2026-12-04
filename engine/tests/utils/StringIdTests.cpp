#include <unordered_map>

#include <gtest/gtest.h>

#include "engine/utils/StringId.h"

namespace {

TEST(StringIdTests, SameNameSameId) {
    EXPECT_EQ(CStringId{"Player"}, CStringId{"Player"});
    EXPECT_FALSE(CStringId{"Player"} == CStringId{"player"});
}

TEST(StringIdTests, HashIsStableAcrossPlatforms) {
    // Known 64-bit FNV-1a values: saved hashes stay valid everywhere.
    static_assert(CStringId::Hash("") == 0xcbf29ce484222325ull);
    static_assert(CStringId::Hash("a") == 0xaf63dc4c8601ec8cull);
    static_assert(CStringId{"a"}.GetHash() == 0xaf63dc4c8601ec8cull);
}

TEST(StringIdTests, DefaultIsEmpty) {
    EXPECT_TRUE(CStringId{}.IsEmpty());
    EXPECT_TRUE(CStringId{""}.IsEmpty());
    EXPECT_EQ(CStringId{}, CStringId{""});
    EXPECT_FALSE(CStringId{"x"}.IsEmpty());
}

TEST(StringIdTests, WorksAsAMapKey) {
    std::unordered_map<CStringId, int, CStringIdHash> map;
    map[CStringId{"a"}] = 1;
    map[CStringId{"b"}] = 2;
    EXPECT_EQ(map.at(CStringId{"a"}), 1);
    EXPECT_EQ(map.at(CStringId{"b"}), 2);
}

#ifdef EDITOR_MODE
TEST(StringIdTests, EditorBuildsKeepTheName) {
    EXPECT_EQ(CStringId{"Player"}.GetName(), "Player");
}
#endif

} // namespace
