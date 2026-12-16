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
#include <violet/Experimental/Filesystem.h>
#include <violet/IO/Experimental/IO.h>

using namespace violet::filesystem;

namespace violet::fs::experimental {
namespace {

struct FilesystemTest: public ::testing::Test {
    Optional<TempDir> Tmp;
    Path Root;

    void SetUp() override
    {
        auto dir = TempBuilder().WithPrefix("violet-fs-").CreateDir();
        ASSERT_TRUE(dir) << dir.Error();

        this->Root = Path(dir->Path());
        this->Tmp = VIOLET_MOVE(dir.Value());
    }

    static void WriteFile(const Path& path, Str contents)
    {
        auto file = CreateFile(path);
        ASSERT_TRUE(file) << file.Error();

        auto res = io::experimental::WriteAll(**file, contents);
        ASSERT_TRUE(res) << res.Error();
    }

    static auto ReadFile(const Path& path) -> String
    {
        auto file = FileSystems::Default().Open(path, OpenOptions{}.Read());
        VIOLET_ASSERT(file, "failed to open file");

        auto contents = io::experimental::ReadToString(**file);
        VIOLET_ASSERT(contents, "failed to read file");

        return VIOLET_MOVE(contents.Value());
    }
};

} // namespace

TEST_F(FilesystemTest, CreateAndRemoveDirectory)
{
    Path dir = Root.Join("dir");

    auto created = CreateDirectory(dir);
    ASSERT_TRUE(created) << created.Error();
    EXPECT_TRUE(Exists(dir));

    EXPECT_FALSE(CreateDirectory(dir));

    auto removed = RemoveDirectory(dir);
    ASSERT_TRUE(removed) << removed.Error();
    EXPECT_FALSE(Exists(dir));
}

TEST_F(FilesystemTest, RemoveDirectoryFailsWhenNotEmpty)
{
    Path dir = Root.Join("dir");
    ASSERT_TRUE(CreateDirectory(dir));
    WriteFile(dir.Join("x"), "x");

    EXPECT_FALSE(RemoveDirectory(dir));
    EXPECT_TRUE(Exists(dir));
}

TEST_F(FilesystemTest, CreateDirectoriesIsIdempotent)
{
    Path deep = Root.Join("a/b/c/d");

    auto first = CreateDirectories(deep);
    ASSERT_TRUE(first) << first.Error();

    auto second = CreateDirectories(deep);
    ASSERT_TRUE(second) << second.Error();

    EXPECT_TRUE(Exists(deep));
}

TEST_F(FilesystemTest, RemoveAllDirsRemovesTree)
{
    ASSERT_TRUE(CreateDirectories(Root.Join("tree/a/b")));
    ASSERT_TRUE(CreateDirectories(Root.Join("tree/c")));
    WriteFile(Root.Join("tree/a/b/f1"), "1");
    WriteFile(Root.Join("tree/c/f2"), "2");
    ASSERT_TRUE(Symlink(Root.Join("tree/c/f2"), Root.Join("tree/link")));

    auto removed = RemoveAllDirs(Root.Join("tree"));
    ASSERT_TRUE(removed) << removed.Error();
    EXPECT_FALSE(Exists(Root.Join("tree")));
}

TEST_F(FilesystemTest, RemoveAllDirsDoesNotFollowSymlinks)
{
    Path outside = Root.Join("outside");
    ASSERT_TRUE(CreateDirectory(outside));
    WriteFile(outside.Join("keep"), "keep");

    ASSERT_TRUE(CreateDirectory(Root.Join("tree")));
    ASSERT_TRUE(Symlink(outside, Root.Join("tree/escape")));

    ASSERT_TRUE(RemoveAllDirs(Root.Join("tree")));
    EXPECT_TRUE(Exists(outside.Join("keep")));
}

TEST_F(FilesystemTest, CopyReturnsBytesWritten)
{
    WriteFile(Root.Join("src"), "hello, world");

    auto copied = Copy(Root.Join("src"), Root.Join("dst"));
    ASSERT_TRUE(copied) << copied.Error();
    EXPECT_EQ(*copied, 12);
    EXPECT_EQ(ReadFile(Root.Join("dst")), "hello, world");
}

TEST_F(FilesystemTest, Rename)
{
    WriteFile(Root.Join("from"), "data");

    auto renamed = Rename(Root.Join("from"), Root.Join("to"));
    ASSERT_TRUE(renamed) << renamed.Error();

    EXPECT_FALSE(Exists(Root.Join("from")));
    EXPECT_EQ(ReadFile(Root.Join("to")), "data");
}

TEST_F(FilesystemTest, SymlinkAndReadLink)
{
    WriteFile(Root.Join("target"), "t");

    auto linked = Symlink(Root.Join("target"), Root.Join("link"));
    ASSERT_TRUE(linked) << linked.Error();

    auto target = ReadLink(Root.Join("link"));
    ASSERT_TRUE(target) << target.Error();
    EXPECT_EQ(target->Data(), Root.Join("target").Data());

    auto meta = FileSystems::Default().Metadata(Root.Join("link"), SymlinkResolution::NoFollow);
    ASSERT_TRUE(meta) << meta.Error();
    EXPECT_TRUE(meta->Type.Symlink());
}

TEST_F(FilesystemTest, MetadataReportsTypeAndSize)
{
    WriteFile(Root.Join("f"), "12345");

    auto file = FileSystems::Default().Metadata(Root.Join("f"));
    ASSERT_TRUE(file) << file.Error();
    EXPECT_TRUE(file->Type.File());
    EXPECT_EQ(file->Size, 5);

    auto dir = FileSystems::Default().Metadata(Root);
    ASSERT_TRUE(dir) << dir.Error();
    EXPECT_TRUE(dir->Type.Dir());
}

TEST_F(FilesystemTest, TryExistsOnMissingPath)
{
    auto exists = TryExists(Root.Join("nope"));
    ASSERT_TRUE(exists) << exists.Error();
    EXPECT_FALSE(*exists);
}

} // namespace violet::fs::experimental
