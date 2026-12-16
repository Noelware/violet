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
//
//! # 🌺💜 `violet/IO/Experimental/IO.h`
//! Free functions built on the experimental stream interfaces: reading until a condition,
//! writing whole buffers, copying between streams, and iterating over lines.
//!
//! Every function retries a call that fails with [`ErrorKind::Interrupted`] and returns any
//! other error unchanged. None of them flush an output stream: call `Flush()` once you're done
//! writing.
//!
//! ## Example
//! ```cpp
//! #include <violet/IO/Experimental/IO.h>
//! #include <violet/IO/Experimental/Input/ByteArrayInputStream.h>
//! #include <violet/IO/Experimental/Output/BytesOutputStream.h>
//!
//! using namespace violet::io::experimental;
//!
//! ByteArrayInputStream in("hello\nworld\n");
//! BytesOutputStream out;
//!
//! auto copied = Copy(in, out);
//! VIOLET_ASSERT(copied && *copied == 12, "expected all 12 bytes to be copied");
//! ```

#pragma once

#include <violet/Experimental/Pair.h>
#include <violet/IO/Experimental/Compression.h>
#include <violet/IO/Experimental/InputStream.h>
#include <violet/IO/Experimental/OutputStream.h>
#include <violet/IO/Experimental/Seekable.h>
#include <violet/IO/Experimental/StreamHandle.h>
#include <violet/IO/Experimental/ZeroCopyInputStream.h>
#include <violet/IO/Experimental/ZeroCopyOutputStream.h>
#include <violet/Iterator.h>

