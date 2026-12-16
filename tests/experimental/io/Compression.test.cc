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
#include <violet/IO/Experimental/Compression.h>
#include <violet/IO/Experimental/IO.h>
#include <violet/IO/Experimental/Input/ByteArrayInputStream.h>
#include <violet/IO/Experimental/Input/DecompressingInputStream.h>
#include <violet/IO/Experimental/Output/BytesOutputStream.h>
#include <violet/IO/Experimental/Output/CompressingOutputStream.h>
#include <violet/IO/Experimental/Output/ContainerOutputStream.h>
#include <violet/IO/Experimental/Slice.h>

#include <format>
#include <functional>

using namespace violet::experimental;

namespace violet::io::experimental::compress {
namespace {

auto bytes(Str text) -> Span<const UInt8>
{
    return {reinterpret_cast<const UInt8*>(text.data()), text.size()};
}

auto bytes(const Buf& buf) -> Span<const UInt8>
{
    return Slice{buf}.AsSpan();
}

auto sample() -> String
{
    String out;
    UInt32 x = 12345;
    for (Int32 i = 0; out.size() < (1 << 20); i++) {
        x = (x * 1103515245U) + 12345U;

        String samp((x >> 16) % 40, static_cast<char>('a' + ((x >> 8) % 26)));
        out.append(std::format("line #{}: {}", i, samp));
    }

    return out;
}

/// An `InputStream` that is deliberately *not* a `ZeroCopyInputStream`.
struct PlainInputStream final: public InputStream {
    VIOLET_IMPLICIT PlainInputStream(Span<const UInt8> data) noexcept
        : n_inner(data)
    {
    }

