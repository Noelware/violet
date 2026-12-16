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
#include <violet/IO/Experimental/StreamHandle.h>
#include <violet/IO/Experimental/ZeroCopyInputStream.h>

namespace violet::io::experimental {

/// Adds a read buffer to any [`InputStream`], and lends that buffer out as a
/// [`ZeroCopyInputStream`].
///
/// Each refill pulls up to [`BufferedInputStream::Capacity`] bytes from the source in a single
/// [`InputStream::Read`]. Later reads are served from memory until the buffer runs out. That
/// makes many small reads cheap. It also gives any `InputStream` the zero-copy interface that
/// line- and delimiter-based helpers (`ReadLine`, `ReadUntil`, `Lines`, `Split`, ...) need.
///
/// The source is held in a [`StreamHandle`]. Pass an lvalue to borrow it (the source must then
/// outlive the `BufferedInputStream`), or an rvalue or `ptr::Unique` to hand over ownership.
///
/// ## Remarks
/// - Once the source is wrapped, don't read from it directly. Bytes already sitting in the
///   buffer would be skipped over, and the source's position wouldn't match
///   [`BufferedInputStream::ByteCount`].
/// - [`BufferedInputStream::Seek`] needs a source that is also [`Seekable`]. If it isn't, `Seek`
///   fails with [`io::ErrorKind::Unsupported`].
/// - Not thread-safe.
///
/// ## Example
/// ```cpp
/// #include <violet/IO/Experimental/BufferedInputStream.h>
/// #include <violet/IO/Experimental/Input/StdinInputStream.h>
///
/// using namespace violet::io::experimental;
///
/// StdinInputStream stdin;
/// BufferedInputStream in(stdin); // borrows `stdin`
///
/// for (auto line: in.Lines()) {
///     auto text = VIOLET_TRY(line);
///     process(text);
/// }
/// ```
struct VIOLET_API NOELDOC_EXPERIMENTAL_SINCE("current") BufferedInputStream final: public InputStream,
                                                                                   public ZeroCopyInputStream,
                                                                                   public Seekable {
    /// The buffer size used when none is given: 8 KiB.
    static constexpr UInt kDefaultCapacity = 8192;

    VIOLET_IMPLICIT_MOVE(BufferedInputStream);
    VIOLET_DISALLOW_COPY(BufferedInputStream);

    /// Wraps `source` with a buffer of `capacity` bytes.
    ///
    /// The buffer is allocated on the first refill, not here.
    ///
    /// @param source The stream to read from. It is borrowed or owned depending on how the
    ///               [`StreamHandle`] was built.
    /// @param capacity The most bytes one refill asks the source for. It must not be `0`.
    VIOLET_EXPLICIT BufferedInputStream(StreamHandle<InputStream> source, UInt capacity = kDefaultCapacity)
        : n_source(VIOLET_MOVE(source))
        , n_capacity(std::max<UInt>(capacity, 1))
    {
    }

    /// Destroys the buffer, and the source too if this stream owns it. Bytes left in the buffer
    /// are discarded.
    ~BufferedInputStream() override;

    NOELDOC_SEE("violet::io::experimental::InputStream::Read(violet::Span<violet::UInt8>)")
    [[nodiscard]] auto Read(Span<UInt8> buf) -> Result<UInt> override;

    NOELDOC_SEE("violet::io::experimental::InputStream::Skip(violet::UInt64)")
    [[nodiscard]] auto Skip(UInt64 count) -> Result<UInt64> override;

    NOELDOC_SEE("violet::io::experimental::ZeroCopyInputStream::Next()")
    [[nodiscard]] auto Next() -> Result<Span<const UInt8>> override;

    NOELDOC_SEE("violet::io::experimental::ZeroCopyInputStream::ByteCount()")
    [[nodiscard]] auto ByteCount() const noexcept -> UInt64 override
    {
        return this->n_consumed;
    }

    NOELDOC_SEE("violet::io::experimental::ZeroCopyInputStream::Backup(violet::UInt)")
    void Backup(UInt count) override;

    NOELDOC_SEE("violet::io::experimental::ZeroCopyInputStream::NextOwned(violet::UInt)")
    [[nodiscard]] auto NextOwned(UInt max = static_cast<UInt>(-1)) -> Result<violet::experimental::Buf> override;

    NOELDOC_SEE("violet::io::experimental::Seekable::Seek(violet::io::experimental::SeekFrom)")
    [[nodiscard]] auto Seek(SeekFrom pos) -> violet::io::experimental::Result<violet::UInt64> override;

    /// Returns the bytes that are buffered but not read yet, without consuming them or touching
    /// the source.
    ///
    /// The span is empty when the buffer is used up. It is invalidated by any non-`const` call.
    [[nodiscard]]
    auto Buffer() const noexcept -> Span<const UInt8>;

    /// Returns the buffer size given at construction: the most bytes one refill asks the
    /// source for.
    [[nodiscard]]
    auto Capacity() const noexcept -> UInt
    {
        return this->n_capacity;
    }

    /// Returns the wrapped stream.
    ///
    /// ## Remarks
    /// Reading from it directly skips the bytes that are already buffered. See the type-level
    /// remarks.
    [[nodiscard]]
    auto Source() const noexcept -> InputStream&
    {
        return *this->n_source;
    }

private:
    auto refill() -> Result<void>;

    StreamHandle<InputStream> n_source;
    violet::experimental::Bytes n_buf; ///< the last refill; `[n_pos, Size())` is unread
    UInt n_capacity;
    UInt n_pos = 0;
    UInt n_lastNext = 0; ///< size of the last chunk from `Next()`, for `Backup` checks
    UInt64 n_consumed = 0; ///< bytes handed out through `Read`, `Next` or `Skip`
};

} // namespace violet::io::experimental
