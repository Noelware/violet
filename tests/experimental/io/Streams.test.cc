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
#include <violet/IO/Experimental/BufferedInputStream.h>
#include <violet/IO/Experimental/BufferedOutputStream.h>
#include <violet/IO/Experimental/IO.h>
#include <violet/IO/Experimental/Input/BufInputStream.h>
#include <violet/IO/Experimental/Input/ByteArrayInputStream.h>
#include <violet/IO/Experimental/Output/BytesOutputStream.h>
#include <violet/IO/Experimental/Output/ContainerOutputStream.h>

#include "tests/experimental/io/TestStreams.h"

using namespace violet::experimental;

namespace violet::io::experimental {

using namespace test_support;

namespace {

auto put(OutputStream& out, Str text) -> Result<void>
{
    return WriteAll(out, text);
}

} // namespace

TEST(ByteArrayInputStream, NextHonoursBlockSizeAndBackup)
{
    ByteArrayInputStream in("hello world", 4);

    auto first = in.Next();
    ASSERT_TRUE(first) << first.Error();
    EXPECT_EQ(str(*first), "hell");
    EXPECT_EQ(in.ByteCount(), 4U);

    in.Backup(2);
    EXPECT_EQ(in.ByteCount(), 2U);

    auto second = in.Next();
    ASSERT_TRUE(second) << second.Error();
    EXPECT_EQ(str(*second), "llo ");
    EXPECT_EQ(str(in.Remaining()), "world");
}

TEST(ByteArrayInputStream, ReadAndSkipStopAtTheEnd)
{
    ByteArrayInputStream in("hello world");
    Array<UInt8, 5> buf{};

    auto read = in.Read(buf);
    ASSERT_TRUE(read) << read.Error();
    EXPECT_EQ(*read, 5U);
    EXPECT_EQ(str(buf), "hello");

    auto skipped = in.Skip(100);
    ASSERT_TRUE(skipped) << skipped.Error();
    EXPECT_EQ(*skipped, 6U);

    auto atEnd = in.Read(buf);
    ASSERT_TRUE(atEnd) << atEnd.Error();
    EXPECT_EQ(*atEnd, 0U);

    auto empty = in.Next();
    ASSERT_TRUE(empty) << empty.Error();
    EXPECT_TRUE(empty->empty());
}

TEST(ByteArrayInputStream, SeekFromEveryWhence)
{
    ByteArrayInputStream in("hello world");

    auto fromEnd = in.Seek(SeekFrom::End(-5));
    ASSERT_TRUE(fromEnd) << fromEnd.Error();
    EXPECT_EQ(*fromEnd, 6U);
    EXPECT_EQ(str(in.Remaining()), "world");

    auto back = in.Seek(SeekFrom::Current(-6));
    ASSERT_TRUE(back) << back.Error();
    EXPECT_EQ(*back, 0U);

    auto negative = in.Seek(SeekFrom::Current(-1));
    ASSERT_TRUE(negative.Err());
    EXPECT_EQ(negative.Error().Kind(), ErrorKind::InvalidInput);

    auto past = in.Seek(SeekFrom::Start(100));
    ASSERT_TRUE(past) << past.Error();
    EXPECT_EQ(*past, 100U);
    EXPECT_TRUE(in.Remaining().empty());

    auto chunk = in.Next();
    ASSERT_TRUE(chunk) << chunk.Error();
    EXPECT_TRUE(chunk->empty());
}

TEST(ByteArrayInputStream, PositionAndLengthLeaveThePositionAlone)
{
    ByteArrayInputStream in("hello world");
    ASSERT_TRUE(in.Skip(3));

    auto length = in.Length();
    ASSERT_TRUE(length) << length.Error();
    EXPECT_EQ(*length, 11U);

    auto position = in.Position();
    ASSERT_TRUE(position) << position.Error();
    EXPECT_EQ(*position, 3U);
}

TEST(ByteArrayInputStream, CopiesHaveTheirOwnPositionAndResetRewinds)
{
    ByteArrayInputStream in("abcdef", 2);
    ASSERT_TRUE(in.Skip(2));

    ByteArrayInputStream copy = in;
    auto a = ReadToString(in);
    auto b = ReadToString(copy);
    ASSERT_TRUE(a) << a.Error();
    ASSERT_TRUE(b) << b.Error();
    EXPECT_EQ(*a, "cdef");
    EXPECT_EQ(*b, "cdef");

    in.Reset(bytes("xyz"));
    EXPECT_EQ(in.ByteCount(), 0U);

    auto c = ReadToString(in);
    ASSERT_TRUE(c) << c.Error();
    EXPECT_EQ(*c, "xyz");
}

TEST(ByteArrayInputStream, DefaultNextOwnedCopiesAndBacksUp)
{
    ByteArrayInputStream in("hello");

    auto owned = in.NextOwned(3);
    ASSERT_TRUE(owned) << owned.Error();
    EXPECT_EQ(owned->AsStr(), "hel");

    auto rest = in.Next();
    ASSERT_TRUE(rest) << rest.Error();
    EXPECT_EQ(str(*rest), "lo");
}

TEST(BufInputStream, OwnsItsBytes)
{
    auto make = [] { return BufInputStream(String{"owned by the stream"}); };
    auto in = make();

    auto text = ReadToString(in);
    ASSERT_TRUE(text) << text.Error();
    EXPECT_EQ(*text, "owned by the stream");
}

TEST(BufInputStream, NextOwnedSharesTheBuffer)
{
    BufInputStream in(String{"hello world"}, 4);

    auto piece = in.NextOwned(3);
    ASSERT_TRUE(piece) << piece.Error();
    EXPECT_EQ(piece->AsStr(), "hel");
    EXPECT_EQ(Slice{*piece}.Data(), Slice{in.Data()}.Data()) << "should slice, not copy";

    auto next = in.Next();
    ASSERT_TRUE(next) << next.Error();
    EXPECT_EQ(str(*next), "lo w");
}

TEST(BufInputStream, CopiesShareBytesButNotPosition)
{
    BufInputStream in(String{"abcdef"});
    ASSERT_TRUE(in.Skip(2));

    BufInputStream copy = in;
    EXPECT_EQ(Slice{copy.Data()}.Data(), Slice{in.Data()}.Data());
    ASSERT_TRUE(copy.Skip(2));

    auto a = ReadToString(in);
    auto b = ReadToString(copy);
    ASSERT_TRUE(a) << a.Error();
    ASSERT_TRUE(b) << b.Error();
    EXPECT_EQ(*a, "cdef");
    EXPECT_EQ(*b, "ef");
}

TEST(BufferedInputStream, NextHandsOutOneRefillAtATime)
{
    TrickleInput source("hello world");
    BufferedInputStream in(source, 4);

    Vec<String> chunks;
    while (true) {
        auto chunk = in.Next();
        ASSERT_TRUE(chunk) << chunk.Error();
        if (chunk->empty()) {
            break;
        }

        chunks.emplace_back(str(*chunk));
    }

    EXPECT_EQ(chunks, (Vec<String>{"hell", "o wo", "rld"}));
    EXPECT_EQ(in.ByteCount(), 11U);
    EXPECT_EQ(source.LastAsk, 4U) << "a refill asks for at most `capacity` bytes";
}

TEST(BufferedInputStream, LargeReadsBypassTheBuffer)
{
    TrickleInput source("0123456789abcdef");
    BufferedInputStream in(source, 4);
    Array<UInt8, 16> buf{};

    auto read = in.Read(buf);
    ASSERT_TRUE(read) << read.Error();
    EXPECT_EQ(*read, 16U);
    EXPECT_EQ(source.Reads, 1U);
    EXPECT_EQ(source.LastAsk, 16U);
    EXPECT_TRUE(in.Buffer().empty());
}

TEST(BufferedInputStream, BackupAndNextOwned)
{
    TrickleInput source("hello world");
    BufferedInputStream in(source, 4);

    auto chunk = in.Next();
    ASSERT_TRUE(chunk) << chunk.Error();
    EXPECT_EQ(str(*chunk), "hell");

    in.Backup(2);
    EXPECT_EQ(str(in.Buffer()), "ll");

    auto one = in.NextOwned(1);
    ASSERT_TRUE(one) << one.Error();
    EXPECT_EQ(one->AsStr(), "l");

    auto rest = in.NextOwned();
    ASSERT_TRUE(rest) << rest.Error();
    EXPECT_EQ(rest->AsStr(), "l");

    auto refilled = in.NextOwned();
    ASSERT_TRUE(refilled) << refilled.Error();
    EXPECT_EQ(refilled->AsStr(), "o wo");
    EXPECT_EQ(in.ByteCount(), 8U);
}

TEST(BufferedInputStream, SkipDrainsTheBufferThenTheSource)
{
    TrickleInput source("hello world");
    BufferedInputStream in(source, 4);
    Array<UInt8, 1> one{};
    ASSERT_TRUE(in.Read(one));

    auto skipped = in.Skip(5);
    ASSERT_TRUE(skipped) << skipped.Error();
    EXPECT_EQ(*skipped, 5U);
    EXPECT_EQ(in.ByteCount(), 6U);

    auto rest = ReadToString(in);
    ASSERT_TRUE(rest) << rest.Error();
    EXPECT_EQ(*rest, "world");
}

TEST(BufferedInputStream, SeekAccountsForBufferedBytes)
{
    BufferedInputStream in(ByteArrayInputStream("hello world"), 4);
    Array<UInt8, 2> two{};
    ASSERT_TRUE(ReadExact(in, two));
    EXPECT_EQ(str(two), "he");

    auto forward = in.Seek(SeekFrom::Current(1));
    ASSERT_TRUE(forward) << forward.Error();
    EXPECT_EQ(*forward, 3U);
    EXPECT_EQ(in.ByteCount(), 3U) << "`ByteCount()` follows the seek";

    ASSERT_TRUE(ReadExact(in, two));
    EXPECT_EQ(str(two), "lo");
    EXPECT_EQ(in.ByteCount(), 5U);

    auto fromEnd = in.Seek(SeekFrom::End(-5));
    ASSERT_TRUE(fromEnd) << fromEnd.Error();
    EXPECT_EQ(*fromEnd, 6U);
    EXPECT_EQ(in.ByteCount(), 6U);

    auto rest = ReadToString(in);
    ASSERT_TRUE(rest) << rest.Error();
    EXPECT_EQ(*rest, "world");
    EXPECT_EQ(in.ByteCount(), 11U);
}

TEST(BufferedInputStream, FailedSeekKeepsTheBuffer)
{
    BufferedInputStream in(ByteArrayInputStream("hello world"), 4);
    Array<UInt8, 1> one{};
    ASSERT_TRUE(ReadExact(in, one));

    auto negative = in.Seek(SeekFrom::Current(-100));
    ASSERT_TRUE(negative.Err());
    EXPECT_EQ(negative.Error().Kind(), ErrorKind::InvalidInput);

    EXPECT_EQ(str(in.Buffer()), "ell");
    EXPECT_EQ(in.ByteCount(), 1U);

    auto rest = ReadToString(in);
    ASSERT_TRUE(rest) << rest.Error();
    EXPECT_EQ(*rest, "ello world");
}

TEST(BufferedInputStream, SeekNeedsASeekableSource)
{
    TrickleInput source("abc");
    BufferedInputStream in(source);

    auto pos = in.Seek(SeekFrom::Start(0));
    ASSERT_TRUE(pos.Err());
    EXPECT_EQ(pos.Error().Kind(), ErrorKind::Unsupported);
}

TEST(ZeroCopyInputStream, DefaultSkipBacksUpThePartialChunk)
{
    OnlyZeroCopy in("abcdefgh", 3);

    auto skipped = in.Skip(4);
    ASSERT_TRUE(skipped) << skipped.Error();
    EXPECT_EQ(*skipped, 4U);

    auto chunk = in.Next();
    ASSERT_TRUE(chunk) << chunk.Error();
    EXPECT_EQ(str(*chunk), "efg");

    auto tail = in.Skip(100);
    ASSERT_TRUE(tail) << tail.Error();
    EXPECT_EQ(*tail, 1U);
}

TEST(BytesOutputStream, WriteNextAndFreeze)
{
    BytesOutputStream out;
    ASSERT_TRUE(put(out, "hello, "));

    auto space = out.Next();
    ASSERT_TRUE(space) << space.Error();
    ASSERT_GE(space->size(), 5U);
    ::memcpy(space->data(), "world", 5);
    out.Backup(space->size() - 5);

    EXPECT_EQ(out.ByteCount(), 12U);
    EXPECT_EQ(str(out.Get()), "hello, world");

    const Buf frozen = VIOLET_MOVE(out).Freeze();
    EXPECT_EQ(frozen.AsStr(), "hello, world");
}

TEST(BytesOutputStream, AppendsToAnInitialBuffer)
{
    Bytes initial;
    initial.Extend(std::as_bytes(bytes("abc")));

    BytesOutputStream out(VIOLET_MOVE(initial));
    EXPECT_EQ(out.ByteCount(), 3U);

    ASSERT_TRUE(put(out, "def"));
    EXPECT_EQ(str(out.Get()), "abcdef");
}

TEST(ContainerOutputStream, GetOnlyShowsWrittenBytes)
{
    StringOutputStream out;
    ASSERT_TRUE(put(out, "abc"));

    auto space = out.Next();
    ASSERT_TRUE(space) << space.Error();
    ASSERT_GE(space->size(), 2U);
    ::memcpy(space->data(), "de", 2);
    out.Backup(space->size() - 2);

    EXPECT_EQ(out.ByteCount(), 5U);
    EXPECT_EQ(str(out.Get()), "abcde");

    ASSERT_TRUE(put(out, "f"));
    EXPECT_EQ(VIOLET_MOVE(out).Take(), "abcdef");
}

TEST(ContainerOutputStream, AppendsToAnInitialContainer)
{
    StringOutputStream out(String{"abc"});
    EXPECT_EQ(out.ByteCount(), 3U);

    ASSERT_TRUE(put(out, "def"));
    EXPECT_EQ(VIOLET_MOVE(out).Take(), "abcdef");
}

TEST(ContainerOutputStream, CollectsIntoAVecOfBytes)
{
    ByteArrayInputStream in("bytes!", 2);
    VecOutputStream out;

    auto copied = Copy(in, out);
    ASSERT_TRUE(copied) << copied.Error();
    EXPECT_EQ(*copied, 6U);
    EXPECT_EQ(str(VIOLET_MOVE(out).Take()), "bytes!");
}

TEST(BufferedOutputStream, HoldsBytesUntilFullOrFlushed)
{
    ShortWriteOutput sink;
    BufferedOutputStream out(sink, 8);

    ASSERT_TRUE(put(out, "abc"));
    EXPECT_EQ(sink.Data, "");
    EXPECT_EQ(str(out.Buffer()), "abc");

    ASSERT_TRUE(put(out, "defgh"));
    EXPECT_EQ(sink.Data, "abcdefgh") << "a full buffer is written out";
    EXPECT_TRUE(out.Buffer().empty());

    ASSERT_TRUE(put(out, "i"));
    ASSERT_TRUE(out.Flush());
    EXPECT_EQ(sink.Data, "abcdefghi");
    EXPECT_EQ(sink.Flushes, 1U);
    EXPECT_EQ(out.ByteCount(), 9U);
}

TEST(BufferedOutputStream, LargeWritesBypassTheBuffer)
{
    ShortWriteOutput sink;
    BufferedOutputStream out(sink, 4);

    ASSERT_TRUE(put(out, "0123456789"));
    EXPECT_EQ(sink.Writes, 1U);
    EXPECT_EQ(sink.Data, "0123456789");
    EXPECT_TRUE(out.Buffer().empty());
}

TEST(BufferedOutputStream, ShortWritesFromTheSinkAreRetried)
{
    ShortWriteOutput sink(1);
    BufferedOutputStream out(sink, 4);

    ASSERT_TRUE(put(out, "abcdef"));
    ASSERT_TRUE(out.Flush());
    EXPECT_EQ(sink.Data, "abcdef");
}

TEST(BufferedOutputStream, LineModeFlushesCompleteLines)
{
    ShortWriteOutput sink;
    BufferedOutputStream out(sink, 64, FlushMode::Line);

    ASSERT_TRUE(put(out, "one\ntw"));
    EXPECT_EQ(sink.Data, "one\n");
    EXPECT_EQ(sink.Flushes, 1U);
    EXPECT_EQ(str(out.Buffer()), "tw");
}

TEST(BufferedOutputStream, NextAndBackup)
{
    ShortWriteOutput sink;
    BufferedOutputStream out(sink, 8);

    auto space = out.Next();
    ASSERT_TRUE(space) << space.Error();
    ASSERT_EQ(space->size(), 8U);
    ::memcpy(space->data(), "hi", 2);
    out.Backup(6);

    EXPECT_EQ(out.ByteCount(), 2U);
    EXPECT_EQ(str(out.Buffer()), "hi");
    EXPECT_EQ(sink.Data, "");
}

TEST(BufferedOutputStream, WriteVectoredGathersIntoTheBuffer)
{
    ShortWriteOutput sink;
    BufferedOutputStream out(sink, 16);
    const Array<Slice, 3> parts{Slice{"ab"}, Slice{}, Slice{"cd"}};

    auto written = out.WriteVectored(parts);
    ASSERT_TRUE(written) << written.Error();
    EXPECT_EQ(*written, 4U);
    EXPECT_EQ(str(out.Buffer()), "abcd");
    EXPECT_EQ(sink.Writes, 0U);
}

TEST(BufferedOutputStream, DestructorWritesWhatsLeft)
{
    ShortWriteOutput sink;
    {
        BufferedOutputStream out(sink, 16);
        ASSERT_TRUE(put(out, "xyz"));
    }

    EXPECT_EQ(sink.Data, "xyz");
}

TEST(BufferedOutputStream, OwnsAnRvalueSink)
{
    BufferedOutputStream out(ShortWriteOutput{}, 4);
    ASSERT_TRUE(put(out, "ab"));
    ASSERT_TRUE(out.Flush());

    EXPECT_EQ(static_cast<ShortWriteOutput&>(out.Sink()).Data, "ab");
}

TEST(OutputStream, DefaultWriteVectoredWritesTheFirstNonEmptySlice)
{
    ShortWriteOutput sink;
    const Array<Slice, 3> parts{Slice{}, Slice{"ab"}, Slice{"cd"}};

    auto written = sink.WriteVectored(parts);
    ASSERT_TRUE(written) << written.Error();
    EXPECT_EQ(*written, 2U);
    EXPECT_EQ(sink.Data, "ab");
}

} // namespace violet::io::experimental
