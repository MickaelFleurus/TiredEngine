#include <filesystem>
#include <fstream>
#include <sstream>
#include <string>

#include <gtest/gtest.h>

#include "engine/utils/FileHandler.h"

namespace {

namespace fs = std::filesystem;

void WriteFile(const fs::path& path, const std::string& text) {
    fs::create_directories(path.parent_path());
    std::ofstream(path, std::ios::binary) << text;
}

std::string ReadFile(const fs::path& path) {
    std::ifstream input(path, std::ios::binary);
    std::stringstream buffer;
    buffer << input.rdbuf();
    return buffer.str();
}

class AssetExtractionTests : public ::testing::Test {
protected:
    void SetUp() override {
        mRoot =
            fs::temp_directory_path() /
            ("tired_assets_" +
             std::to_string(::testing::UnitTest::GetInstance()->random_seed()));
        fs::remove_all(mRoot);
        mBundle = mRoot / "bundle";
        mInstalled = mRoot / "installed";
        WriteFile(mBundle / "scene/debug.json", "{}");
        WriteFile(mBundle / "shaders/ui.spv", std::string("\0\1\2\3", 4));
        WriteFile(mBundle / "asset_manifest.txt",
                  "stamp-1\nscene/debug.json\nshaders/ui.spv\n");
        mPreviousDirectory = fs::current_path();
        fs::current_path(mBundle);
    }

    void TearDown() override {
        fs::current_path(mPreviousDirectory);
        fs::remove_all(mRoot);
    }

    fs::path mRoot;
    fs::path mBundle;
    fs::path mInstalled;
    fs::path mPreviousDirectory;
};

TEST_F(AssetExtractionTests, CopiesEveryListedFile) {
    ASSERT_TRUE(Utils::ExtractBundledAssets(mInstalled));

    EXPECT_EQ(ReadFile(mInstalled / "scene/debug.json"), "{}");
    EXPECT_EQ(ReadFile(mInstalled / "shaders/ui.spv"),
              std::string("\0\1\2\3", 4));
    EXPECT_EQ(ReadFile(mInstalled / "asset_manifest.txt"),
              ReadFile(mBundle / "asset_manifest.txt"));
}

TEST_F(AssetExtractionTests, SkipsExtractionWhenStampIsUnchanged) {
    ASSERT_TRUE(Utils::ExtractBundledAssets(mInstalled));
    fs::remove(mInstalled / "scene/debug.json");

    ASSERT_TRUE(Utils::ExtractBundledAssets(mInstalled));
    EXPECT_FALSE(fs::exists(mInstalled / "scene/debug.json"));
}

TEST_F(AssetExtractionTests, ExtractsAgainWhenStampChanges) {
    ASSERT_TRUE(Utils::ExtractBundledAssets(mInstalled));
    WriteFile(mBundle / "scene/debug.json", "{\"new\": true}");
    WriteFile(mBundle / "asset_manifest.txt",
              "stamp-2\nscene/debug.json\nshaders/ui.spv\n");

    ASSERT_TRUE(Utils::ExtractBundledAssets(mInstalled));
    EXPECT_EQ(ReadFile(mInstalled / "scene/debug.json"), "{\"new\": true}");
}

TEST_F(AssetExtractionTests, FailsWithoutManifestOrWithMissingFile) {
    fs::remove(mBundle / "shaders/ui.spv");
    EXPECT_FALSE(Utils::ExtractBundledAssets(mInstalled));
    EXPECT_FALSE(fs::exists(mInstalled / "asset_manifest.txt"));

    fs::remove(mBundle / "asset_manifest.txt");
    EXPECT_FALSE(Utils::ExtractBundledAssets(mInstalled));
}

} // namespace
