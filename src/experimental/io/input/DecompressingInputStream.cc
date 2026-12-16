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

#include <violet/IO/Experimental/BufferedInputStream.h>
#include <violet/IO/Experimental/Input/DecompressingInputStream.h>

#include <algorithm>
#include <cstring>

using namespace violet::experimental;

namespace violet::io::experimental {
namespace {

auto interrupted(const Error& error) noexcept -> bool
{
    return error.Kind() == ErrorKind::Interrupted;
}

auto getNextChunk(ZeroCopyInputStream& in) -> Result<Span<const UInt8>>
{
    while (true) {
        auto chunk = in.Next();
        if (chunk.Err() && interrupted(chunk.Error())) {
            continue;
        }

        return chunk;
    }
}

} // namespace

struct DecompressingInputStream::Impl final {
    StreamHandle<ZeroCopyInputStream> Source;
    ptr::Unique<compress::Codec> Codec;
    DecompressOptions Options;

    Bytes Out;
    UInt Position = 0;
    UInt LastNext = 0;

    UInt64 HandedOut = 0; ///< decompressed bytes given to the caller
    UInt64 Decoded = 0; ///< decompressed bytes produced so far (for MaxOutput)
    UInt64 Compressed = 0; ///< compressed bytes consumed from the source

    bool InFrame = false; ///< the codec has seen part of a frame it hasn't finished
    bool FrameDone = false; ///< the last frame ended; the next input starts a new one
    bool Eof = false;

    VIOLET_IMPLICIT Impl(
        StreamHandle<ZeroCopyInputStream> src, ptr::Unique<compress::Codec> codec, DecompressOptions options)
        : Source(VIOLET_MOVE(src))
        , Codec(VIOLET_MOVE(codec))
        , Options(options)
    {
    }

    [[nodiscard]]
    auto Buffered() const noexcept -> Span<const UInt8>
    {
        const auto all = this->Out.AsSpan();
        return {reinterpret_cast<const UInt8*>(all.data()) + this->Position, all.size() - this->Position};
    }

    auto Fill() -> Result<void>
    {
        this->Out.Clear();
        this->Position = 0;
        this->Out.Reserve(this->Options.BufferSize);

        UInt produced = 0;
        const Span<UInt8> dst(
            reinterpret_cast<UInt8*>(this->Out.SpareData()), std::min(this->Out.Spare(), this->Options.BufferSize));

        while (produced == 0 && !this->Eof) {
            VIOLET_TRY(const auto chunk, getNextChunk(this->Source.Get()));
            const auto room = dst.subspan(produced);

            if (chunk.empty()) {
                if (!this->InFrame) {
                    this->Eof = true;
                    break;
                }

                VIOLET_TRY(const auto step, this->Codec->Step({}, room, compress::codec::Mode::Run));
                produced += step.Produced;
                if (step.Done) {
                    this->InFrame = false;
                    this->FrameDone = true;
                } else if (step.Produced == 0) {
                    return Err(VIOLET_IO_ERROR(UnexpectedEof, "compressed stream ended in the middle of a frame"));
                }

                continue;
            }

            if (this->FrameDone) {
                if (!this->Options.Concatenated) {
                    this->Source->Backup(chunk.size());
                    this->Eof = true;
                    break;
                }

                this->Codec->Reset();
                this->FrameDone = false;
            }

            VIOLET_TRY(const auto step, this->Codec->Step(chunk, room, compress::codec::Mode::Run));
            if (step.Consumed < chunk.size()) {
                this->Source->Backup(chunk.size() - step.Consumed);
            }

            this->Compressed += step.Consumed;
            produced += step.Produced;

            this->InFrame = !step.Done;
            this->FrameDone = step.Done;
            if (step.Consumed == 0 && step.Produced == 0 && !step.Done) {
                return Err(VIOLET_IO_ERROR(InvalidData, "decompressor made no progress"));
            }
        }

        this->Out.AssumeInit(Unsafe{"codec wrote `produced` bytes into spare capacity"}, produced);
        this->Decoded += produced;
        if (this->Decoded > this->Options.MaxOutput) {
            return Err(VIOLET_IO_ERROR(FileTooLarge, "decompressed data is larger than the allowed maximum"));
        }

        return {};
    }

