// 🌺💜 Violet: Extended C++ standard library
// Copyright (c) 2025-2027 Noelware, LLC. <team@noelware.org>, et al.
//
// Permission is hereby granted, free of charge, to any person obtaining a copy
// of this software and associated documentation files (the "Software"), to deal
// in the Software without restriction, including without limitation the rights
// to use, copy, modify, merge, publish, distribute, sublicense, and/or sell
// copies of the Software, and to permit persons to whom the Software is
// furnished to do so, subject to the following conditions:
//
// The above copyright notice and this permission notice shall be included in all
// copies or substantial portions of the Software.
//
// THE SOFTWARE IS PROVIDED "AS IS", WITHOUT WARRANTY OF ANY KIND, EXPRESS OR
// IMPLIED, INCLUDING BUT NOT LIMITED TO THE WARRANTIES OF MERCHANTABILITY,
// FITNESS FOR A PARTICULAR PURPOSE AND NONINFRINGEMENT. IN NO EVENT SHALL THE
// AUTHORS OR COPYRIGHT HOLDERS BE LIABLE FOR ANY CLAIM, DAMAGES OR OTHER
// LIABILITY, WHETHER IN AN ACTION OF CONTRACT, TORT OR OTHERWISE, ARISING FROM,
// OUT OF OR IN CONNECTION WITH THE SOFTWARE OR THE USE OR OTHER DEALINGS IN THE
// SOFTWARE.

#include <gtest/gtest.h>
#include <violet/Experimental/Collections/HashSet.h>
#include <violet/Experimental/Filesystem.h>

using namespace violet;
using namespace violet::filesystem;
using namespace violet::experimental;

namespace violet::fs::experimental {
namespace {

// root/
//   a.txt
//   sub/
//     b.txt
//     deeper/
//       c.txt
struct DirTest: public ::testing::Test {
    Optional<TempDir> Tmp;

    void SetUp() override
    {
        auto dir = TempBuilder().WithPrefix("violet-dir-").CreateDir();
        ASSERT_TRUE(dir) << dir.Error();
        this->Tmp = VIOLET_MOVE(dir.Value());

        Path root(this->Tmp->Path());
        ASSERT_TRUE(CreateDirectories(root.Join("sub/deeper")));
        ASSERT_TRUE(CreateFile(root.Join("a.txt")));
        ASSERT_TRUE(CreateFile(root.Join("sub/b.txt")));
        ASSERT_TRUE(CreateFile(root.Join("sub/deeper/c.txt")));
    }

    auto Root() -> Dir&
    {
        return this->Tmp->Dir();
    }
};

} // namespace

TEST_F(DirTest, EntriesSkipsDotEntries)
{
    auto entries = Root().Entries();
    ASSERT_TRUE(entries) << entries.Error();

    HashSet<String> names;
    while (auto entry = entries->Next()) {
        ASSERT_TRUE(*entry) << entry->Error();
        names.Insert((*entry)->Name);
    }

    EXPECT_EQ(names, (HashSet<String>{"a.txt", "sub"}));
}

TEST_F(DirTest, OpenDirAndMetadataAt)
{
    auto sub = Root().OpenDir("sub");
    ASSERT_TRUE(sub) << sub.Error();

    auto meta = (*sub)->MetadataAt("b.txt");
    ASSERT_TRUE(meta) << meta.Error();
    EXPECT_TRUE(meta->Type.File());

    EXPECT_FALSE(Root().OpenDir("a.txt"));
}

TEST_F(DirTest, RenameAcrossDirs)
{
    auto sub = Root().OpenDir("sub");
    ASSERT_TRUE(sub) << sub.Error();

    auto renamed = Root().Rename("a.txt", **sub, "moved.txt");
    ASSERT_TRUE(renamed) << renamed.Error();

    EXPECT_FALSE(*Root().TryExists("a.txt"));
    EXPECT_TRUE(*(*sub)->TryExists("moved.txt"));
}

TEST_F(DirTest, WalkVisitsEverything)
{
    auto walk = Root().Walk();
    ASSERT_TRUE(walk) << walk.Error();

    HashSet<String> seen;
    while (auto entry = walk->Next()) {
        ASSERT_TRUE(*entry) << entry->Error();
        seen.Insert((*entry)->Path.Data());
    }

    EXPECT_EQ(seen, (HashSet<String>{"a.txt", "sub", "sub/b.txt", "sub/deeper", "sub/deeper/c.txt"}));
}

TEST_F(DirTest, WalkRespectsMaxDepth)
{
    auto walk = Root().Walk({
        .MaxDepth = 1,
    });

    ASSERT_TRUE(walk) << walk.Error();
    while (auto entry = walk->Next()) {
        ASSERT_TRUE(*entry) << entry->Error();
        EXPECT_EQ((*entry)->Depth, 1) << (*entry)->Path.Data();
    }
}

TEST_F(DirTest, WalkSkipCurrentDir)
{
    auto walk = Root().Walk();
    ASSERT_TRUE(walk) << walk.Error();

    HashSet<String> seen;
    while (auto entry = walk->Next()) {
        ASSERT_TRUE(*entry) << entry->Error();
        if ((*entry)->Path.Data() == "sub") {
            walk->SkipCurrentDir();
        }

        seen.Insert((*entry)->Path.Data());
    }

    EXPECT_FALSE(seen.Contains("sub/b.txt"));
    EXPECT_TRUE(seen.Contains("a.txt"));
}

TEST_F(DirTest, RemoveAllDirsRelative)
{
    auto removed = Root().RemoveAllDirs("sub");
    ASSERT_TRUE(removed) << removed.Error();
    EXPECT_FALSE(*Root().TryExists("sub"));
}

} // namespace violet::fs::experimental
