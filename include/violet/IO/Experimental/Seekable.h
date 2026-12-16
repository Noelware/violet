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

#include <violet/IO/Experimental/Error.h>

namespace violet::io::experimental {

/// Where a [`SeekableStream::Seek`] is measured from.
struct VIOLET_API NOELDOC_EXPERIMENTAL_SINCE("current") SeekFrom final {
    enum struct Whence : violet::UInt8 {
        Start, ///< from the beginning; the offset is never negative
        Current, ///< from the current position
        End ///< from the end of the stream
    };

    Whence From = Whence::Start;
    violet::Int64 Offset = 0;

    [[nodiscard]]
    static constexpr auto Start(violet::UInt64 offset) noexcept -> SeekFrom
    {
        return {
            .From = Whence::Start,
            .Offset = static_cast<violet::Int64>(offset),
        };
    }

    [[nodiscard]]
    static constexpr auto Current(violet::Int64 offset) noexcept -> SeekFrom
    {
        return {
            .From = Whence::Current,
            .Offset = offset,
        };
    }

    [[nodiscard]]
    static constexpr auto End(violet::Int64 offset) noexcept -> SeekFrom
    {
        return {
            .From = Whence::End,
            .Offset = offset,
        };
    }
};

/// A stream with a movable position. Mixed into input and output streams that support it.
struct VIOLET_API NOELDOC_EXPERIMENTAL_SINCE("current") Seekable {
    virtual ~Seekable() = default;

    /// Moves the position and returns the new position from the start. Seeking before the start fails
    /// with [`io::ErrorKind::InvalidInput`]; seeking past the end is allowed.
    [[nodiscard]]
    virtual auto Seek(SeekFrom pos) -> violet::io::experimental::Result<violet::UInt64> = 0;

    /// The current position.
    [[nodiscard]]
    auto Position() -> violet::io::experimental::Result<violet::UInt64>
    {
        return this->Seek(SeekFrom::Current(0));
    }

    /// The length of the stream. The position is left where it was.
    [[nodiscard]]
    auto Length() -> violet::io::experimental::Result<violet::UInt64>
    {
        VIOLET_TRY(const auto here, this->Seek(SeekFrom::Current(0)));
        VIOLET_TRY(const auto end, this->Seek(SeekFrom::End(0)));
        if (end != here) {
            VIOLET_TRY_VOID(this->Seek(SeekFrom::Start(here)));
        }

        return end;
    }

protected:
    VIOLET_IMPLICIT_COPY_AND_MOVE(Seekable);
    VIOLET_IMPLICIT Seekable() = default;
};

} // namespace violet::io::experimental
