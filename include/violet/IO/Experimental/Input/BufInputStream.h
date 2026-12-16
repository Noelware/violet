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
#include <violet/IO/Experimental/Slice.h>

namespace violet::io::experimental {

/// An input stream that owns its bytes as a [`Buf`](violet::experimental::Buf).
///
/// `BufInputStream` has the same interface as [`ByteArrayInputStream`] (it uses one
/// internally), but it keeps the [`Buf`] alive itself, so there is nothing to outlive.
/// Because [`Buf`] is reference-counted, constructing the stream from an existing
/// [`Buf`] and copying the stream both share the bytes instead of copying them.
///
/// `blockSize` caps the size of each chunk returned by [`Next`]. `0` (the default) means
/// no limit.
///
/// ## When to use
/// * The stream has to own its input: it is returned from a function, stored in a
///   struct, or handed to another thread.
/// * You already have the bytes as a [`Buf`] or a [`String`] and don't want to keep the
///   original around separately.
///
/// If something else already keeps the bytes alive, use [`ByteArrayInputStream`]. It
/// does not touch a reference count.
///
/// ## Remarks
/// * Copies share the underlying bytes, but each has its own position.
/// * Seeking past the end is allowed. After that, [`Read`] returns `0` and [`Next`]
///   returns an empty span.
///
/// ## Example
/// ```cpp
/// #include <violet/IO/Experimental/Input/BufInputStream.h>
///
/// using violet::experimental::Buf;
/// using violet::io::experimental::BufInputStream;
///
/// auto OpenFixture() -> BufInputStream
/// {
///     return BufInputStream(violet::String{"GET / HTTP/1.1\r\nHost: noelware.org\r\n\r\n"});
/// }
///
/// BufInputStream in = OpenFixture();
/// VIOLET_TRY(auto requestLine, violet::io::experimental::ReadLine(in));
/// ```
struct VIOLET_API NOELDOC_EXPERIMENTAL_SINCE("current") BufInputStream final: public InputStream,
                                                                              public ZeroCopyInputStream,
                                                                              public Seekable {

    VIOLET_IMPLICIT_COPY_AND_MOVE(BufInputStream);

    /// Constructs a stream over `data`, starting at position `0`. No bytes are copied;
    /// the stream holds its own reference to `data`'s storage.
    ///
    /// @param data      bytes to read.
    /// @param blockSize largest chunk [`Next`] returns, or `0` for no limit.
    VIOLET_IMPLICIT BufInputStream(violet::experimental::Buf data, UInt blockSize = 0) noexcept
        : n_data(VIOLET_MOVE(data))
        , n_view(Slice{this->n_data}.AsSpan(), blockSize)
    {
    }

    /// Constructs a stream that takes ownership of `data`, starting at position `0`.
    ///
    /// This is shorthand for `BufInputStream(Buf::FromOwner(VIOLET_MOVE(data)), blockSize)`.
    ///
    /// @tparam T        any type that conforms to the `byte_owner` concept.
    /// @param data      data to take ownership of and read.
    /// @param blockSize largest chunk [`Next`] returns, or `0` for no limit.
    template<violet::experimental::byte_owner T>
    VIOLET_IMPLICIT BufInputStream(T data, UInt blockSize = 0) noexcept
        : BufInputStream(violet::experimental::Buf::FromOwner(VIOLET_MOVE(data)), blockSize)
    {
    }

    ~BufInputStream() override = default;

    NOELDOC_SEE("violet::io::experimental::InputStream::Read(violet::Span<const violet::UInt8>)")
    [[nodiscard]] auto Read(Span<UInt8> buf) -> Result<UInt> override
    {
        return this->n_view.Read(buf);
    }

    NOELDOC_SEE("violet::io::experimental::InputStream::Skip(violet::UInt64)")
    [[nodiscard]] auto Skip(UInt64 count) -> Result<UInt64> override
    {
        return this->n_view.Skip(count);
    }

    NOELDOC_SEE("violet::io::experimental::ZeroCopyInputStream::Next()")
    [[nodiscard]] auto Next() -> Result<Span<const UInt8>> override
    {
        return this->n_view.Next();
    }

    NOELDOC_SEE("violet::io::experimental::ZeroCopyInputStream::NextOwned(violet::UInt)")
    [[nodiscard]] auto NextOwned(UInt max = static_cast<UInt>(-1)) -> Result<violet::experimental::Buf> override
    {
        VIOLET_TRY(const auto chunk, this->n_view.Next());
        const auto take = std::min(max, chunk.size());
        if (take < chunk.size()) {
            this->n_view.Backup(chunk.size() - take);
        }

        const auto begin = static_cast<UInt>(chunk.data() - Slice{this->n_data}.Data());
        return this->n_data.Slice(begin, begin + take);
    }

    NOELDOC_SEE("violet::io::experimental::ZeroCopyInputStream::Backup(violet::UInt)")
    void Backup(UInt count) override
    {
        this->n_view.Backup(count);
    }

    NOELDOC_SEE("violet::io::experimental::ZeroCopyInputStream::ByteCount()")
    [[nodiscard]] auto ByteCount() const noexcept -> UInt64 override
    {
        return this->n_view.ByteCount();
    }

    NOELDOC_SEE("violet::io::experimental::Seekable::Seek(violet::io::experimental::SeekFrom)")
    [[nodiscard]] auto Seek(SeekFrom pos) -> Result<UInt64> override
    {
        return this->n_view.Seek(pos);
    }

    /// Returns all of the stream's bytes, from the very start, whatever the current
    /// position is.
    ///
    /// Copy the result to keep the bytes alive beyond the stream. This bumps the reference
    /// count and does not copy bytes.
    [[nodiscard]]
    auto Data() const noexcept -> const violet::experimental::Buf&
    {
        return this->n_data;
    }

private:
    violet::experimental::Buf n_data;
    ByteArrayInputStream n_view;
};

} // namespace violet::io::experimental