namespace violet::io::experimental {

/// Satisfied by any type that derives from [`InputStream`] or [`ZeroCopyInputStream`].
///
/// @since current
template<typename T>
concept AnyInputStream = std::derived_from<std::remove_cvref_t<T>, InputStream>
    || std::derived_from<std::remove_cvref_t<T>, ZeroCopyInputStream>;

/// Satisfied by any type that derives from [`OutputStream`] or [`ZeroCopyOutputStream`].
///
/// @since current
template<typename T>
concept AnyOutputStream = std::derived_from<std::remove_cvref_t<T>, OutputStream>
    || std::derived_from<std::remove_cvref_t<T>, ZeroCopyOutputStream>;

/// Reads once from `in` into the spare capacity of `bytes`.
///
/// If `bytes` has no spare capacity, at least `hintSize` bytes are reserved first. The bytes
/// that were read are appended after the ones `bytes` already holds.
///
/// ## Remarks
/// This performs a single `Read()` call, so it may return fewer bytes than are spare. `0` means
/// the stream reached its end.
///
/// ## Example
/// ```cpp
/// violet::experimental::Bytes bytes;
/// auto n = Read(in, bytes);
/// ```
///
/// @param in the stream to read from
/// @param bytes the buffer to append to
/// @param hintSize how many bytes to reserve when `bytes` is full
/// @return the number of bytes appended
VIOLET_API
NOELDOC_EXPERIMENTAL_SINCE("current")
auto Read(InputStream& in, violet::experimental::Bytes& bytes, UInt hintSize = 8192) -> Result<UInt>;

/// Reads exactly `buf.size()` bytes from `in`, or fails.
///
/// ## Remarks
/// If the stream ends early, this returns [`ErrorKind::UnexpectedEof`]. The contents of `buf`
/// are unspecified after any error.
///
/// ## Example
/// ```cpp
/// Array<UInt8, 4> magic;
/// VIOLET_TRY_VOID(ReadExact(in, magic));
/// ```
///
/// @param in the stream to read from
/// @param buf the buffer to fill completely
VIOLET_API
NOELDOC_EXPERIMENTAL_SINCE("current")
auto ReadExact(InputStream& in, Span<UInt8> buf) -> Result<void>;

/// Reads from `in` until `delim` or the end of the stream, whichever comes first.
///
/// The delimiter, when found, is included in the returned bytes. Bytes after it stay in `in`
/// through [`ZeroCopyInputStream::Backup`].
///
/// ## Example
/// ```cpp
/// auto res = ReadUntil(in, ',');
/// VIOLET_ASSERT(res, "`ReadUntil` failed");
/// // res->First: bytes consumed, res->Second: the bytes themselves
/// ```
///
/// @param in the stream to read from
/// @param delim the byte to stop after
/// @return the number of bytes consumed and the bytes. `First == 0` means the stream had already ended.
VIOLET_API
NOELDOC_EXPERIMENTAL_SINCE("current")
auto ReadUntil(ZeroCopyInputStream& in, UInt8 delim) -> Result<violet::experimental::Pair<UInt, Vec<UInt8>>>;

/// Reads every remaining byte from `in`.
///
/// ## Example
/// ```cpp
/// auto data = ReadToEnd(in);
/// ```
///
/// @param in the stream to drain
VIOLET_API
NOELDOC_EXPERIMENTAL_SINCE("current")
auto ReadToEnd(InputStream& in) -> Result<Vec<UInt8>>;

/// Reads every remaining byte from `in` into a [`String`].
///
/// ## Remarks
/// The bytes are copied as-is. Nothing checks that they're valid UTF-8.
///
/// ## Example
/// ```cpp
/// auto text = ReadToString(in);
/// ```
///
/// @param in the stream to drain
VIOLET_API
NOELDOC_EXPERIMENTAL_SINCE("current")
auto ReadToString(InputStream& in) -> Result<String>;

/// Writes all of `buf` to `out`, calling `Write()` until every byte is accepted.
///
/// ## Remarks
/// A `Write()` that accepts `0` bytes of a non-empty buffer fails with [`ErrorKind::WriteZero`].
///
/// ## Example
/// ```cpp
/// VIOLET_TRY_VOID(WriteAll(out, Span<const UInt8>{data}));
/// ```
///
/// @param out the stream to write to
/// @param buf the bytes to write
VIOLET_API
NOELDOC_EXPERIMENTAL_SINCE("current")
auto WriteAll(OutputStream& out, Span<const UInt8> buf) -> Result<void>;

/// Writes all of `text` to `out`. See [`WriteAll(OutputStream&, Span<const UInt8>)`].
///
/// ## Example
/// ```cpp
/// VIOLET_TRY_VOID(WriteAll(out, "hello, world\n"));
/// ```
///
/// @param out the stream to write to
/// @param text the text to write, without a trailing NUL
VIOLET_API
NOELDOC_EXPERIMENTAL_SINCE("current")
auto WriteAll(OutputStream& out, Str text) -> Result<void>;

/// Writes all of `buf` to `out`. See [`WriteAll(OutputStream&, Span<const UInt8>)`].
///
/// @param out the stream to write to
/// @param buf the bytes to write
VIOLET_API
NOELDOC_EXPERIMENTAL_SINCE("current")
auto WriteAll(OutputStream& out, const violet::experimental::Buf& buf) -> Result<void>;

/// Copies all of `data` into the buffers `out` lends through [`ZeroCopyOutputStream::Next`].
///
/// ## Remarks
/// The unused tail of the last lent buffer is given back with [`ZeroCopyOutputStream::Backup`].
///
/// @param out the stream to write to
/// @param data the bytes to write
VIOLET_API
NOELDOC_EXPERIMENTAL_SINCE("current")
auto WriteAll(ZeroCopyOutputStream& out, Span<const UInt8> data) -> Result<void>;

/// Writes all of `data` to a stream that is both an [`OutputStream`] and a
/// [`ZeroCopyOutputStream`], using its `OutputStream` side.
///
/// ## Remarks
/// This overload exists so that a call with such a stream isn't ambiguous.
///
/// @param out the stream to write to
/// @param data the bytes to write
template<typename Out>
    requires(std::derived_from<std::remove_cvref_t<Out>, OutputStream>
        && std::derived_from<std::remove_cvref_t<Out>, ZeroCopyOutputStream>)
NOELDOC_EXPERIMENTAL_SINCE("current")
auto WriteAll(Out& out, Span<const UInt8> data) -> Result<void>
{
    return WriteAll(static_cast<OutputStream&>(out), data);
}

namespace NOELDOC_HIDE internals {

VIOLET_API
auto CopyZeroToZero(ZeroCopyInputStream& in, ZeroCopyOutputStream& out) -> Result<UInt64>;

VIOLET_API
auto CopyZeroToStream(ZeroCopyInputStream& in, OutputStream& out) -> Result<UInt64>;

VIOLET_API
auto CopyStreamToZero(InputStream& in, ZeroCopyOutputStream& out) -> Result<UInt64>;

VIOLET_API
auto CopyStreamToStream(InputStream& in, OutputStream& out) -> Result<UInt64>;

} // namespace NOELDOC_HIDE internals

/// Copies every remaining byte from `in` to `out`.
///
/// The copy path is picked at compile time: when a side is a zero-copy stream, its lent
/// buffers are used directly; otherwise an 8 KiB stack buffer sits in between.
///
/// ## Remarks
/// `out` is not flushed.
///
/// ## Example
/// ```cpp
/// ByteArrayInputStream in("hello");
/// BytesOutputStream out;
///
/// auto copied = Copy(in, out);
/// VIOLET_ASSERT(copied && *copied == 5, "expected all 5 bytes to be copied");
/// ```
///
/// @param in the stream to drain
/// @param out the stream to write to
/// @return the number of bytes copied
template<typename In, typename Out>
    requires(AnyInputStream<In> && AnyOutputStream<Out>)
NOELDOC_EXPERIMENTAL_SINCE("current")
auto Copy(In& in, Out& out) -> Result<UInt64>
{
    constexpr bool zcIn = std::derived_from<In, ZeroCopyInputStream>;
    constexpr bool zcOut = std::derived_from<Out, ZeroCopyOutputStream>;

    if constexpr (zcIn && zcOut) {
        return internals::CopyZeroToZero(in, out);
    } else if constexpr (zcIn) {
        return internals::CopyZeroToStream(in, out);
    } else if constexpr (zcOut) {
        return internals::CopyStreamToZero(in, out);
    } else {
        return internals::CopyStreamToStream(in, out);
    }
}

/// Reads one line from `in`.
///
/// A line ends at `\n` or at the end of the stream. The trailing `\n` (or `\r\n`) is removed from
/// the returned bytes but still counted as consumed.
///
/// ## Example
/// ```cpp
/// auto line = ReadLine(in);
/// VIOLET_ASSERT(line, "`ReadLine` failed");
/// // line->First == 0 means the stream had already ended
/// ```
///
/// @param in the stream to read from
/// @return the number of bytes consumed and the line without its terminator
VIOLET_API
NOELDOC_EXPERIMENTAL_SINCE("current")
auto ReadLine(ZeroCopyInputStream& in) -> Result<violet::experimental::Pair<UInt, violet::experimental::Buf>>;

/// An iterator over the lines of a [`ZeroCopyInputStream`], built on [`ReadLine`].
///
/// ## Remarks
/// Iteration stops after the stream ends or after the first error, which is yielded once.
///
/// ## Example
/// ```cpp
/// ByteArrayInputStream in("a\nb\r\nc");
/// Lines lines(in);
///
/// while (auto line = lines.Next()) {
///     VIOLET_ASSERT(*line, "reading a line failed");
///     // "a", then "b", then "c"
/// }
/// ```
struct VIOLET_API NOELDOC_EXPERIMENTAL_SINCE("current") Lines final: public Iterator<Lines> {
    using Item = Result<violet::experimental::Buf>;

    /// Creates an iterator that reads lines from `in`, borrowing or owning it.
    ///
    /// @param in the stream to read lines from
    VIOLET_IMPLICIT Lines(StreamHandle<ZeroCopyInputStream> in)
        : n_src(VIOLET_MOVE(in))
    {
    }

    /// Returns the next line, or `Nothing` once the stream has ended or failed.
    auto Next() -> Optional<Item>;

private:
    StreamHandle<ZeroCopyInputStream> n_src;
    bool n_done = false;
};

} // namespace violet::io::experimental
