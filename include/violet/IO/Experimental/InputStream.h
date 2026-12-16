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

/// A source of bytes that are read in order: a file, a socket, a pipe, or another stream that
/// decodes or buffers one of those.
///
/// An implementation only has to provide [`InputStream::Read`]; [`InputStream::Skip`] and
/// [`InputStream::Available`] have defaults that are correct for every stream, which a stream
/// overrides when it can do better.
///
/// ## Reading
/// [`InputStream::Read`] is the only primitive, and it's deliberately weak: one call may return
/// fewer bytes than asked for, even when more are on the way. Unless one read is all you want,
/// use the helpers that loop for you:
///
/// - `ReadExact` to fill a buffer completely, failing if the stream ends first;
/// - `ReadToEnd` and `ReadToString` to read everything that's left;
/// - `Copy` to move everything into an [`OutputStream`].
///
/// ```cpp
/// Array<UInt8, 4096> buf;
/// while (true) {
///     auto read = VIOLET_TRY(in.Read(buf));
///     if (read == 0) {
///         break; // end of stream
///     }
///
///     process(Span{buf}.first(read));
/// }
/// ```
///
/// ## Related interfaces
/// - [`ZeroCopyInputStream`] lends out the stream's own buffers instead of copying into yours,
///   which line- and delimiter-based helpers need.
/// - [`BufferedInputStream`] adds a buffer to any `InputStream`, which makes many small reads
///   cheap and provides a [`ZeroCopyInputStream`].
/// - [`Seekable`] is implemented by streams that can move their read position.
///
/// ## Implementing
/// - A stream that may block (i.e. a socket) blocks in [`InputStream::Read`] until at least one
///   byte is available or the stream ends, and never returns `0` just because nothing is ready.
/// - After `Read` fails, the stream doesn't guarantee how many bytes it consumed; callers usually
///   treat an error as fatal for the stream.
/// - A stream isn't thread-safe unless it says it is.
///
/// `InputStream` is copyable and movable only through its subclasses (the operations are
/// protected), so a stream can't be sliced by copying it through an `InputStream&`.
struct VIOLET_API NOELDOC_EXPERIMENTAL_SINCE("current") InputStream {
    virtual ~InputStream() = default;

    /// Reads up to `buf.size()` bytes into the front of `buf` and returns how many were read.
    ///
    /// - Returns `0` only at end of stream, or when `buf` is empty. Every other read returns at
    ///   least one byte, blocking until one is available if it has to.
    /// - A short read is not an error and doesn't mean end of stream.
    /// - Bytes of `buf` past the returned count are unspecified; the stream may have written to
    ///   them.
    ///
    /// @param buf The buffer to read into.
    [[nodiscard]]
    virtual auto Read(Span<UInt8> buf) -> Result<UInt> = 0;

    /// Skips up to `count` bytes and returns how many were skipped, which is fewer than `count`
    /// only at end of stream.
    ///
    /// The default reads into a scratch buffer and throws the bytes away, so it costs as much as
    /// reading them. Streams that can skip without reading, like seekable and buffered streams,
    /// override it.
    ///
    /// @param count The maximum number of bytes to skip.
    [[nodiscard]]
    virtual auto Skip(UInt64 count) -> Result<UInt64>;

    /// Returns a lower bound on the number of bytes that can be read right now without blocking.
    ///
    /// - `0` means "none ready, or unknown". It is **not** end of stream; only [`InputStream::Read`]
    ///   returning `0` means that. The default always returns `0`.
    /// - It's a snapshot, so another reader or a growing file can change it immediately.
    /// - Don't use it to size a buffer for "the rest of the stream". Use `ReadToEnd`.
    [[nodiscard]]
    virtual auto Available() -> Result<UInt64>
    {
        return 0;
    }

protected:
    VIOLET_IMPLICIT_COPY_AND_MOVE(InputStream);
    VIOLET_IMPLICIT InputStream() = default;
};

} // namespace violet::io::experimental
