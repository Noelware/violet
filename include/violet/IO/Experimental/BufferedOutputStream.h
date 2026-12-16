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

#pragma once

#include <violet/IO/Experimental/OutputStream.h>
#include <violet/IO/Experimental/StreamHandle.h>
#include <violet/IO/Experimental/ZeroCopyOutputStream.h>

namespace violet::io::experimental {

/// When a [`BufferedOutputStream`] pushes its buffer down on its own.
enum struct NOELDOC_EXPERIMENTAL_SINCE("current") FlushMode : UInt8 {
    Full, ///< when the buffer is full
    Line ///< also after every `\n`, so complete lines show up immediately (terminals)
};

struct VIOLET_API NOELDOC_EXPERIMENTAL_SINCE("current") BufferedOutputStream final: public OutputStream,
                                                                                    public ZeroCopyOutputStream {
    static constexpr UInt kDefaultCapacity = 8192;

    VIOLET_DISALLOW_COPY(BufferedOutputStream);

    VIOLET_EXPLICIT BufferedOutputStream(
        StreamHandle<OutputStream> sink, UInt capacity = kDefaultCapacity, FlushMode mode = FlushMode::Full)
        : n_sink(VIOLET_MOVE(sink))
        , n_buf(std::max<UInt>(capacity, 1))
        , n_mode(mode)
    {
    }

    VIOLET_IMPLICIT BufferedOutputStream(BufferedOutputStream&& other) noexcept
        : OutputStream(VIOLET_MOVE(other))
        , ZeroCopyOutputStream(VIOLET_MOVE(other))
        , n_sink(VIOLET_MOVE(other.n_sink))
        , n_buf(VIOLET_MOVE(other.n_buf))
        , n_used(std::exchange(other.n_used, 0))
        , n_lastNext(std::exchange(other.n_lastNext, 0))
        , n_written(other.n_written)
        , n_mode(other.n_mode)
    {
    }

    auto operator=(BufferedOutputStream&&) noexcept -> BufferedOutputStream& = delete;

    ~BufferedOutputStream() override
    {
        if (this->n_written > 0) {
            static_cast<void>(this->writeBuffer());
        }
    }

    NOELDOC_SEE("violet::io::experimental::OutputStream::Write(violet::Span<const violet::UInt8>)")
    [[nodiscard]] auto Write(Span<const UInt8> buf) -> Result<UInt> override;

    NOELDOC_SEE(
        "violet::io::experimental::OutputStream::WriteVectored(violet::Span<const violet::io::experimental::Slice>)")
    [[nodiscard]] auto WriteVectored(Span<const Slice> bufs) -> Result<UInt> override;

    NOELDOC_SEE("violet::io::experimental::OutputStream::Flush()")
    [[nodiscard]] auto Flush() -> Result<void> override;

    NOELDOC_SEE("violet::io::experimental::ZeroCopyOutputStream::Next()")
    [[nodiscard]] auto Next() -> Result<Span<UInt8>> override;

    NOELDOC_SEE("violet::io::experimental::ZeroCopyOutputStream::ByteCount()")
    [[nodiscard]] auto ByteCount() const noexcept -> UInt64 override;

    NOELDOC_SEE("violet::io::experimental::OutputStream::Backup(violet::UInt)")
    void Backup(UInt count) override;

    [[nodiscard]]
    auto Buffer() const noexcept -> Span<const UInt8>
    {
        return {this->n_buf.data(), this->n_used};
    }

    [[nodiscard]]
    auto Capacity() const noexcept -> UInt
    {
        return this->n_buf.size();
    }

    [[nodiscard]]
    auto Sink() const noexcept -> OutputStream&
    {
        return *this->n_sink;
    }

private:
    auto writeBuffer() -> Result<void>;
    auto afterCommit(UInt from) -> Result<void>;

    StreamHandle<OutputStream> n_sink;
    Vec<UInt8> n_buf; ///< always `capacity` long; `n_used` bytes of it are pending
    UInt n_used = 0;
    UInt n_lastNext = 0;
    UInt64 n_written = 0; ///< bytes accepted from the caller
    FlushMode n_mode;
};

} // namespace violet::io::experimental
