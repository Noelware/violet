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

#include <violet/IO/Experimental/BufferedOutputStream.h>
#include <violet/IO/Experimental/Output/CompressingOutputStream.h>

#include <algorithm>
#include <cstring>

using namespace violet::experimental;

namespace violet::io::experimental {
namespace {

auto interrupted(const Error& error) noexcept -> bool
{
    return error.Kind() == ErrorKind::Interrupted;
}

auto getNextSpace(ZeroCopyOutputStream& out) -> Result<Span<UInt8>>
{
    while (true) {
        auto chunk = out.Next();
        if (chunk.Err() && interrupted(chunk.Error())) {
            continue;
        }

        return chunk;
    }
}

} // namespace

struct CompressingOutputStream::Impl final {
    StreamHandle<ZeroCopyOutputStream> Sink;
    ptr::Unique<compress::Codec> Codec;
    CompressOptions Options;

    Bytes Staging; ///< uncompressed bytes lent out by `Next()`, compressed on the next call
    UInt LastNext = 0;

    UInt64 Accepted = 0;
    UInt64 Compressed = 0;
    bool Finished = false;

    VIOLET_IMPLICIT Impl(
        StreamHandle<ZeroCopyOutputStream> sink, ptr::Unique<compress::Codec> codec, CompressOptions options)
        : Sink(VIOLET_MOVE(sink))
        , Codec(VIOLET_MOVE(codec))
        , Options(options)
    {
        this->Options.BufferSize = std::max<UInt>(this->Options.BufferSize, 1);
    }

    auto Run(Span<const UInt8> input, compress::codec::Mode mode) -> Result<void>
    {
        while (mode != compress::codec::Mode::Run || !input.empty()) {
            VIOLET_TRY(const auto space, getNextSpace(this->Sink.Get()));
            auto step = this->Codec->Step(input, space, mode);

            const auto produced
                = step.Map([](const auto& step) -> decltype(auto) { return step.Produced; }).UnwrapOrDefault();

            this->Sink->Backup(space.size() - produced);
            if (step.Err()) {
                return Err(VIOLET_MOVE(step).Error());
            }

            this->Compressed += produced;
            input = input.subspan(step->Consumed);

            if (mode != compress::codec::Mode::Run && step->Done) {
                break;
            }

            if (step->Consumed == 0 && produced == 0 && !step->Done) {
                return Err(VIOLET_IO_ERROR(InvalidData, "compressor made no progress"));
            }
        }

        return {};
    }

    auto CommitStaging() -> Result<void>
    {
        this->LastNext = 0;
        if (this->Staging.Empty()) {
            return {};
        }

        const auto bytes = this->Staging.AsSpan();
        VIOLET_TRY_VOID(
            this->Run({reinterpret_cast<const UInt8*>(bytes.data()), bytes.size()}, compress::codec::Mode::Run));

        this->Staging.Clear();
        return {};
    }

    auto RefuseIfFinished() const -> Result<void>
    {
        if (this->Finished) {
            return Err(VIOLET_IO_ERROR(InvalidInput, "write after `CompressingOutputStream::Finish()`"));
        }

        return {};
    }
};

CompressingOutputStream::CompressingOutputStream(
    StreamHandle<ZeroCopyOutputStream> sink, ptr::Unique<compress::Codec> codec, CompressOptions options)
    : n_impl(ptr::Unique<Impl>::New(VIOLET_MOVE(sink), VIOLET_MOVE(codec), options))
{
}

auto CompressingOutputStream::operator=(CompressingOutputStream&& other) noexcept -> CompressingOutputStream&
{
    if (this != &other) {
        if (this->n_impl != nullptr && !this->n_impl->Finished) {
            static_cast<void>(this->Finish());
        }

        this->n_impl = VIOLET_MOVE(other.n_impl);
    }

    return *this;
}

CompressingOutputStream::~CompressingOutputStream()
{
    if (this->n_impl == nullptr || this->n_impl->Finished) {
        return;
    }

    static_cast<void>(this->Finish());
    VIOLET_DEBUG_ASSERT(false, "`CompressingOutputStream` destroyed without `Finish()`; call it to see errors");
}

auto CompressingOutputStream::Buffered(StreamHandle<OutputStream> sink, ptr::Unique<compress::Codec> codec,
    CompressOptions opts) -> CompressingOutputStream
{
    return {BufferedOutputStream(VIOLET_MOVE(sink)), VIOLET_MOVE(codec), opts};
}

auto CompressingOutputStream::Write(Span<const UInt8> buf) -> Result<UInt>
{
    auto& impl = *this->n_impl.Get();
    VIOLET_TRY_VOID(impl.RefuseIfFinished());
    VIOLET_TRY_VOID(impl.CommitStaging());
    VIOLET_TRY_VOID(impl.Run(buf, compress::codec::Mode::Run));

    impl.Accepted += buf.size();
    return buf.size();
}

auto CompressingOutputStream::Next() -> Result<Span<UInt8>>
{
    auto& impl = *this->n_impl.Get();
    VIOLET_TRY_VOID(impl.RefuseIfFinished());
    VIOLET_TRY_VOID(impl.CommitStaging());

    impl.Staging.Reserve(impl.Options.BufferSize);
    const UInt size = std::min(impl.Staging.Spare(), impl.Options.BufferSize);
    const Span<UInt8> space(reinterpret_cast<UInt8*>(impl.Staging.SpareData()), size);

    impl.Staging.AssumeInit(violet::Unsafe("lent to the caller to fill; BackUp() trims what it didn't"), size);
    impl.LastNext = size;
    impl.Accepted += size;
    return space;
}

void CompressingOutputStream::Backup(UInt count)
{
    auto& impl = *this->n_impl;
    VIOLET_ASSERT(count <= impl.LastNext, "BackUp() past the buffer from the last Next()");
    impl.Staging.Truncate(impl.Staging.Size() - count);
    impl.Accepted -= count;
    impl.LastNext = 0;
}

auto CompressingOutputStream::Flush() -> Result<void>
{
    auto& impl = *this->n_impl.Get();
    if (!impl.Finished) {
        VIOLET_TRY_VOID(impl.CommitStaging());
        VIOLET_TRY_VOID(impl.Run({}, compress::codec::Mode::Flush));
    }

    return impl.Sink->Flush();
}

auto CompressingOutputStream::Finish() -> Result<void>
{
    auto& impl = *this->n_impl;
    if (impl.Finished) {
        return {};
    }

    VIOLET_TRY_VOID(impl.CommitStaging());
    VIOLET_TRY_VOID(impl.Run({}, compress::codec::Mode::Finish));
    impl.Finished = true;

    return impl.Sink->Flush();
}

auto CompressingOutputStream::Finished() const noexcept -> bool
{
    return this->n_impl->Finished;
}

auto CompressingOutputStream::ByteCount() const noexcept -> UInt64
{
    return this->n_impl->Accepted;
}

auto CompressingOutputStream::CompressedByteCount() const noexcept -> UInt64
{
    return this->n_impl->Compressed;
}

auto CompressingOutputStream::Codec() const noexcept -> const compress::Codec&
{
    return *this->n_impl->Codec;
}

auto CompressingOutputStream::Sink() const noexcept -> ZeroCopyOutputStream&
{
    return *this->n_impl->Sink;
}

} // namespace violet::io::experimental
