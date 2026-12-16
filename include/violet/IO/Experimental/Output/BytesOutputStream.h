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
#include <violet/IO/Experimental/ZeroCopyOutputStream.h>

namespace violet::io::experimental {

/// An output stream that collects everything written to it into an owned, growable
/// [`Bytes`] buffer.
///
/// `BytesOutputStream` implements both [`OutputStream`] and [`ZeroCopyOutputStream`].
/// [`Write`] copies into the buffer. [`Next`] grows the buffer and gives you its spare
/// capacity to fill in place. Call [`Backup`] to give back whatever part of the last
/// chunk you didn't use.
///
/// When you're done writing, look at the bytes with [`Get`], take the buffer back
/// with [`Take`], or turn it into an immutable, cheap-to-clone [`Buf`] with [`Freeze`].
///
/// ## When to use
/// * Collecting the output of another stream in memory, such as a
///   `CompressingOutputStream`, a serializer, or a test.
/// * If the destination is a file or a descriptor, write to that directly and skip the
///   buffer.
///
/// ## Remarks
/// * The buffer grows as needed, so [`Write`] and [`Next`] only fail if allocation fails.
/// * Any span returned by [`Get`] or [`Next`] may be invalidated by the next call to
///   [`Write`] or [`Next`], because growing the buffer can move it.
/// * [`Flush`] does nothing: the bytes are already in memory.
/// * The stream can be moved but not copied, because [`Bytes`] is unique.
///
/// ## Example
/// ```cpp
/// #include <violet/IO/Experimental/Output/BytesOutputStream.h>
///
/// using violet::io::experimental::BytesOutputStream;
///
/// BytesOutputStream out;
/// VIOLET_TRY_VOID(violet::io::experimental::WriteAll(out, "hello, "));
/// VIOLET_TRY_VOID(violet::io::experimental::WriteAll(out, "world!"));
///
/// violet::experimental::Buf frozen = VIOLET_MOVE(out).Freeze();
/// ```
struct VIOLET_API NOELDOC_EXPERIMENTAL_SINCE("current") BytesOutputStream final: public OutputStream,
                                                                                 public ZeroCopyOutputStream {
    /// Constructs an empty stream. Nothing is allocated until the first write.
    VIOLET_IMPLICIT BytesOutputStream() = default;

    /// Constructs a stream that writes after the existing contents of `initial`.
    ///
    /// Use this to reuse a buffer you have already allocated, or to append to
    /// bytes you have already collected. [`ByteCount`] starts at `initial`'s size.
    ///
    /// @param initial buffer to take ownership of and append to.
    VIOLET_EXPLICIT BytesOutputStream(violet::experimental::Bytes initial) noexcept
        : n_buf(VIOLET_MOVE(initial))
    {
    }

    NOELDOC_SEE("violet::io::experimental::OutputStream::Write(violet::Span<const violet::UInt8>)")
    [[nodiscard]] auto Write(Span<const UInt8> buf) -> Result<UInt> override;

    NOELDOC_SEE("violet::io::experimental::ZeroCopyOutputStream::Next()")
    [[nodiscard]] auto Next() -> Result<Span<UInt8>> override;

    NOELDOC_SEE("violet::io::experimental::ZeroCopyOutputStream::Backup(violet::UInt)")
    void Backup(UInt count) override
    {
        VIOLET_ASSERT(count <= this->n_lastNext, "BackUp() past the buffer from the last Next()");
        this->n_buf.Truncate(this->n_buf.Size() - count);
        this->n_lastNext = 0;
    }

    NOELDOC_SEE("violet::io::experimental::ZeroCopyOutputStream::ByteCount()")
    [[nodiscard]] auto ByteCount() const noexcept -> UInt64 override
    {
        return this->n_buf.Size();
    }

    /// Returns a view of every byte written so far. The stream is not changed.
    ///
    /// The span may be invalidated by the next call to [`Write`] or [`Next`].
    [[nodiscard]]
    auto Get() const noexcept -> Span<const UInt8>
    {
        const auto bytes = this->n_buf.AsSpan();
        return {reinterpret_cast<const UInt8*>(bytes.data()), bytes.size()};
    }

    /// Consumes the stream and returns the underlying buffer, which holds every byte
    /// written so far.
    [[nodiscard]]
    auto Take() && noexcept -> violet::experimental::Bytes
    {
        return VIOLET_MOVE(this->n_buf);
    }

    /// Consumes the stream and freezes the buffer into an immutable [`Buf`], which
    /// can be cloned and sliced without copying.
    [[nodiscard]]
    auto Freeze() && noexcept -> violet::experimental::Buf
    {
        return VIOLET_MOVE(this->n_buf).Freeze();
    }

private:
    violet::experimental::Bytes n_buf;
    UInt n_lastNext = 0;
};

} // namespace violet::io::experimental
