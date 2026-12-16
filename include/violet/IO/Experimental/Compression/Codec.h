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
//! # 🌺💜 `violet/IO/Experimental/Compression/Codec.h`
//! The streaming interface that every compression and decompression algorithm implements.
//!
//! A [`Codec`] is a state machine that turns input bytes into output bytes, one [`Step`] at a
//! time, using buffers the caller provides. It does no I/O and no allocation of its own
//! output. That keeps it usable by stream adapters, by code that compresses into a fixed
//! buffer, and by async code, all with the same implementation.

#pragma once

#include <violet/IO/Experimental/Error.h>

namespace violet::io::experimental::compress {
namespace codec {

/// Tells [`Codec::Step`] what the caller expects from this call.
enum struct Mode : UInt8 {
    /// More input will follow. The codec can hold on to data internally to compress it
    /// better, so it may produce little or no output for a while.
    Run,

    /// Write everything consumed so far to the output, so a reader on the other end can
    /// decode it, while leaving the stream open for more input.
    ///
    /// Keep calling [`Codec::Step`] with `Flush` until [`Step::Done`] is **true**. Flushing
    /// often makes compression worse.
    Flush,

    /// No more input will follow. Write everything that is left, including any trailer or
    /// checksum, and end the stream.
    ///
    /// Keep calling [`Codec::Step`] with `Finish` until [`Step::Done`] is **true**. After
    /// that, the codec must be [`Reset`](Codec::Reset) before it can be used again.
    Finish
};

/// The result of one [`Codec::Step`] call.
struct Step final {
    /// How many bytes were taken from the front of `in`. The caller drops these before the
    /// next call; anything after them must be passed in again.
    UInt Consumed = 0;

    /// How many bytes were written to the front of `out`.
    UInt Produced = 0;

    /// **true** once the requested work is complete:
    ///
    /// * with [`Mode::Flush`], every byte consumed so far has been written out;
    /// * with [`Mode::Finish`], the stream has ended and all output has been written;
    /// * when decoding, the end of the compressed stream was reached, in any mode.
    ///
    /// Always **false** for an encoder in [`Mode::Run`].
    bool Done = false;
};

} // namespace codec

/// A streaming compressor or decompressor.
///
/// Each call to [`Step`] reads some bytes from `in`, writes some bytes to `out`, and reports
/// how much of each it used. The caller then advances both buffers and calls again. A codec
/// keeps whatever state it needs between calls, such as a compression window, buffered
/// output, or a partial header, so the input can be split into any number of pieces of any
/// size.
///
/// Encoders and decoders use the same interface. For a decoder, `in` is compressed data and
/// `out` receives the decompressed bytes. [`codec::Mode::Finish`] tells it that no more
/// compressed data is coming.
///
/// ## Implementing
/// * A call where `in` (or buffered state) has data and `out` has space must make progress:
///   consume or produce at least one byte, or set [`codec::Step::Done`]. Callers rely on
///   this so their loops can't spin forever.
/// * Never write past `out.size()`. If `out` is too small, produce what fits and keep the
///   rest for the next call.
/// * Corrupt or unsupported input fails with [`ErrorKind::InvalidData`]. A decoder given
///   [`codec::Mode::Finish`] before its stream is complete fails with
///   [`ErrorKind::UnexpectedEof`].
/// * After an error the codec's state is unspecified until [`Reset`] is called.
/// * A codec isn't thread-safe.
///
/// ## Example
/// ```cpp
/// #include <violet/IO/Experimental/Compression/Codec.h>
/// #include <violet/IO/Experimental/OutputStream.h>
///
/// using namespace violet::io::experimental;
///
/// // Compresses all of `input` with `enc` and writes the result to `sink`.
/// auto CompressAll(compress::Codec& enc, violet::Span<const violet::UInt8> input, OutputStream& sink)
///     -> Result<void>
/// {
///     Array<UInt8, 4096> scratch{};
///     while (true) {
///         VIOLET_TRY(const auto step, enc.Step(input, scratch, compress::codec::Mode::Finish));
///         input = input.subspan(step.Consumed);
///
///         auto produced = violet::Span<const violet::UInt8>(scratch).first(step.Produced);
///         while (!produced.empty()) {
///             VIOLET_TRY(const auto bytes, sink.Write(produced));
///             produced = produced.subspan(bytes);
///         }
///
///         if (step.Done) {
///             return {};
///         }
///     }
/// }
/// ```
struct Codec {
    virtual ~Codec() = default;

    /// The codec name, usually for diagnostics.
    [[nodiscard]]
    virtual auto Name() const noexcept -> Str = 0;

    /// Processes as much of `in` as fits into `out`.
    ///
    /// Returns how many bytes of `in` were consumed, how many bytes of `out` were filled,
    /// and whether the work requested by `mode` is complete. See [`codec::Step`].
    ///
    /// Both counts can be `0` on a successful call. For example, an encoder in
    /// [`codec::Mode::Run`] can take input without producing output yet. If `out` is full,
    /// the call can consume nothing until the caller frees up space.
    ///
    /// @param in   input bytes; may be empty, for instance while draining a flush or finish.
    /// @param out  space to write output into.
    /// @param mode whether more input will follow; see [`codec::Mode`].
    /// @throws ErrorKind::InvalidData   if the input is corrupt or uses an unsupported feature.
    /// @throws ErrorKind::UnexpectedEof if a decoder is finished before its stream is complete.
    [[nodiscard]]
    virtual auto Step(Span<const UInt8> in, Span<UInt8> out, codec::Mode mode) -> Result<codec::Step> = 0;

    /// Throws away all state and makes the codec ready to start a new stream.
    ///
    /// Settings chosen at construction, such as the compression level or a dictionary, are
    /// kept. Call this after [`codec::Mode::Finish`] completes, or after an error, to reuse
    /// the codec instead of building a new one.
    virtual void Reset() = 0;

protected:
    VIOLET_IMPLICIT_COPY_AND_MOVE(Codec);
    VIOLET_IMPLICIT Codec() = default;
};

} // namespace violet::io::experimental::compress
