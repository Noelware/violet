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
#include <violet/IO/Experimental/Slice.h>

namespace violet::io::experimental {

/// A sink of bytes that are written in order: a file, a socket, a pipe, or another stream that
/// encodes or buffers into one of those.
///
/// An implementation only has to provide [`OutputStream::Write`]; [`OutputStream::WriteVectored`]
/// and [`OutputStream::Flush`] have defaults that are correct for every stream, which a stream
/// overrides when it can do better.
///
/// ## Writing
/// [`OutputStream::Write`] is the only primitive, and it's deliberately weak: one call may accept
/// fewer bytes than it was given. Unless one write is all you want, use the helpers that loop for
/// you:
///
/// - `WriteAll` to write a whole buffer or string, failing if the stream stops accepting bytes;
/// - `WriteAllVectored` to write every [`Slice`] in order;
/// - `Copy` to move everything from an [`InputStream`] into this stream.
///
/// ```cpp
/// auto data = Span<const UInt8>{buf};
/// while (!data.empty()) {
///     auto written = VIOLET_TRY(out.Write(data));
///     data = data.subspan(written);
/// }
///
/// VIOLET_TRY(out.Flush());
/// ```
///
/// ## Related interfaces
/// - [`ZeroCopyOutputStream`] lends out the stream's own buffers to write into instead of
///   copying from yours.
/// - [`InputStream`] is the reading counterpart.
///
/// ## Implementing
/// - A stream that may block (i.e. a socket) blocks in [`OutputStream::Write`] until it accepts at
///   least one byte, and never returns `0` for a non-empty buffer just because it isn't ready.
/// - After `Write` fails, the stream doesn't guarantee how many bytes it accepted; callers usually
///   treat an error as fatal for the stream.
/// - A stream that buffers must make buffered bytes reach their destination in
///   [`OutputStream::Flush`]. Whether the destructor flushes is up to the stream, and it can't
///   report an error if it does, so call `Flush` yourself.
/// - A stream isn't thread-safe unless it says it is.
struct VIOLET_API NOELDOC_EXPERIMENTAL_SINCE("current") OutputStream {
    virtual ~OutputStream() = default;

    /// Writes up to `buf.size()` bytes from the front of `buf` and returns how many were written.
    ///
    /// - Returns `0` when `buf` is empty, or when the stream can't accept any more bytes (a closed
    ///   pipe, a full fixed-size buffer). Every other write accepts at least one byte, blocking
    ///   until it can if it has to.
    /// - A short write is not an error. Write the rest with another call, or use `WriteAll`.
    /// - "Written" means the stream accepted the bytes, not that they reached their destination;
    ///   see [`OutputStream::Flush`].
    ///
    /// @param buf The bytes to write.
    [[nodiscard]]
    virtual auto Write(Span<const UInt8> buf) -> Result<UInt> = 0;

    /// Writes bytes from several buffers in order, as if they were one buffer, and returns how many
    /// were written in total.
    ///
    /// The same rules as [`OutputStream::Write`] apply: the write may be short, and it may stop in
    /// the middle of a slice. Use `WriteAllVectored` to write every slice.
    ///
    /// The default writes only the first non-empty slice with one [`OutputStream::Write`] call, so
    /// it never writes from more than one slice. Streams backed by `writev(2)` or with an internal
    /// buffer override it to write several slices at once.
    ///
    /// @param bufs The buffers to write, in order.
    [[nodiscard]]
    virtual auto WriteVectored(Span<const Slice> bufs) -> Result<UInt>
    {
        for (const auto& buf: bufs) {
            if (!buf.Empty()) {
                return this->Write(buf);
            }
        }

        return 0;
    }

    /// Sends any bytes the stream is holding on to its destination, blocking until it has.
    ///
    /// - After a successful `Flush`, every byte written before the call has left this stream. It
    ///   doesn't promise the bytes are on disk; that's up to the destination (i.e. `fsync(2)`).
    /// - A stream that wraps another stream flushes that stream too.
    /// - The default does nothing and succeeds, which is correct for streams that don't buffer.
    [[nodiscard]]
    virtual auto Flush() -> Result<void>
    {
        return {};
    }

protected:
    VIOLET_IMPLICIT_COPY_AND_MOVE(OutputStream);
    VIOLET_IMPLICIT OutputStream() = default;
};

} // namespace violet::io::experimental
