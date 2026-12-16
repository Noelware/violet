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
#include <violet/Experimental/Buf.h>
#include <violet/Experimental/Unique.h>
#include <violet/IO/Experimental/IO.h>
#include <violet/IO/Experimental/Input/ByteArrayInputStream.h>
#include <violet/IO/Experimental/Output/BytesOutputStream.h>
#include <violet/IO/Experimental/Output/ContainerOutputStream.h>
#include <violet/IO/Experimental/Slice.h>
#include <violet/IO/Experimental/StreamHandle.h>

#include "tests/experimental/io/TestStreams.h"

using namespace violet::experimental;

namespace violet::io::experimental {

using namespace test_support;

TEST(IO, ReadAppendsToBytes)
{
    TrickleInput in("hello", 3);
    Bytes buf;

    auto first = Read(in, buf);
    ASSERT_TRUE(first) << first.Error();
    EXPECT_EQ(*first, 3U);

    auto second = Read(in, buf);
    ASSERT_TRUE(second) << second.Error();
    EXPECT_EQ(*second, 2U);

    auto done = Read(in, buf);
    ASSERT_TRUE(done) << done.Error();
    EXPECT_EQ(*done, 0U);

    EXPECT_EQ(str(Slice{buf}.AsSpan()), "hello");
}

TEST(IO, ReadExactAcrossShortReads)
{
    TrickleInput in("abcdefgh", 3);
    Array<UInt8, 8> buf{};

    auto filled = ReadExact(in, buf);
    ASSERT_TRUE(filled) << filled.Error();
    EXPECT_EQ(str(buf), "abcdefgh");

    TrickleInput tooShort("abc", 2);
    Array<UInt8, 5> big{};

    auto eof = ReadExact(tooShort, big);
    ASSERT_TRUE(eof.Err());
    EXPECT_EQ(eof.Error().Kind(), ErrorKind::UnexpectedEof);
}

TEST(IO, ReadUntilIncludesTheDelimiterAndLeavesTheRest)
{
    ByteArrayInputStream in("key=value;rest", 3);

    auto field = ReadUntil(in, ';');
    ASSERT_TRUE(field) << field.Error();
    EXPECT_EQ(field->First, 10U);
    EXPECT_EQ(str(field->Second), "key=value;");

    auto rest = ReadToString(in);
    ASSERT_TRUE(rest) << rest.Error();
    EXPECT_EQ(*rest, "rest");

    auto none = ReadUntil(in, ';');
    ASSERT_TRUE(none) << none.Error();
    EXPECT_EQ(none->First, 0U);
    EXPECT_TRUE(none->Second.empty());
}

TEST(IO, ReadUntilWithoutTheDelimiterReadsEverything)
{
    ByteArrayInputStream in("abc", 1);

    auto all = ReadUntil(in, ';');
    ASSERT_TRUE(all) << all.Error();
    EXPECT_EQ(all->First, 3U);
    EXPECT_EQ(str(all->Second), "abc");
}

TEST(IO, ReadToEndCollectsEveryByte)
{
    const String big(20'000, 'v');
    TrickleInput in(big, 1000);

    auto all = ReadToEnd(in);
    ASSERT_TRUE(all) << all.Error();
    EXPECT_EQ(all->size(), big.size());
    EXPECT_EQ(str(*all), big);
}

TEST(IO, ReadToStringRetriesInterruptedReads)
{
    TrickleInput in("interrupted, but fine", 4);
    in.Interrupting = true;

    auto text = ReadToString(in);
    ASSERT_TRUE(text) << text.Error();
    EXPECT_EQ(*text, "interrupted, but fine");
    EXPECT_GT(in.Reads, 1U);
}

TEST(IO, WriteAllLoopsOverShortWrites)
{
    ShortWriteOutput out(3);

    auto result = WriteAll(out, "hello world");
    ASSERT_TRUE(result) << result.Error();
    EXPECT_EQ(out.Data, "hello world");
    EXPECT_EQ(out.Writes, 4U);
}

TEST(IO, WriteAllReportsWriteZero)
{
    ShortWriteOutput out(0);

    auto result = WriteAll(out, "x");
    ASSERT_TRUE(result.Err());
    EXPECT_EQ(result.Error().Kind(), ErrorKind::WriteZero);

    auto empty = WriteAll(out, "");
    ASSERT_TRUE(empty) << empty.Error();
    EXPECT_EQ(out.Writes, 1U) << "an empty write never calls `Write()`";
}

TEST(IO, WriteAllTakesABuf)
{
    ShortWriteOutput out;
    const Buf buf = Buf::FromStatic("static bytes");

    auto result = WriteAll(out, buf);
    ASSERT_TRUE(result) << result.Error();
    EXPECT_EQ(out.Data, "static bytes");
}

TEST(IO, WriteAllIntoLentBuffers)
{
    VecOutputStream out;

    auto result = WriteAll(static_cast<ZeroCopyOutputStream&>(out), bytes("zero-copy"));
    ASSERT_TRUE(result) << result.Error();
    EXPECT_EQ(out.ByteCount(), 9U);
    EXPECT_EQ(str(VIOLET_MOVE(out).Take()), "zero-copy");
}

TEST(IO, CopyZeroCopyToZeroCopy)
{
    ByteArrayInputStream in("abcdef", 2);
    BytesOutputStream out;

    auto copied = Copy(in, out);
    ASSERT_TRUE(copied) << copied.Error();
    EXPECT_EQ(*copied, 6U);
    EXPECT_EQ(str(out.Get()), "abcdef");
}

TEST(IO, CopyZeroCopyToPlain)
{
    ByteArrayInputStream in("abcdef", 2);
    ShortWriteOutput out(1);

    auto copied = Copy(in, out);
    ASSERT_TRUE(copied) << copied.Error();
    EXPECT_EQ(*copied, 6U);
    EXPECT_EQ(out.Data, "abcdef");
}

TEST(IO, CopyPlainToZeroCopy)
{
    TrickleInput in("abcdef", 4);
    StringOutputStream out;

    auto copied = Copy(in, out);
    ASSERT_TRUE(copied) << copied.Error();
    EXPECT_EQ(*copied, 6U);
    EXPECT_EQ(VIOLET_MOVE(out).Take(), "abcdef");
}

TEST(IO, CopyPlainToPlain)
{
    TrickleInput in("abcdef", 4);
    ShortWriteOutput out(2);

    auto copied = Copy(in, out);
    ASSERT_TRUE(copied) << copied.Error();
    EXPECT_EQ(*copied, 6U);
    EXPECT_EQ(out.Data, "abcdef");
}

TEST(IO, ReadLineStripsTerminatorsButCountsThem)
{
    ByteArrayInputStream in("first\r\nsecond\nlast", 3);

    auto a = ReadLine(in);
    ASSERT_TRUE(a) << a.Error();
    EXPECT_EQ(a->First, 7U);
    EXPECT_EQ(a->Second.AsStr(), "first");

    auto b = ReadLine(in);
    ASSERT_TRUE(b) << b.Error();
    EXPECT_EQ(b->First, 7U);
    EXPECT_EQ(b->Second.AsStr(), "second");

    auto c = ReadLine(in);
    ASSERT_TRUE(c) << c.Error();
    EXPECT_EQ(c->First, 4U);
    EXPECT_EQ(c->Second.AsStr(), "last");

    auto d = ReadLine(in);
    ASSERT_TRUE(d) << d.Error();
    EXPECT_EQ(d->First, 0U);
    EXPECT_EQ(d->Second.Size(), 0U);
}

TEST(IO, LinesAcrossOneByteChunks)
{
    ByteArrayInputStream in("a\nb\r\n\nc", 1);

    Vec<String> lines;
    for (auto line: Lines(in)) {
        ASSERT_TRUE(line) << line.Error();
        lines.emplace_back(line->AsStr());
    }

    EXPECT_EQ(lines, (Vec<String>{"a", "b", "", "c"}));
}

TEST(IO, LinesIgnoresATrailingNewline)
{
    ByteArrayInputStream in("only\n");

    Vec<String> lines;
    for (auto line: Lines(in)) {
        ASSERT_TRUE(line) << line.Error();
        lines.emplace_back(line->AsStr());
    }

    EXPECT_EQ(lines, (Vec<String>{"only"}));
}

TEST(IO, LinesYieldsAnErrorOnceThenStops)
{
    OnlyZeroCopy in("a\nb", 0, /*failAtEnd=*/true);
    Lines lines(in);

    auto first = lines.Next();
    ASSERT_TRUE(first);
    ASSERT_TRUE(*first) << first->Error();
    EXPECT_EQ((*first)->AsStr(), "a");

    auto second = lines.Next();
    ASSERT_TRUE(second);
    ASSERT_TRUE(second->Err());
    EXPECT_EQ(second->Error().Kind(), ErrorKind::UnexpectedEof);

    EXPECT_FALSE(lines.Next());
}

TEST(Slice, ViewsBytesWithoutTheNulTerminator)
{
    Slice literal("hello");
    EXPECT_EQ(literal.Size(), 5U);

    literal.Advance(2);
    EXPECT_EQ(str(literal), "llo");

    const String owned = "owned";
    EXPECT_EQ(Slice{owned}.Size(), 5U);

    const Buf buf = Buf::FromStatic("buf");
    EXPECT_EQ(Slice{buf}.Data(), reinterpret_cast<const UInt8*>(buf.AsStr().data()));

    EXPECT_TRUE(Slice{}.Empty());
    EXPECT_EQ(Slice{}.Data(), nullptr);
}

TEST(StreamHandle, BorrowsLvalues)
{
    Int32 drops = 0;
    {
        CountingInput borrowed(drops);
        {
            StreamHandle<InputStream> handle(borrowed);
            EXPECT_FALSE(handle.Owned());
            EXPECT_EQ(&handle.Get(), &borrowed);
        }

        EXPECT_EQ(drops, 0) << "a borrowed stream isn't destroyed by the handle";
    }

    EXPECT_EQ(drops, 1);
}

TEST(StreamHandle, OwnsRvaluesAndMovesOwnership)
{
    Int32 drops = 0;
    {
        StreamHandle<InputStream> handle(CountingInput{drops});
        EXPECT_TRUE(handle.Owned());

        StreamHandle<InputStream> moved(VIOLET_MOVE(handle));
        EXPECT_TRUE(moved.Owned());
        EXPECT_EQ(drops, 0);
    }

    EXPECT_EQ(drops, 1);
}

TEST(StreamHandle, OwnsUniquePointers)
{
    Int32 drops = 0;
    {
        StreamHandle<InputStream> handle(ptr::Unique<CountingInput>::New(drops));
        EXPECT_TRUE(handle.Owned());
    }

    EXPECT_EQ(drops, 1);
}

} // namespace violet::io::experimental
