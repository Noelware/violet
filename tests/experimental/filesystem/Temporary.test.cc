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

TEST(TempDir, DeletedOnDrop)
{
    Path path;
    {
        auto dir = TempBuilder().WithPrefix("violet-").CreateDir();
        ASSERT_TRUE(dir) << dir.Error();

        path = Path(dir->Path());
        ASSERT_TRUE(Exists(path));
    }

    EXPECT_FALSE(Exists(path));
}

TEST(TempDir, KeepPreventsDeletion)
{
    auto dir = TempBuilder().CreateDir();
    ASSERT_TRUE(dir) << dir.Error();

    Path path = std::move(*dir).Keep();
    ASSERT_TRUE(Exists(path));

    auto rm = RemoveAllDirs(path);
    ASSERT_TRUE(rm) << rm.Error();
}

TEST(TempDir, CloseRemovesNonEmptyTree)
{
    auto dir = TempBuilder().CreateDir();
    ASSERT_TRUE(dir) << dir.Error();

    Path path(dir->Path());
    ASSERT_TRUE(CreateDirectories(path.Join("a/b/c")));
    ASSERT_TRUE(CreateFile(path.Join("a/b/file.txt")));

    auto closed = std::move(*dir).Close();
    ASSERT_TRUE(closed) << closed.Error();
    EXPECT_FALSE(Exists(path));
}

TEST(TempFile, PrefixAndSuffix)
{
    auto file = TempBuilder().WithPrefix("pre-").WithSuffix(".txt").CreateFile();
    ASSERT_TRUE(file) << file.Error();

    Str name = file->Path().Filename();
    EXPECT_TRUE(name.starts_with("pre-")) << name;
    EXPECT_TRUE(name.ends_with(".txt")) << name;
}

TEST(TempFile, DeletedOnDrop)
{
    Path path;
    {
        auto file = TempBuilder().CreateFile();
        ASSERT_TRUE(file) << file.Error();

        path = Path(file->Path());
        ASSERT_TRUE(Exists(path));
    }

    EXPECT_FALSE(Exists(path));
}

TEST(TempFile, PersistMovesIntoPlace)
{
    auto dir = TempBuilder().CreateDir();
    ASSERT_TRUE(dir) << dir.Error();

    auto file = TempBuilder().CreateFile();
    ASSERT_TRUE(file) << file.Error();

    ASSERT_TRUE(io::experimental::WriteAll(file->GetFile(), Str{"persisted"}));

    Path old(file->Path());
    Path dst = Path(dir->Path()).Join("kept.txt");

    auto persisted = std::move(*file).Persist(dst);
    ASSERT_TRUE(persisted) << persisted.Error();

    EXPECT_FALSE(Exists(old));
    EXPECT_TRUE(Exists(dst));
}

TEST(TempFile, AnonymousFileIsUsable)
{
    auto file = CreateAnonTempFile();
    ASSERT_TRUE(file) << file.Error();

    const Vec<UInt8> data{'a', 'n', 'o', 'n'};
    ASSERT_TRUE(file->WriteAllAt(data, 0));

    Vec<UInt8> buf(data.size());
    auto read = file->ReadExactAt(buf, 0);
    ASSERT_TRUE(read) << read.Error();
    EXPECT_EQ(buf, data);
}

} // namespace violet::fs::experimental
