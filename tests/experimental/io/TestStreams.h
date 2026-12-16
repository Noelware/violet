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

#include <violet/IO/Experimental/Input/ByteArrayInputStream.h>
#include <violet/IO/Experimental/InputStream.h>
#include <violet/IO/Experimental/OutputStream.h>
#include <violet/IO/Experimental/ZeroCopyInputStream.h>

#include <algorithm>
#include <cstring>
#include <utility>

namespace violet::io::experimental::test_support {

inline auto bytes(Str text) noexcept -> Span<const UInt8>
{
    return {reinterpret_cast<const UInt8*>(text.data()), text.size()};
}

inline auto str(Span<const UInt8> data) noexcept -> Str
{
    return {reinterpret_cast<const char*>(data.data()), data.size()};
}

/// A plain `InputStream` (not zero-copy, not seekable) that hands out at most `step` bytes
/// per `Read`. With `Interrupting`, every odd call fails with `Interrupted`.
struct TrickleInput final: public InputStream {
    UInt Reads = 0;
    UInt LastAsk = 0;
    bool Interrupting = false;

    VIOLET_EXPLICIT TrickleInput(Str data, UInt step = static_cast<UInt>(-1)) noexcept
        : n_data(data)
        , n_step(step)
    {
    }

    [[nodiscard]]
    auto Read(Span<UInt8> buf) -> Result<UInt> override
    {
        this->Reads++;
        this->LastAsk = buf.size();
        if (this->Interrupting && (this->Reads % 2) == 1) {
            return Err(VIOLET_IO_ERROR(Interrupted, "try again"));
        }

        const auto take = std::min<UInt>({buf.size(), this->n_step, this->n_data.size()});
        if (take > 0) {
            ::memcpy(buf.data(), this->n_data.data(), take);
        }

        this->n_data = this->n_data.substr(take);
        return take;
    }

private:
    Str n_data;
    UInt n_step;
};

/// A plain `OutputStream` that accepts at most `Max` bytes per `Write`.
struct ShortWriteOutput final: public OutputStream {
    UInt Max;
    String Data;
    UInt Writes = 0;
    UInt Flushes = 0;

    VIOLET_EXPLICIT ShortWriteOutput(UInt max = static_cast<UInt>(-1)) noexcept
        : Max(max)
    {
    }

    [[nodiscard]]
    auto Write(Span<const UInt8> buf) -> Result<UInt> override
    {
        this->Writes++;

        const auto take = std::min<UInt>(buf.size(), this->Max);
        this->Data.append(reinterpret_cast<const char*>(buf.data()), take);

        return take;
    }

    [[nodiscard]]
    auto Flush() -> Result<void> override
    {
        this->Flushes++;
        return {};
    }
};

/// A `ZeroCopyInputStream` that only implements the pure virtuals, so the base class's
/// `Skip` and `NextOwned` run. With `failAtEnd`, `Next()` fails instead of returning empty.
struct OnlyZeroCopy final: public ZeroCopyInputStream {
    VIOLET_EXPLICIT OnlyZeroCopy(Str data, UInt blockSize = 0, bool failAtEnd = false) noexcept
        : n_inner(data, blockSize)
        , n_failAtEnd(failAtEnd)
    {
    }

    [[nodiscard]] auto Next() -> Result<Span<const UInt8>> override
    {
        if (this->n_failAtEnd && this->n_inner.Remaining().empty()) {
            return Err(VIOLET_IO_ERROR(UnexpectedEof, "source failed"));
        }

        return this->n_inner.Next();
    }

    void Backup(UInt count) override
    {
        this->n_inner.Backup(count);
    }

    [[nodiscard]] auto ByteCount() const noexcept -> UInt64 override
    {
        return this->n_inner.ByteCount();
    }

private:
    ByteArrayInputStream n_inner;
    bool n_failAtEnd;
};

/// An empty `InputStream` that bumps a counter when destroyed, for ownership checks.
struct CountingInput final: public InputStream {
    VIOLET_DISALLOW_COPY(CountingInput);

    VIOLET_EXPLICIT CountingInput(Int32& drops) noexcept
        : n_drops(&drops)
    {
    }

    VIOLET_IMPLICIT CountingInput(CountingInput&& other) noexcept
        : InputStream(VIOLET_MOVE(other))
        , n_drops(std::exchange(other.n_drops, nullptr))
    {
    }

    auto operator=(CountingInput&&) noexcept -> CountingInput& = delete;

    ~CountingInput() override
    {
        if (this->n_drops != nullptr) {
            ++*this->n_drops;
        }
    }

    [[nodiscard]]
    auto Read(Span<UInt8>) -> Result<UInt> override
    {
        return 0;
    }

private:
    Int32* n_drops;
};

} // namespace violet::io::experimental::test_support