    [[nodiscard]] auto Read(Span<UInt8> buf) -> Result<UInt> override
    {
        return this->n_inner.Read(buf);
    }

private:
    ByteArrayInputStream n_inner;
};

struct CodecPair final {
    CStr Name;
    std::function<ptr::Unique<Codec>()> Encoder;
    std::function<ptr::Unique<Codec>()> Decoder;
};

auto codecs() -> Vec<CodecPair>
{
    Vec<CodecPair> out;

#if VIOLET_FEATURE(IO_COMPRESSION_ZSTD)
    out.push_back({
        .Name = "zstd",
        .Encoder = [] { return NewZstdEncoder(); },
        .Decoder = [] { return NewZstdDecoder(); },
    });
#endif

#if VIOLET_FEATURE(IO_COMPRESSION_ZLIB)
    out.push_back({
        .Name = "gzip",
        .Encoder = [] { return NewGzipEncoder(); },
        .Decoder = [] { return NewGzipDecoder(); },
    });

    out.push_back({
        .Name = "zlib",
        .Encoder = [] { return NewDeflateEncoder({.Format = DeflateFormat::Zlib}); },
        .Decoder = [] { return NewDeflateDecoder(DeflateFormat::Auto); },
    });

    out.push_back({
        .Name = "deflate:raw",
        .Encoder = [] { return NewDeflateEncoder({.Format = DeflateFormat::Raw}); },
        .Decoder = [] { return NewDeflateDecoder(DeflateFormat::Raw); },
    });
#endif

#if VIOLET_FEATURE(IO_COMPRESSION_BROTLI)
    out.push_back({
        .Name = "brotli",
        .Encoder = [] { return NewBrotliEncoder(); },
        .Decoder = [] { return NewBrotliDecoder(); },
    });
#endif

    return out;
}

auto isRawDeflate(const CodecPair& codec) -> bool
{
    return Str(codec.Name) == "deflate:raw";
}

auto compress(const CodecPair& codec, Str data) -> Buf
{
    BytesOutputStream sink;
    {
        CompressingOutputStream out(sink, codec.Encoder());
        const Str half1 = data.substr(0, data.size() / 2);
        const Str half2 = data.substr(data.size() / 2);
        EXPECT_TRUE(WriteAll(static_cast<OutputStream&>(out), half1));

        Span<const UInt8> rest = bytes(half2);
        while (!rest.empty()) {
            auto space = out.Next();
            EXPECT_TRUE(space) << space.Error();
            if (!space) {
                break;
            }

            const auto size = std::min(space->size(), rest.size());
            ::memcpy(space->data(), rest.data(), size);

            out.Backup(space->size() - size);
            rest = rest.subspan(size);
        }

        EXPECT_TRUE(out.Finish());
        EXPECT_EQ(out.ByteCount(), data.size());
        EXPECT_EQ(out.CompressedByteCount(), sink.ByteCount());
    }

    return VIOLET_MOVE(sink).Freeze();
}

auto decompress(const CodecPair& codec, Span<const UInt8> data, UInt chunk, DecompressOptions options = {})
    -> Result<String>
{
    ByteArrayInputStream source(data, chunk);
    DecompressingInputStream in(source, codec.Decoder(), options);

    return ReadToString(in);
}

} // namespace

TEST(Compression, RoundTripEveryCodecThroughTinyChunks)
{
    const String data = sample();
    for (const auto& codec: codecs()) {
        SCOPED_TRACE(codec.Name);
        const Buf compressed = compress(codec, data);
        EXPECT_LT(compressed.Size(), data.size() / 2) << "should actually compress";

        auto out = decompress(codec, bytes(compressed), 7); // frames straddle 7-byte chunks
        ASSERT_TRUE(out) << out.Error();
        EXPECT_EQ(*out, data);
    }
}

TEST(Compression, SmallAndEmptyInput)
{
    for (const auto& codec: codecs()) {
        SCOPED_TRACE(codec.Name);
        const Buf packed = compress(codec, "hello, compression");
        auto out = decompress(codec, bytes(packed), 0);
        ASSERT_TRUE(out) << out.Error();
        EXPECT_EQ(*out, "hello, compression");

        const Buf empty = compress(codec, "");
        EXPECT_GT(empty.Size(), 0U) << "even empty input has a header/trailer";

        auto none = decompress(codec, bytes(empty), 0);
        ASSERT_TRUE(none) << none.Error();
        EXPECT_EQ(*none, "");
    }
}

TEST(Compression, TruncatedInputIsUnexpectedEof)
{
    const String data = sample().substr(0, 50'000);
    for (const auto& codec: codecs()) {
        SCOPED_TRACE(codec.Name);
        const Buf compressed = compress(codec, data);
        auto out = decompress(codec, bytes(compressed).first(compressed.Size() - 5), 64);
        ASSERT_TRUE(out.Err()) << "a cut-off stream must not look like a normal end";
        EXPECT_EQ(out.Error().Kind(), ErrorKind::UnexpectedEof);
    }
}

TEST(Compression, CorruptInputIsInvalidData)
{
    for (const auto& codec: codecs()) {
        if (isRawDeflate(codec)) {
            continue; // raw deflate has no header or checksum to catch this
        }

        SCOPED_TRACE(codec.Name);
        const Buf compressed = compress(codec, sample().substr(0, 10'000));
        const auto view = bytes(compressed);
        Vec<UInt8> broken(view.begin(), view.end());
        for (UInt i = 0; i < 4; ++i) {
            broken[i] ^= 0xFF; // trash the header
        }

        auto out = decompress(codec, broken, 64);
        ASSERT_TRUE(out.Err());
        EXPECT_EQ(out.Error().Kind(), ErrorKind::InvalidData);
    }
}

TEST(Compression, ConcatenatedFrames)
{
    for (const auto& codec: codecs()) {
        if (isRawDeflate(codec)) {
            continue; // raw deflate has no frame boundary to restart at
        }

        SCOPED_TRACE(codec.Name);
        const Buf first = compress(codec, "first|");
        const Buf second = compress(codec, "second");
        Vec<UInt8> both(bytes(first).begin(), bytes(first).end());
        both.insert(both.end(), bytes(second).begin(), bytes(second).end());

        auto all = decompress(codec, both, 5);
        ASSERT_TRUE(all) << all.Error();
        EXPECT_EQ(*all, "first|second");

        // With Concatenated off, decoding stops after the first frame and leaves the rest unread.
        ByteArrayInputStream source(Span<const UInt8>(both), 5);
        DecompressingInputStream in(source, codec.Decoder(), DecompressOptions{.Concatenated = false});
        auto one = ReadToString(in);
        ASSERT_TRUE(one) << one.Error();
        EXPECT_EQ(*one, "first|");
        EXPECT_EQ(source.ByteCount(), first.Size()) << "nothing past the first frame was consumed";
    }
}

TEST(Compression, MaxOutputStopsDecompressionBombs)
{
    const String zeros(4 << 20, '\0'); // 4 MiB of zeros compresses to almost nothing
    for (const auto& codec: codecs()) {
        SCOPED_TRACE(codec.Name);
        const Buf bomb = compress(codec, zeros);
        EXPECT_LT(bomb.Size(), 64U * 1024);

        auto out = decompress(codec, bytes(bomb), 4096, DecompressOptions{.MaxOutput = 1 << 20});
        ASSERT_TRUE(out.Err());
        EXPECT_EQ(out.Error().Kind(), ErrorKind::FileTooLarge);
    }
}

TEST(Compression, FlushMakesEverythingSoFarDecodable)
{
    for (const auto& codec: codecs()) {
        SCOPED_TRACE(codec.Name);
        BytesOutputStream sink;
        CompressingOutputStream out(sink, codec.Encoder());
        ASSERT_TRUE(WriteAll(static_cast<OutputStream&>(out), "hello, "));
        ASSERT_TRUE(out.Flush());

        // The stream isn't finished, but everything written so far decodes; then the input runs out.
        {
            ByteArrayInputStream partial(sink.Get(), 3);
            DecompressingInputStream in(partial, codec.Decoder());
            Array<UInt8, 64> buf{};
            auto got = ReadExact(in, Span<UInt8>(buf).first(7));
            ASSERT_TRUE(got) << got.Error();
            EXPECT_EQ(Str(reinterpret_cast<const char*>(buf.data()), 7), "hello, ");

            auto rest = in.Read(buf);
            ASSERT_TRUE(rest.Err());
            EXPECT_EQ(rest.Error().Kind(), ErrorKind::UnexpectedEof);
        }

        ASSERT_TRUE(WriteAll(static_cast<OutputStream&>(out), "world"));
        ASSERT_TRUE(out.Finish());

        auto whole = decompress(codec, sink.Get(), 0);
        ASSERT_TRUE(whole) << whole.Error();
        EXPECT_EQ(*whole, "hello, world");
    }
}

TEST(Compression, FinishIsFinal)
{
    for (const auto& codec: codecs()) {
        SCOPED_TRACE(codec.Name);
        BytesOutputStream sink;
        CompressingOutputStream out(sink, codec.Encoder());
        ASSERT_TRUE(WriteAll(static_cast<OutputStream&>(out), "x"));
        ASSERT_TRUE(out.Finish());
        EXPECT_TRUE(out.Finished());
        EXPECT_TRUE(out.Finish()) << "finishing twice is harmless";
        EXPECT_EQ(WriteAll(static_cast<OutputStream&>(out), "y").Error().Kind(), ErrorKind::InvalidInput);
        EXPECT_EQ(out.Next().Error().Kind(), ErrorKind::InvalidInput);
    }
}

TEST(Compression, DecompressedStreamsWorkWithLines)
{
    for (const auto& codec: codecs()) {
        SCOPED_TRACE(codec.Name);
        const Buf packed = compress(codec, "alpha\nbeta\r\ngamma");
        ByteArrayInputStream source(bytes(packed), 2);

        DecompressingInputStream in(source, codec.Decoder());
        Vec<String> lines;
        for (auto line: Lines(in)) {
            ASSERT_TRUE(line) << line.Error();
            lines.emplace_back(line->AsStr());
        }

        EXPECT_EQ(lines, (Vec<String>{"alpha", "beta", "gamma"}));
        EXPECT_EQ(in.CompressedByteCount(), packed.Size());
        EXPECT_EQ(in.ByteCount(), 17U);
    }
}

TEST(Compression, BufferedFactoriesWrapPlainStreams)
{
    for (const auto& codec: codecs()) {
        SCOPED_TRACE(codec.Name);
        StringOutputStream plainSink;
        {
            auto out = CompressingOutputStream::Buffered(plainSink, codec.Encoder());
            ASSERT_TRUE(WriteAll(static_cast<OutputStream&>(out), "through plain streams"));
            ASSERT_TRUE(out.Finish());
        }

        PlainInputStream plainSource(plainSink.Get()); // not zero-copy
        auto in = DecompressingInputStream::Buffered(plainSource, codec.Decoder());
        auto out = ReadToString(in);
        ASSERT_TRUE(out) << out.Error();
        EXPECT_EQ(*out, "through plain streams");
    }
}

#ifndef NDEBUG
TEST(CompressionDeathTest, DestroyingWithoutFinishAsserts)
{
    GTEST_FLAG_SET(death_test_style, "threadsafe");
    for (const auto& codec: codecs()) {
        SCOPED_TRACE(codec.Name);
        EXPECT_DEATH(
            {
                BytesOutputStream sink;
                CompressingOutputStream out(sink, codec.Encoder());
                (void)WriteAll(static_cast<OutputStream&>(out), "forgot to finish");
            },
            "destroyed without");
    }
}
#endif

} // namespace violet::io::experimental::compress
