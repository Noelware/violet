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

#include <violet/IO/Experimental/InputStream.h>
#include <violet/IO/Experimental/Seekable.h>
#include <violet/IO/Experimental/ZeroCopyInputStream.h>

namespace violet::io::experimental {

/// An input stream that reads from a borrowed span of bytes, without copying or allocating.
///
/// `ByteArrayInputStream` does not own its data: it reads through a [`Span`] and keeps
/// track of a position in it. It implements the full [`InputStream`],
/// [`ZeroCopyInputStream`] and [`Seekable`] interfaces. [`Next`] returns views into the
/// original memory, so line and delimiter helpers like `ReadLine` and `Split` never copy
/// bytes until you ask them to.
///
/// `blockSize` caps the size of each chunk returned by [`Next`]. `0` (the default) means
/// "no limit": the first [`Next`] returns everything that is left. Set a smaller block
/// size when you want to test code paths that handle data split across chunks.
///
/// ## When to use
/// * The bytes already live somewhere that outlives the stream: a static table, a
///   memory-mapped file, a `std::vector` you hold on to, or a test fixture.
/// * If the stream needs to own the bytes, for example because it is returned from a
///   function or stored in a struct, use [`BufInputStream`].
///
/// ## Remarks
/// * The data must stay alive and unchanged for as long as the stream, and any span
///   returned by [`Next`], is used. Passing a [`Str`] that points at a temporary
///   `String` leaves the stream dangling.
/// * Seeking past the end is allowed. After that, [`Read`] returns `0` and [`Next`]
///   returns an empty span.
/// * Copying the stream copies the position, not the bytes. Both copies read the same
///   memory independently.
///
/// ## Example
/// ```cpp
/// #include <violet/IO/Experimental/Input/ByteArrayInputStream.h>
///
/// using violet::io::experimental::ByteArrayInputStream;
///
/// static constexpr violet::Str kConfig = "name = violet\nversion = 26.11\n";
///
/// ByteArrayInputStream in(kConfig);
/// while (true) {
///     VIOLET_TRY(auto line, violet::io::experimental::ReadLine(in));
///     if (line.empty()) {
///         break;
///     }
///
///     /* parse `line` */
/// }
/// ```
struct VIOLET_API NOELDOC_EXPERIMENTAL_SINCE("current") ByteArrayInputStream final: public InputStream,
                                                                                    public ZeroCopyInputStream,
                                                                                    public Seekable {
    /// Constructs a stream over `data`, starting at position `0`.
    /// @param data      bytes to read; must outlive the stream.
    /// @param blockSize largest chunk [`Next`] returns, or `0` for no limit.
    VIOLET_IMPLICIT ByteArrayInputStream(Span<const UInt8> data, UInt blockSize = 0) noexcept
        : n_data(data)
        , n_blockSize(blockSize == 0 ? data.size() : blockSize)
    {
    }

    /// Constructs a stream over the bytes of `text`, starting at position `0`.
    /// @param text      text to read; the memory it points at must outlive the stream.
    /// @param blockSize largest chunk [`Next`] returns, or `0` for no limit.
    VIOLET_IMPLICIT ByteArrayInputStream(Str text, UInt blockSize = 0) noexcept
        : ByteArrayInputStream({reinterpret_cast<const UInt8*>(text.data()), text.size()}, blockSize)
    {
    }

    NOELDOC_SEE("violet::io::experimental::InputStream::Read(violet::Span<const violet::UInt8>)")
    [[nodiscard]] auto Read(Span<UInt8> buf) -> Result<UInt> override;

    NOELDOC_SEE("violet::io::experimental::InputStream::Skip(violet::UInt64)")
    [[nodiscard]] auto Skip(UInt64 count) -> Result<UInt64> override;

    NOELDOC_SEE("violet::io::experimental::ZeroCopyInputStream::Next()")
    [[nodiscard]] auto Next() -> Result<Span<const UInt8>> override;

    NOELDOC_SEE("violet::io::experimental::ZeroCopyInputStream::Backup(violet::UInt)")
    void Backup(UInt count) override;

    NOELDOC_SEE("violet::io::experimental::ZeroCopyInputStream::ByteCount()")
    [[nodiscard]] auto ByteCount() const noexcept -> UInt64 override
    {
        return this->n_pos;
    }

    NOELDOC_SEE("violet::io::experimental::Seekable::Seek (violet::io::experimental::SeekFrom)")
    [[nodiscard]] auto Seek(SeekFrom pos) -> Result<UInt64> override;

    /// Returns the bytes that have not been consumed yet, from the current position to the
    /// end. The position does not change.
    ///
    /// Returns an empty span if the position is at or past the end.
    [[nodiscard]]
    auto Remaining() const noexcept -> Span<const UInt8>
    {
        return this->n_pos >= this->n_data.size() ? Span<const UInt8>{} : this->n_data.subspan(this->n_pos);
    }

    /// Points the stream at `data` and moves back to position `0`. The block size is kept.
    ///
    /// Any span previously returned by [`Next`] is no longer part of this stream, and
    /// [`Backup`] cannot give back bytes from before the reset.
    ///
    /// @param data new bytes to read; must outlive the stream.
    void Reset(Span<const UInt8> data) noexcept
    {
        this->n_data = data;
        this->n_pos = 0;
        this->n_lastNext = 0;
    }

private:
    Span<const UInt8> n_data;
    UInt n_blockSize;
    UInt n_pos = 0;
    UInt n_lastNext = 0;
};

} // namespace violet::io::experimental
