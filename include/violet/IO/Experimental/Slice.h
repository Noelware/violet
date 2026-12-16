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

#include <violet/Experimental/Buf.h>

namespace violet::io::experimental {

/// One buffer of a vectored write: a pointer and a length, nothing owned.
///
/// It converts from every byte container Violet has, so callers don't juggle `UInt8`, `std::byte` and
/// `char`:
///
/// ```cpp
/// Buf header = encodeHeader();
/// Array<Slice, 3> slices{ header, body.AsSpan(), "\r\n" };
/// VIOLET_TRY(WriteAllVectored(out, slices));
/// ```
///
/// A slice borrows. Whatever it was made from (a [`Buf`], a `String`, an array) must outlive the write.
/// Slices are trivially copyable and cheap to pass by value.
struct VIOLET_API NOELDOC_EXPERIMENTAL_SINCE("current") Slice final {
    /// Constructs an empty slice, which points to nothing.
    constexpr VIOLET_IMPLICIT Slice() noexcept = default;

    /// Constructs a slice over `bytes`.
    constexpr VIOLET_IMPLICIT Slice(Span<const UInt8> bytes) noexcept
        : n_data(bytes.data())
        , n_size(bytes.size())
    {
    }

    /// Constructs a slice over `bytes`, viewed as `UInt8`s.
    VIOLET_IMPLICIT Slice(Span<const std::byte> bytes) noexcept
        : n_data(reinterpret_cast<const UInt8*>(bytes.data()))
        , n_size(bytes.size())
    {
    }

    /// Constructs a slice over the bytes of `text`.
    VIOLET_IMPLICIT Slice(Str text) noexcept
        : n_data(reinterpret_cast<const UInt8*>(text.data()))
        , n_size(text.size())
    {
    }

    /// Constructs a slice over the bytes of `text`, without its NUL terminator. The slice is
    /// invalidated by anything that reallocates `text`, not only by destroying it.
    VIOLET_IMPLICIT Slice(const String& text) noexcept
        : Slice(Str{text})
    {
    }

    /// Constructs a slice over a string literal, without its NUL terminator.
    ///
    /// This assumes that `text` ends with exactly one NUL, like a literal does. For a `char`
    /// array used as a buffer, construct a [`Str`] with the length that's in use instead.
    template<UInt N>
    VIOLET_IMPLICIT Slice(const char (&text)[N]) noexcept
        : Slice(Str{text, N - 1})
    {
    }

    /// Constructs a slice over the bytes of `buf`.
    VIOLET_IMPLICIT Slice(const violet::experimental::Buf& buf) noexcept
        : Slice(buf.AsSpan())
    {
    }

    /// Constructs a slice over the bytes of `bytes`.
    VIOLET_IMPLICIT Slice(const violet::experimental::Bytes& bytes) noexcept
        : Slice(bytes.AsSpan())
    {
    }

    /// Returns a pointer to the first byte of this slice, or null if it was default-constructed.
    [[nodiscard]]
    constexpr auto Data() const noexcept -> const UInt8*
    {
        return this->n_data;
    }

    /// Returns how many bytes this slice covers.
    [[nodiscard]]
    constexpr auto Size() const noexcept -> UInt
    {
        return this->n_size;
    }

    /// Returns `true` if this slice covers no bytes.
    [[nodiscard]]
    constexpr auto Empty() const noexcept -> bool
    {
        return this->n_size == 0;
    }

    /// Drops the first `count` bytes from the front of this slice, i.e. after a partial write
    /// consumed them. `count` must not be larger than [`Size`]; this is only checked in debug
    /// builds.
    ///
    /// ## Example
    /// ```cpp
    /// Slice slice = "hello, world";
    /// slice.Advance(7);
    /// // `slice` is now "world"
    /// ```
    constexpr void Advance(UInt count) noexcept
    {
        VIOLET_DEBUG_ASSERT(count <= this->n_size, "`IoSlice::Advance`: count exceeds size");
        this->n_data += count;
        this->n_size -= count;
    }

    /// Returns the bytes this slice covers, as a span.
    [[nodiscard]]
    constexpr auto AsSpan() const noexcept -> Span<const UInt8>
    {
        return {this->n_data, this->n_size};
    }

    /// Converts to the bytes this slice covers, so a slice can be passed wherever a span of
    /// `UInt8`s is expected.
    constexpr VIOLET_IMPLICIT operator Span<const UInt8>() const noexcept
    {
        return this->AsSpan();
    }

private:
    const UInt8* n_data = nullptr;
    UInt n_size = 0;
};

} // namespace violet::io::experimental
