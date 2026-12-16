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
//! # 🌺💜 `violet/IO/Experimental/Input/DecompressingInputStream.h`
//! An input stream that decompresses another stream as you read from it.

#pragma once

#include <violet/IO/Experimental/Compression.h>
#include <violet/IO/Experimental/InputStream.h>
#include <violet/IO/Experimental/StreamHandle.h>
#include <violet/IO/Experimental/ZeroCopyInputStream.h>

namespace violet::io::experimental {

/// Settings for [`DecompressingInputStream`].
struct VIOLET_API NOELDOC_EXPERIMENTAL_SINCE("26.12") DecompressOptions final {
    /// The most decompressed bytes the stream will produce. Producing more fails with
    /// [`ErrorKind::FileTooLarge`].
    ///
    /// Defaults to no limit. Set it whenever the input comes from an untrusted source: a few
    /// kilobytes of compressed data can expand into gigabytes (a "decompression bomb").
    UInt64 MaxOutput = static_cast<UInt64>(-1);

    /// What to do when the codec reaches the end of a compressed stream but the source still
    /// has bytes left.
    ///
    /// * **true** (default): [`Reset`](compress::Codec::Reset) the codec and decode the rest
    ///   as another stream, appended to the output. This is how multi-member gzip files
    ///   (`cat a.gz b.gz`) and multi-frame zstd files are meant to be read.
    /// * **false**: stop at the end of the first stream. The leftover bytes are given back to
    ///   the source with [`ZeroCopyInputStream::Backup`], so you can keep reading whatever
    ///   follows from [`Source`](DecompressingInputStream::Source).
    bool Concatenated = true;

