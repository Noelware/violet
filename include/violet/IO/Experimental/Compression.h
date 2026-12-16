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
//! # 🌺💜 `violet/IO/Experimental/Compression.h`
//! Factories for the compression algorithms that Violet can bridge to.
//!
//! Each `New*Encoder` / `New*Decoder` function returns a heap-allocated [`Codec`]. Drive it
//! with [`Codec::Step`] as described in `violet/IO/Experimental/Compression/Codec.h`. The
//! algorithms themselves come from third-party libraries, so every backend is opt-in and its
//! declarations only exist when it is enabled:
//!
//! | Backend | Library | Feature macro                           |
//! | ------- | ------- | --------------------------------------- |
//! | Zstandard | [`zstd`]   | `VIOLET_FEATURE_IO_COMPRESSION_ZSTD=1`   |
//! | DEFLATE (gzip, zlib, raw) | [`zlib`]   | `VIOLET_FEATURE_IO_COMPRESSION_ZLIB=1`   |
//! | Brotli    | [`brotli`] | `VIOLET_FEATURE_IO_COMPRESSION_BROTLI=1` |
//!
//! All three default to `0`. Check `VIOLET_FEATURE(IO_COMPRESSION_*)` before using a factory
//! in code that has to build without the backend.
//!
//! [`zstd`]: https://github.com/facebook/zstd
//! [`zlib`]: https://zlib.net
//! [`brotli`]: https://github.com/google/brotli
//!
//! ## Example
//! ```cpp
//! #include <violet/IO/Experimental/Compression.h>
//!
//! using namespace violet::io::experimental;
//!
//! #if VIOLET_FEATURE(IO_COMPRESSION_ZSTD)
//! auto enc = compress::NewZstdEncoder({ .Level = 19 });
//! #else
//! auto enc = compress::NewGzipEncoder();
//! #endif
//!
//! /* drive `enc->Step(...)` until `Done` with `codec::Mode::Finish` */
//! ```

#pragma once

#include <violet/Experimental/Unique.h>
#include <violet/IO/Experimental/Compression/Codec.h>

#ifndef VIOLET_FEATURE_IO_COMPRESSION_ZSTD
#define VIOLET_FEATURE_IO_COMPRESSION_ZSTD 0
#endif

#ifndef VIOLET_FEATURE_IO_COMPRESSION_ZLIB
#define VIOLET_FEATURE_IO_COMPRESSION_ZLIB 0
#endif

#ifndef VIOLET_FEATURE_IO_COMPRESSION_BROTLI
#define VIOLET_FEATURE_IO_COMPRESSION_BROTLI 0
#endif

namespace violet::io::experimental::compress {

#if VIOLET_FEATURE(IO_COMPRESSION_ZSTD)
/// Settings for [`NewZstdEncoder`].
struct VIOLET_API NOELDOC_EXPERIMENTAL_SINCE("current") ZstdEncoderOptions final {
    /// Compression level. Higher levels compress better and run slower. Levels `1`–`22` are
    /// the normal range; negative levels are faster and compress worse. `3` is zstd's default.
    Int32 Level = 3;

    /// Whether to append a 4-byte checksum of the uncompressed content to each frame, so
    /// decoders can detect corruption.
    bool Checksum = true;

    /// log₂ of the largest distance a match can refer back to, in `10`–`31` (`30` on 32-bit
    /// builds). `0` lets the level choose.
    ///
    /// Values above `27` need a decoder with a [`ZstdDecoderOptions::WindowLogMax`] at least
    /// this large.
    UInt32 WindowLog = 0;

    /// Number of background threads used for compression. `0` compresses on the calling
    /// thread. Values above `0` need zstd built with multithreading support.
    UInt32 Workers = 0;
};

/// Settings for [`NewZstdDecoder`].
struct NOELDOC_EXPERIMENTAL_SINCE("26.12") ZstdDecoderOptions final {
    /// log₂ of the largest window the decoder is willing to allocate. Frames that need a
    /// larger window fail with [`ErrorKind::InvalidData`].
    ///
    /// The default of `27` (128 MiB) matches zstd's own limit, which protects against input
    /// that asks for a huge allocation. Raise it only for trusted input compressed with a
    /// large [`ZstdEncoderOptions::WindowLog`].
    UInt32 WindowLogMax = 27;
};

/// Creates a [Zstandard] compressor.
///
/// The output is a sequence of standard zstd frames, readable by [`NewZstdDecoder`] or the
/// `zstd` command-line tool.
///
/// [Zstandard]: https://www.rfc-editor.org/rfc/rfc8878
///
/// @param options compression settings; see [`ZstdEncoderOptions`].
/// @return a codec ready to compress a new stream.
VIOLET_API
NOELDOC_EXPERIMENTAL_SINCE("current")
[[nodiscard]] auto NewZstdEncoder(ZstdEncoderOptions options = {}) -> violet::experimental::ptr::Unique<Codec>;

/// Creates a [Zstandard] decompressor.
///
/// Input made of several frames back to back is decoded as one continuous stream.
///
/// [Zstandard]: https://www.rfc-editor.org/rfc/rfc8878
///
/// @param options decompression limits; see [`ZstdDecoderOptions`].
/// @return a codec ready to decompress a new stream.
VIOLET_API
NOELDOC_EXPERIMENTAL_SINCE("current")
[[nodiscard]] auto NewZstdDecoder(ZstdDecoderOptions options = {}) -> violet::experimental::ptr::Unique<Codec>;
#endif

#if VIOLET_FEATURE(IO_COMPRESSION_ZLIB)
/// Which container a DEFLATE stream is wrapped in.
///
/// All three use the same compressed data; they differ in the header and trailer around it.
enum struct NOELDOC_EXPERIMENTAL_SINCE("current") DeflateFormat : UInt8 {
    /// [RFC 1952] gzip: a header with optional file name and timestamp, and a CRC-32 and
    /// length trailer. Used by `.gz` files and HTTP `Content-Encoding: gzip`.
    ///
    /// [RFC 1952]: https://www.rfc-editor.org/rfc/rfc1952
    Gzip,

