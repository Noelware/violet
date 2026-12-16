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
#include <violet/IO/Experimental/Error.h>

namespace violet::io::experimental {

/// A source of bytes that lends out its own buffers instead of copying into yours.
///
/// Where [`InputStream::Read`] copies into a buffer you provide, [`ZeroCopyInputStream::Next`]
/// returns a view of the next chunk of the stream's own memory. That lets a reader look at bytes
/// before deciding how many to consume, which is what line- and delimiter-based helpers need.
///
/// An implementation has to provide [`ZeroCopyInputStream::Next`],
/// [`ZeroCopyInputStream::Backup`] and [`ZeroCopyInputStream::ByteCount`];
/// [`ZeroCopyInputStream::Skip`] and [`ZeroCopyInputStream::NextOwned`] have defaults built on
/// those, which a stream overrides when it can do better.
///
/// ## Reading
/// Call `Next` to get a chunk, use as much of it as you want, and give the unused tail back with
/// `Backup`. The bytes you gave back are returned again by the next `Next`. Most code uses the
/// helpers instead:
///
/// - `ReadUntil` and `ReadLine` to copy up to a delimiter;
/// - `ReadUntilBuf` and `ReadLineBuf` to get the same bytes as a [`Buf`], without copying when
///   they're in one chunk;
/// - `Lines`, `LinesBuf` and `Split` to iterate over lines or delimited chunks;
/// - `Copy` to move everything into an [`OutputStream`] or [`ZeroCopyOutputStream`].
///
/// ```cpp
/// // Find the first `\n` and consume everything up to and including it.
/// while (true) {
///     auto chunk = VIOLET_TRY(in.Next());
///     if (chunk.empty()) {
///         break; // end of stream
///     }
///
///     auto it = std::ranges::find(chunk, '\n');
///     if (it != chunk.end()) {
///         auto used = static_cast<UInt>(it - chunk.begin()) + 1;
///         in.Backup(chunk.size() - used);
///         break;
///     }
/// }
/// ```
///
/// ## Related interfaces
/// - [`InputStream`] is the copying interface. [`BufferedInputStream`] provides both, so any
///   `InputStream` can be read zero-copy by wrapping it.
/// - [`ZeroCopyOutputStream`] is the writing counterpart.
///
/// ## Implementing
/// - A stream that may block (i.e. a socket) blocks in [`ZeroCopyInputStream::Next`] until at
///   least one byte is available or the stream ends.
/// - After a call fails, the stream doesn't guarantee its position; callers usually treat an
///   error as fatal for the stream.
/// - A stream isn't thread-safe unless it says it is.
struct VIOLET_API NOELDOC_EXPERIMENTAL_SINCE("current") ZeroCopyInputStream {
    virtual ~ZeroCopyInputStream() = default;

    /// Returns a view of the next chunk of the stream and consumes it.
    ///
    /// - Returns an empty span only at end of stream. Every other call returns at least one byte,
    ///   blocking until one is available if it has to.
    /// - The chunk's size is up to the stream, and you can't ask for a particular size.
    /// - The span stays valid until the next call to any non-`const` method on the stream, or until
    ///   the stream is destroyed. Copy the bytes, or use [`ZeroCopyInputStream::NextOwned`], to
    ///   keep them longer.
    [[nodiscard]]
    virtual auto Next() -> Result<Span<const UInt8>> = 0;

    /// Returns the total number of bytes consumed so far: the bytes returned by
    /// [`ZeroCopyInputStream::Next`], minus the ones given back with
    /// [`ZeroCopyInputStream::Backup`], plus the ones skipped.
    [[nodiscard]]
    virtual auto ByteCount() const noexcept -> UInt64 = 0;

    /// Gives back the last `count` bytes of the chunk that [`ZeroCopyInputStream::Next`] just
    /// returned, so that the next `Next` returns them again.
    ///
    /// - Call it only directly after `Next`, with no other call in between.
    /// - `count` must not be larger than that chunk. `0` is allowed and does nothing.
    /// - Breaking either rule is undefined behaviour.
    ///
    /// @param count The number of bytes, from the end of the last chunk, to give back.
    virtual void Backup(UInt count) = 0;

    /// Skips up to `count` bytes and returns how many were skipped, which is fewer than `count`
    /// only at end of stream.
    ///
    /// The default calls [`ZeroCopyInputStream::Next`] until it has seen `count` bytes and gives
    /// back the excess with [`ZeroCopyInputStream::Backup`]. That doesn't copy, but it still pulls
    /// every chunk through the stream. Seekable streams override it.
    ///
    /// @param count The maximum number of bytes to skip.
    [[nodiscard]]
    virtual auto Skip(UInt64 count) -> Result<UInt64>;

    /// Like [`ZeroCopyInputStream::Next`], but returns a [`Buf`] that you can keep after the
    /// stream moves on, and consumes at most `max` bytes.
    ///
    /// - An empty `Buf` means end of stream, unless `max` is `0`.
    /// - If the chunk is larger than `max`, the rest stays in the stream for the next call.
    /// - The default copies the chunk into a new `Buf`. A stream whose buffers are reference
    ///   counted overrides it to share the chunk's memory instead, so the result costs no copy.
    ///
    /// @param max The maximum number of bytes to consume. The default has no limit.
    [[nodiscard]]
    virtual auto NextOwned(UInt max = static_cast<UInt>(-1)) -> Result<violet::experimental::Buf>;

protected:
    VIOLET_IMPLICIT_COPY_AND_MOVE(ZeroCopyInputStream);
    VIOLET_IMPLICIT ZeroCopyInputStream() = default;
};

} // namespace violet::io::experimental
