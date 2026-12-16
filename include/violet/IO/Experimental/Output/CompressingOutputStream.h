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

#include <violet/Experimental/Unique.h>
#include <violet/IO/Experimental/Compression.h>
#include <violet/IO/Experimental/OutputStream.h>
#include <violet/IO/Experimental/StreamHandle.h>
#include <violet/IO/Experimental/ZeroCopyOutputStream.h>

namespace violet::io::experimental {

/// Settings for [`CompressingOutputStream`].
struct NOELDOC_EXPERIMENTAL_SINCE("26.12") CompressOptions final {
    /// The largest chunk, in bytes, that [`CompressingOutputStream::Next`] returns.
    ///
    /// Bytes written through [`CompressingOutputStream::Next`] are held in a buffer of this
    /// size and compressed in one go. Values below `1` are raised to `1`.
    UInt BufferSize = 64 * 1024;
};

/// An output stream that compresses everything written to it with a [`compress::Codec`]
/// and writes the result to another stream.
///
/// `CompressingOutputStream` implements both [`OutputStream`] and [`ZeroCopyOutputStream`].
/// [`Write`] passes your bytes to the codec straight away. [`Next`] gives you a buffer to
/// fill in place, and its contents are compressed on the next call to [`Write`], [`Next`],
/// [`Flush`] or [`Finish`]. The compressed bytes go directly into the buffers of the sink's
/// [`ZeroCopyOutputStream::Next`], so the stream doesn't copy them anywhere else on the way.
///
/// The sink is a [`StreamHandle`]. Pass an lvalue to borrow it, or pass an rvalue or a
/// [`Unique`] to give the stream ownership. If the sink only implements [`OutputStream`],
/// use [`Buffered`].
///
/// ## Remarks
/// * Always call [`Finish`] when you're done. It writes the codec's trailer and reports
///   errors. Without it the output is truncated and most decoders will reject it.
/// * The destructor calls [`Finish`] if you didn't, but any errors are lost, and debug
///   builds assert so the missing call is caught.
/// * Move-assigning into a stream that isn't finished finishes it first. Errors from
///   that are lost too.
/// * [`Write`], [`Next`] and [`Flush`] fail with [`ErrorKind::InvalidInput`] after
///   [`Finish`]. [`Flush`] after [`Finish`] only flushes the sink.
/// * [`ByteCount`] counts the uncompressed bytes the stream accepted.
///   [`CompressedByteCount`] counts the bytes it wrote to the sink.
///
/// ## Example
/// ```cpp
/// #include <violet/IO/Experimental/Compression.h>
/// #include <violet/IO/Experimental/Output/BytesOutputStream.h>
/// #include <violet/IO/Experimental/Output/CompressingOutputStream.h>
///
/// using namespace violet::io::experimental;
///
/// BytesOutputStream sink;
/// CompressingOutputStream out(sink, compress::NewZstdEncoder({ .Level = 19 }));
///
/// VIOLET_TRY_VOID(WriteAll(out, "hello, world!"));
/// VIOLET_TRY_VOID(out.Finish());
///
/// violet::experimental::Buf compressed = VIOLET_MOVE(sink).Freeze();
/// ```
struct VIOLET_API NOELDOC_EXPERIMENTAL_SINCE("current") CompressingOutputStream final: public OutputStream,
                                                                                       public ZeroCopyOutputStream {

    VIOLET_DISALLOW_COPY(CompressingOutputStream);

    /// Constructs a stream that compresses with `codec` and writes to `sink`.
    ///
    /// @param sink    the stream that receives the compressed bytes; borrowed when given
    ///                an lvalue, and owned otherwise.
    /// @param codec   a compressor ready to start a new stream, such as one from
    ///                [`compress::NewZstdEncoder`].
    /// @param options buffering settings; see [`CompressOptions`].
    VIOLET_IMPLICIT CompressingOutputStream(StreamHandle<ZeroCopyOutputStream> sink,
        violet::experimental::ptr::Unique<compress::Codec> codec, CompressOptions options = {});

    VIOLET_IMPLICIT CompressingOutputStream(CompressingOutputStream&&) noexcept = default;

    /// Finishes this stream if it isn't finished, then takes over `other`.
    ///
    /// Errors from finishing are lost. Call [`Finish`] first if you need them.
    auto operator=(CompressingOutputStream&& other) noexcept -> CompressingOutputStream&;

    /// Finishes the stream if [`Finish`] was not called, and ignores any errors.
    ///
    /// ## Remarks
    /// In debug builds, destroying a stream that isn't finished asserts.
    ~CompressingOutputStream() override;

    /// Constructs a stream that writes to a plain [`OutputStream`], placing a
    /// [`BufferedOutputStream`] in between so the compressor has buffers to write into.
    ///
    /// @param sink    the stream that receives the compressed bytes; borrowed when given
    ///                an lvalue, and owned otherwise.
    /// @param codec   a compressor ready to start a new stream.
    /// @param options buffering settings; see [`CompressOptions`].
    [[nodiscard]]
    static auto Buffered(StreamHandle<OutputStream> sink, violet::experimental::ptr::Unique<compress::Codec> codec,
        CompressOptions options = {}) -> CompressingOutputStream;

    NOELDOC_SEE("violet::io::experimental::OutputStream::Write(violet::Span<const violet::UInt8>)")
    [[nodiscard]] auto Write(Span<const UInt8> buf) -> Result<UInt> override;

    /// Compresses everything written so far, sends it to the sink, and flushes the sink.
    ///
    /// The codec runs in flush mode, so the sink then holds a prefix that a decoder can
    /// read up to the last byte written. This can make the output larger and the
    /// compression worse, so don't flush after every small write.
    NOELDOC_SEE("violet::io::experimental::OutputStream::Flush()")
    [[nodiscard]] auto Flush() -> Result<void> override;

    NOELDOC_SEE("violet::io::experimental::ZeroCopyOutputStream::Next()")
    [[nodiscard]] auto Next() -> Result<Span<UInt8>> override;

    NOELDOC_SEE("violet::io::experimental::ZeroCopyOutputStream::Backup(violet::UInt)")
    void Backup(UInt count) override;

    /// Ends the compressed stream: compresses anything still pending, writes the codec's
    /// trailer, and flushes the sink.
    ///
    /// Calling it again does nothing and succeeds. After it succeeds, [`Write`], [`Next`]
    /// and [`Flush`] fail with [`ErrorKind::InvalidInput`].
    [[nodiscard]]
    auto Finish() -> Result<void>;

    /// Returns `true` once [`Finish`] has succeeded.
    [[nodiscard]]
    auto Finished() const noexcept -> bool;

    NOELDOC_SEE("violet::io::experimental::ZeroCopyOutputStream::ByteCount()")
    [[nodiscard]]
    auto ByteCount() const noexcept -> UInt64 override;

    /// Returns how many compressed bytes have been written to the sink so far.
    [[nodiscard]]
    auto CompressedByteCount() const noexcept -> UInt64;

    /// Returns the codec this stream compresses with.
    [[nodiscard]]
    auto Codec() const noexcept -> const compress::Codec&;

    /// Returns the stream that receives the compressed bytes.
    ///
    /// For a stream built with [`Buffered`], this is the [`BufferedOutputStream`] in
    /// between, not the stream you passed in.
    [[nodiscard]]
    auto Sink() const noexcept -> ZeroCopyOutputStream&;

private:
    struct Impl;
    violet::experimental::ptr::Unique<Impl> n_impl;
};

} // namespace violet::io::experimental