    auto Ensure() -> Result<void>
    {
        while (this->Position == this->Out.Size() && !this->Eof) {
            VIOLET_TRY_VOID(this->Fill());
        }

        return {};
    }
};

DecompressingInputStream::DecompressingInputStream(
    StreamHandle<ZeroCopyInputStream> src, ptr::Unique<compress::Codec> codec, DecompressOptions options)
    : n_impl(ptr::Unique<Impl>::New(VIOLET_MOVE(src), VIOLET_MOVE(codec), options))
{
}

auto DecompressingInputStream::operator=(DecompressingInputStream&&) noexcept -> DecompressingInputStream& = default;
DecompressingInputStream::~DecompressingInputStream() = default;

auto DecompressingInputStream::Buffered(StreamHandle<InputStream> src, ptr::Unique<compress::Codec> codec,
    DecompressOptions options) -> DecompressingInputStream
{
    return {BufferedInputStream(VIOLET_MOVE(src)), VIOLET_MOVE(codec), options};
}

auto DecompressingInputStream::Read(Span<UInt8> buf) -> Result<UInt>
{
    this->n_impl->LastNext = 0;
    if (buf.empty()) {
        return 0;
    }

    VIOLET_TRY_VOID(this->n_impl->Ensure());
    const auto available = this->n_impl->Buffered();
    const UInt bytes = std::min(buf.size(), available.size());
    if (bytes > 0) {
        ::memcpy(buf.data(), available.data(), bytes);
    }

    this->n_impl->Position += bytes;
    this->n_impl->HandedOut += bytes;

    return bytes;
}

auto DecompressingInputStream::Next() -> Result<Span<const UInt8>>
{
    VIOLET_TRY_VOID(this->n_impl->Ensure());
    const auto chunk = this->n_impl->Buffered();

    this->n_impl->Position = this->n_impl->Out.Size();
    this->n_impl->LastNext = chunk.size();
    this->n_impl->HandedOut += chunk.size();
    return chunk;
}

void DecompressingInputStream::Backup(UInt count)
{
    VIOLET_ASSERT(count <= this->n_impl->LastNext, "BackUp() past the chunk from the last Next()");
    this->n_impl->Position -= count;
    this->n_impl->HandedOut -= count;
    this->n_impl->LastNext = 0;
}

auto DecompressingInputStream::NextOwned(UInt max) -> Result<Buf>
{
    auto& impl = *this->n_impl;
    impl.LastNext = 0;
    VIOLET_TRY_VOID(impl.Ensure());

    const UInt take = std::min(max, impl.Out.Size() - impl.Position);
    if (take == 0) {
        return Buf{};
    }

    impl.Out.Advance(impl.Position);
    impl.Position = 0;
    impl.HandedOut += take;
    return impl.Out.SplitTo(take).Freeze();
}

auto DecompressingInputStream::Skip(UInt64 count) -> Result<UInt64>
{
    this->n_impl->LastNext = 0;
    return ZeroCopyInputStream::Skip(count);
}

auto DecompressingInputStream::ByteCount() const noexcept -> UInt64
{
    return this->n_impl->HandedOut;
}

auto DecompressingInputStream::CompressedByteCount() const noexcept -> UInt64
{
    return this->n_impl->Compressed;
}

auto DecompressingInputStream::Codec() const noexcept -> const compress::Codec&
{
    return *this->n_impl->Codec;
}

auto DecompressingInputStream::Source() const noexcept -> ZeroCopyInputStream&
{
    return *this->n_impl->Source;
}

} // namespace violet::io::experimental