    /// Size in bytes of the buffer that decompressed data is written into. This is also the
    /// largest chunk [`DecompressingInputStream::Next`] returns.
    ///
    /// [`DecompressingInputStream::Buffered`] uses the same size for the compressed input
    /// buffer it creates.
    UInt BufferSize = 64 * 1024;
};

/// An input stream that decompresses another stream as you read from it.
///
/// `DecompressingInputStream` pulls compressed chunks from a source [`ZeroCopyInputStream`],
/// runs them through a [`compress::Codec`], and serves the decompressed bytes through both
/// [`InputStream`] and [`ZeroCopyInputStream`]. Everything built on those interfaces, such
/// as `ReadLine`, `Lines`, `Copy`, and `NextOwned`, therefore works on the decompressed data
/// without an extra copy.
///
/// The source is held in a [`StreamHandle`]. An lvalue is borrowed and must outlive this
/// stream; an rvalue or a [`ptr::Unique`] is owned. If your source only implements
/// [`InputStream`], for example a file or a socket, construct with [`Buffered`] instead.
///
/// ## Remarks
/// * Reaching the end of the source before the codec has finished its stream fails with
///   [`ErrorKind::UnexpectedEof`]. Corrupt input fails with [`ErrorKind::InvalidData`],
///   as reported by the codec.
/// * After an error, the stream and its codec are in an unspecified state and shouldn't be
///   read from again.
/// * A moved-from stream can only be destroyed or assigned to.
/// * The stream isn't thread-safe.
///
/// ## Example
/// ```cpp
/// #include <violet/IO/Experimental/Compression.h>
/// #include <violet/IO/Experimental/Input/DecompressingInputStream.h>
///
/// using namespace violet::io::experimental;
///
/// auto CountLines(InputStream& file) -> Result<violet::UInt>
/// {
///     auto in = DecompressingInputStream::Buffered(file, compress::NewGzipDecoder(),
///         { .MaxOutput = 1ULL << 30 }); // refuse to inflate past 1 GiB
///
///     violet::UInt lines = 0;
///     while (true) {
///         VIOLET_TRY(const auto line, ReadLine(in));
///         if (line.empty()) {
///             return lines;
///         }
///
///         lines++;
///     }
/// }
/// ```
struct VIOLET_API NOELDOC_EXPERIMENTAL_SINCE("current") DecompressingInputStream final: public InputStream,
                                                                                        public ZeroCopyInputStream {
    VIOLET_DISALLOW_COPY(DecompressingInputStream);

    VIOLET_IMPLICIT DecompressingInputStream(DecompressingInputStream&&) noexcept = default;
    auto operator=(DecompressingInputStream&&) noexcept -> DecompressingInputStream&;
    ~DecompressingInputStream() override;

    /// Constructs a stream that decompresses `src` with `codec`.
    ///
    /// The codec should be freshly created or [`Reset`](compress::Codec::Reset), and must
    /// be a decoder.
    ///
    /// @param src     compressed input; borrowed if passed as an lvalue, owned otherwise.
    /// @param codec   decoder to run; the stream takes ownership.
    /// @param options limits and buffering; see [`DecompressOptions`].
    VIOLET_IMPLICIT DecompressingInputStream(StreamHandle<ZeroCopyInputStream> src,
        violet::experimental::ptr::Unique<compress::Codec> codec, DecompressOptions options = {});

    /// Constructs a stream that decompresses a plain [`InputStream`].
    ///
    /// `src` is wrapped in a [`BufferedInputStream`] of `options.BufferSize` bytes, which
    /// provides the [`ZeroCopyInputStream`] interface the decompressor needs. Use the
    /// constructor instead if `src` already implements [`ZeroCopyInputStream`]; that avoids
    /// a second buffer.
    ///
    /// @param src     compressed input; borrowed if passed as an lvalue, owned otherwise.
    /// @param codec   decoder to run; the stream takes ownership.
    /// @param options limits and buffering; see [`DecompressOptions`].
    /// @return a stream that reads decompressed bytes from `src`.
    [[nodiscard]]
    static auto Buffered(StreamHandle<InputStream> src, violet::experimental::ptr::Unique<compress::Codec> codec,
        DecompressOptions options = {}) -> DecompressingInputStream;

    NOELDOC_SEE("violet::io::experimental::ZeroCopyInputStream::Read(violet::Span<violet::UInt8>)")
    [[nodiscard]] auto Read(Span<UInt8> buf) -> Result<UInt> override;

    NOELDOC_SEE("violet::io::experimental::InputStream::Skip(violet::UInt64)")
    [[nodiscard]] auto Skip(UInt64 count) -> Result<UInt64> override;

    NOELDOC_SEE("violet::io::experimental::ZeroCopyInputStream::Next()")
    [[nodiscard]] auto Next() -> Result<Span<const UInt8>> override;

    NOELDOC_SEE("violet::io::experimental::ZeroCopyInputStream::Backup(violet::UInt)")
    void Backup(UInt count) override;

    NOELDOC_SEE("violet::io::experimental::ZeroCopyInputStream::NextOwned(violet::UInt)")
    [[nodiscard]] auto NextOwned(UInt max = static_cast<UInt>(-1)) -> Result<violet::experimental::Buf> override;

    NOELDOC_SEE("violet::io::experimental::ZeroCopyInputStream::ByteCount()")
    [[nodiscard]] auto ByteCount() const noexcept -> UInt64 override;

    /// Returns how many compressed bytes have been consumed from the source so far.
    ///
    /// Together with [`ByteCount`], which counts decompressed bytes, this gives the
    /// compression ratio of what has been read. Bytes read from the source but not yet
    /// passed to the codec aren't counted.
    [[nodiscard]]
    auto CompressedByteCount() const noexcept -> UInt64;

    /// Returns the codec that this stream drives.
    ///
    /// ## Remarks
    /// Don't call [`compress::Codec::Step`] or [`compress::Codec::Reset`] on it yourself
    /// while the stream is in use; the stream tracks the codec's state.
    [[nodiscard]]
    auto Codec() const noexcept -> const compress::Codec&;

    /// Returns the stream that compressed bytes are read from. If this stream was made with
    /// [`Buffered`], that's the [`BufferedInputStream`] wrapping your original source.
    ///
    /// Reading from it directly is only safe once this stream has stopped at the end of
    /// its input, for example with `Concatenated = false`. Before then, the reads would
    /// take compressed bytes the codec still needs.
    [[nodiscard]]
    auto Source() const noexcept -> ZeroCopyInputStream&;

private:
    struct Impl;
    violet::experimental::ptr::Unique<Impl> n_impl;
};

} // namespace violet::io::experimental
