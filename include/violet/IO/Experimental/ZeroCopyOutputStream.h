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

/// A sink of bytes that lends out its own buffers to write into, instead of copying from yours.
///
/// Where [`OutputStream::Write`] copies from a buffer you provide, [`ZeroCopyOutputStream::Next`]
/// returns a view of the stream's own memory for you to fill. That saves a copy when the bytes are
/// produced in place, like an encoder writing straight into the stream's buffer.
///
/// An implementation has to provide [`ZeroCopyOutputStream::Next`],
/// [`ZeroCopyOutputStream::BackUp`] and [`ZeroCopyOutputStream::ByteCount`];
/// [`ZeroCopyOutputStream::Flush`] has a default that is correct for streams that don't buffer.
///
/// ## Writing
/// Call `Next` to get a buffer, fill as much of it as you need, and give the unused tail back with
/// `BackUp`. Every byte of the buffer you don't give back counts as written, whatever it holds.
/// Most code uses the helpers instead:
///
/// - `WriteAll` to copy a whole buffer in;
/// - `Copy` to move everything from an [`InputStream`] or [`ZeroCopyInputStream`] into this
///   stream.
///
/// ```cpp
/// auto data = Span<const UInt8>{bytes};
/// while (!data.empty()) {
///     auto buf = VIOLET_TRY(out.Next());
///     auto n = std::min(buf.size(), data.size());
///
///     std::ranges::copy(data.first(n), buf.begin());
///     out.BackUp(buf.size() - n);
///     data = data.subspan(n);
/// }
///
/// VIOLET_TRY(out.Flush());
/// ```
///
/// ## Related interfaces
/// - [`OutputStream`] is the copying interface. A stream can implement both; `WriteAll` then
///   prefers the `OutputStream` side.
/// - [`ZeroCopyInputStream`] is the reading counterpart.
///
/// ## Implementing
/// - A stream that may block (i.e. a socket) blocks in [`ZeroCopyOutputStream::Next`] until it has
///   room for at least one byte.
/// - After a call fails, the stream doesn't guarantee how many bytes it accepted; callers usually
///   treat an error as fatal for the stream.
/// - A stream that buffers must make buffered bytes reach their destination in
///   [`ZeroCopyOutputStream::Flush`]. Whether the destructor flushes is up to the stream, and it
///   can't report an error if it does, so call `Flush` yourself.
/// - A stream isn't thread-safe unless it says it is.
struct VIOLET_API NOELDOC_EXPERIMENTAL_SINCE("current") ZeroCopyOutputStream {
    virtual ~ZeroCopyOutputStream() = default;

    /// Returns a buffer of the stream's own memory to write into, and counts all of it as written.
    ///
    /// - Returns an empty span only when the stream can't accept any more bytes (a closed pipe, a
    ///   full fixed-size buffer). Every other call returns room for at least one byte, blocking
    ///   until there is some if it has to.
    /// - The buffer's size is up to the stream, and you can't ask for a particular size.
    /// - The buffer's contents are unspecified when it's handed out. Overwrite every byte you keep,
    ///   and give the rest back with [`ZeroCopyOutputStream::BackUp`].
    /// - The span stays valid until the next call to any non-`const` method on the stream, or until
    ///   the stream is destroyed.
    [[nodiscard]]
    virtual auto Next() -> Result<Span<UInt8>> = 0;

    /// Returns the total number of bytes written so far: the size of every buffer returned by
    /// [`ZeroCopyOutputStream::Next`], minus the bytes given back with
    /// [`ZeroCopyOutputStream::BackUp`].
    [[nodiscard]]
    virtual auto ByteCount() const noexcept -> UInt64 = 0;

    /// Gives back the last `count` bytes of the buffer that [`ZeroCopyOutputStream::Next`] just
    /// returned, so they aren't written.
    ///
    /// - Call it only directly after `Next`, with no other call in between.
    /// - `count` must not be larger than that buffer. `0` is allowed and does nothing.
    /// - Breaking either rule is undefined behaviour.
    /// - Don't touch the bytes you gave back; the stream may hand them out again.
    ///
    /// @param count The number of bytes, from the end of the last buffer, to give back.
    virtual void Backup(UInt count) = 0;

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
    VIOLET_IMPLICIT_COPY_AND_MOVE(ZeroCopyOutputStream);
    VIOLET_IMPLICIT ZeroCopyOutputStream() = default;
};

} // namespace violet::io::experimental
