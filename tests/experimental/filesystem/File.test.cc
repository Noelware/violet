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

namespace violet::fs::experimental {

TEST(File, PositionalReadWrite)
{
    auto tmp = TempBuilder().CreateFile();
    ASSERT_TRUE(tmp) << tmp.Error();
    File& file = tmp->GetFile();

    const Vec<UInt8> data{'a', 'b', 'c', 'd'};
    ASSERT_TRUE(file.WriteAllAt(data, 4));

    auto meta = file.Metadata();
    ASSERT_TRUE(meta) << meta.Error();
    EXPECT_EQ(meta->Size, 8);

    Vec<UInt8> buf(4);
    auto read = file.ReadExactAt(buf, 4);
    ASSERT_TRUE(read) << read.Error();
    EXPECT_EQ(buf, data);
}

TEST(File, ReadExactAtPastEofFails)
{
    auto tmp = TempBuilder().CreateFile();
    ASSERT_TRUE(tmp) << tmp.Error();

    Vec<UInt8> buf(16);
    auto read = tmp->GetFile().ReadExactAt(buf, 0);
    ASSERT_FALSE(read);
    EXPECT_EQ(read.Error().Kind(), io::experimental::ErrorKind::UnexpectedEof);
}

TEST(File, SetLengthTruncatesAndExtends)
{
    auto tmp = TempBuilder().CreateFile();
    ASSERT_TRUE(tmp) << tmp.Error();
    File& file = tmp->GetFile();

    ASSERT_TRUE(io::experimental::WriteAll(file, Str{"0123456789"}));

    ASSERT_TRUE(file.SetLength(3));
    EXPECT_EQ(file.Metadata()->Size, 3);

    ASSERT_TRUE(file.SetLength(100));
    EXPECT_EQ(file.Metadata()->Size, 100);
}

TEST(File, SyncSucceeds)
{
    auto tmp = TempBuilder().CreateFile();
    ASSERT_TRUE(tmp) << tmp.Error();

    auto sync = tmp->GetFile().Sync();
    ASSERT_TRUE(sync) << sync.Error();

    auto data = tmp->GetFile().SyncData();
    ASSERT_TRUE(data) << data.Error();
}

TEST(File, TryCloneSeesSameContents)
{
    auto tmp = TempBuilder().CreateFile();
    ASSERT_TRUE(tmp) << tmp.Error();

    auto clone = tmp->GetFile().TryClone();
    ASSERT_TRUE(clone) << clone.Error();

    ASSERT_TRUE((*clone)->WriteAllAt(Vec<UInt8>{'x'}, 0));
    EXPECT_EQ(tmp->GetFile().Metadata()->Size, 1);
}

TEST(File, CreateNewFailsIfExists)
{
    auto tmp = TempBuilder().CreateFile();
    ASSERT_TRUE(tmp) << tmp.Error();

    auto again = FileSystems::Default().Open(tmp->Path(), OpenOptions{}.Write().CreateNew());
    EXPECT_FALSE(again);
}

} // namespace violet::fs::experimental