    /// [RFC 1950] zlib: a 2-byte header and an Adler-32 trailer. Used by PNG and HTTP
    /// `Content-Encoding: deflate`.
    ///
    /// [RFC 1950]: https://www.rfc-editor.org/rfc/rfc1950
    Zlib,

    /// [RFC 1951] raw DEFLATE, with no header, trailer or checksum. Used inside ZIP
    /// archives, and wherever the surrounding format provides its own framing.
    ///
    /// [RFC 1951]: https://www.rfc-editor.org/rfc/rfc1951
    Raw,

    /// Decoders only: detect [`Gzip`] or [`Zlib`] from the stream's header. A [`Raw`] stream
    /// has no header and cannot be detected, so it is rejected.
    Auto
};

/// Settings for [`NewZlibEncoder`].
struct VIOLET_API NOELDOC_EXPERIMENTAL_SINCE("current") ZlibEncoderOptions final {
    /// The container to write. [`DeflateFormat::Auto`] is not valid for an encoder.
    DeflateFormat Format = DeflateFormat::Gzip;

    /// Compression level from `0` (store only, no compression) to `9` (best). `6` is zlib's
    /// default.
    Int32 Level = 6;
};

/// Creates a DEFLATE compressor that writes the container chosen by `options.Format`.
///
/// @param options compression settings; see [`ZlibEncoderOptions`].
/// @return a codec ready to compress a new stream.
VIOLET_API
NOELDOC_EXPERIMENTAL_SINCE("current")
[[nodiscard]] auto NewDeflateEncoder(ZlibEncoderOptions options = {}) -> violet::experimental::ptr::Unique<Codec>;

/// Creates a DEFLATE decompressor that reads the container given by `format`.
///
/// Pass [`DeflateFormat::Auto`] to accept both gzip and zlib input.
///
/// @param format the container to expect.
/// @return a codec ready to decompress a new stream.
VIOLET_API
NOELDOC_EXPERIMENTAL_SINCE("current")
[[nodiscard]] auto NewDeflateDecoder(DeflateFormat format = DeflateFormat::Gzip)
    -> violet::experimental::ptr::Unique<Codec>;

/// Creates a gzip compressor. Shorthand for
/// `NewZlibEncoder({ .Format = DeflateFormat::Gzip, .Level = level })`.
///
/// @param level compression level from `0` to `9`.
/// @return a codec ready to compress a new stream.
VIOLET_API
NOELDOC_EXPERIMENTAL_SINCE("current")
[[nodiscard]] auto NewGzipEncoder(Int32 level = 6) -> violet::experimental::ptr::Unique<Codec>;

/// Creates a gzip decompressor. Shorthand for `NewZlibDecoder(DeflateFormat::Gzip)`.
///
/// @return a codec ready to decompress a new stream.
VIOLET_API
NOELDOC_EXPERIMENTAL_SINCE("current")
[[nodiscard]] auto NewGzipDecoder() -> violet::experimental::ptr::Unique<Codec>;
#endif

#if VIOLET_FEATURE(IO_COMPRESSION_BROTLI)
/// Settings for [`NewBrotliEncoder`].
struct VIOLET_API NOELDOC_EXPERIMENTAL_SINCE("current") BrotliEncoderOptions final {
    /// Compression quality from `0` (fastest) to `11` (best). The default of `5` is a
    /// common choice for compressing on the fly, such as HTTP responses. Use `11` for data
    /// compressed once and served many times.
    UInt32 Quality = 5;

    /// log₂ of the sliding window size, from `10` to `24`. `22` (4 MiB) is Brotli's default.
    UInt32 WindowLog = 22;
};

/// Creates a [Brotli] compressor.
///
/// [Brotli]: https://www.rfc-editor.org/rfc/rfc7932
///
/// @param options compression settings; see [`BrotliEncoderOptions`].
/// @return a codec ready to compress a new stream.
VIOLET_API
NOELDOC_EXPERIMENTAL_SINCE("current")
[[nodiscard]] auto NewBrotliEncoder(BrotliEncoderOptions options = {}) -> violet::experimental::ptr::Unique<Codec>;

/// Creates a [Brotli] decompressor.
///
/// [Brotli]: https://www.rfc-editor.org/rfc/rfc7932
///
/// @return a codec ready to decompress a new stream.
VIOLET_API
NOELDOC_EXPERIMENTAL_SINCE("current")
[[nodiscard]] auto NewBrotliDecoder() -> violet::experimental::ptr::Unique<Codec>;
#endif

} // namespace violet::io::experimental::compress
