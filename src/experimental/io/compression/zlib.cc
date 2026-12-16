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

#include <violet/IO/Experimental/Compression.h>

#if VIOLET_FEATURE(IO_COMPRESSION_ZLIB)
#include <zlib.h>

#include <algorithm>
#include <climits>

using namespace violet::experimental;

namespace violet::io::experimental::compress {
namespace {

auto windowBits(DeflateFormat format) -> int
{
    switch (format) {
    case DeflateFormat::Gzip:
        return MAX_WBITS + 16;

    case DeflateFormat::Zlib:
        return MAX_WBITS;

    case DeflateFormat::Raw:
        return -MAX_WBITS;

    case DeflateFormat::Auto:
        return MAX_WBITS + 32;
    }

    return MAX_WBITS;
}

auto zlibError(const z_stream& stream, Int32 code) -> Error
{
    return VIOLET_IO_ERROR(InvalidData, std::format("zlib: {}", stream.msg != nullptr ? stream.msg : zError(code)));
}

auto clamp(UInt size) -> uInt
{
    return static_cast<uInt>(std::min<UInt>(size, UINT_MAX));
}

struct Encoder final: public Codec {
    VIOLET_DISALLOW_COPY_AND_MOVE(Encoder);
    VIOLET_EXPLICIT Encoder(ZlibEncoderOptions options)
        : n_format(options.Format)
    {
        VIOLET_ASSERT(options.Format != DeflateFormat::Auto, "DeflateFormat::Auto is only for decoders");
        this->n_init = ::deflateInit2(
            &this->n_stream, options.Level, Z_DEFLATED, windowBits(options.Format), 8, Z_DEFAULT_STRATEGY);
    }

    ~Encoder() override
    {
        if (this->n_init == Z_OK) {
            ::deflateEnd(&this->n_stream);
        }
    }

    [[nodiscard]]
    auto Name() const noexcept -> Str override
    {
        return this->n_format == DeflateFormat::Gzip ? "gzip/encoder" : "deflate/encoder";
    }

    auto Step(Span<const UInt8> in, Span<UInt8> out, codec::Mode mode) -> Result<codec::Step> override
    {
        if (this->n_init != Z_OK) {
            return Err(zlibError(this->n_stream, this->n_init));
        }

        auto& zst = this->n_stream;

        // NOLINTNEXTLINE(cppcoreguidelines-pro-type-const-cast): zlib's API isn't const-correct
        zst.next_in = const_cast<Bytef*>(in.data());
        zst.avail_in = clamp(in.size());
        zst.next_out = out.data();
        zst.avail_out = clamp(out.size());

        uInt inBefore = zst.avail_in;
        const uInt outBefore = zst.avail_out;

        Int32 flush = Z_NO_FLUSH;
        if (mode == codec::Mode::Finish) {
            flush = Z_FINISH;
        } else if (mode == codec::Mode::Flush) {
            flush = Z_SYNC_FLUSH;
        }

        const auto rc = ::deflate(&zst, flush);
        if (rc == Z_STREAM_ERROR) {
            return Err(zlibError(zst, rc));
        }

        const auto done = (mode == codec::Mode::Finish && rc == Z_STREAM_END)
            || (mode == codec::Mode::Flush && zst.avail_out != 0 && zst.avail_in == 0);

        return codec::Step{
            .Consumed = inBefore - zst.avail_in,
            .Produced = outBefore - zst.avail_out,
            .Done = done,
        };
    }

    void Reset() override
    {
        ::deflateReset(&this->n_stream);
    }

private:
    z_stream n_stream{};
    DeflateFormat n_format;
    Int32 n_init = Z_OK;
};

struct Decoder final: public Codec {
    VIOLET_DISALLOW_COPY_AND_MOVE(Decoder);
    VIOLET_EXPLICIT Decoder(DeflateFormat format)
        : n_format(format)
    {
        this->n_init = ::inflateInit2(&this->n_stream, windowBits(format));
    }

    ~Decoder() override
    {
        if (this->n_init == Z_OK) {
            ::inflateEnd(&this->n_stream);
        }
    }

    [[nodiscard]]
    auto Name() const noexcept -> Str override
    {
        return this->n_format == DeflateFormat::Gzip ? "gzip/decoder" : "deflate/decoder";
    }

    auto Step(Span<const UInt8> in, Span<UInt8> out, codec::Mode) -> Result<codec::Step> override
    {
        if (this->n_init != Z_OK) {
            return Err(zlibError(this->n_stream, this->n_init));
        }

        auto& zst = this->n_stream;

        // NOLINTNEXTLINE(cppcoreguidelines-pro-type-const-cast): zlib's API isn't const-correct
        zst.next_in = const_cast<Bytef*>(in.data());
        zst.avail_in = clamp(in.size());
        zst.next_out = out.data();
        zst.avail_out = clamp(out.size());

        uInt inBefore = zst.avail_in;
        const uInt outBefore = zst.avail_out;

        const auto rc = ::inflate(&zst, Z_NO_FLUSH);
        if (rc == Z_NEED_DICT || rc == Z_DATA_ERROR || rc == Z_MEM_ERROR || rc == Z_STREAM_ERROR) {
            return Err(zlibError(zst, rc));
        }

        return codec::Step{
            .Consumed = inBefore - zst.avail_in,
            .Produced = outBefore - zst.avail_out,
            .Done = rc == Z_STREAM_END,
        };
    }

    void Reset() override
    {
        ::inflateReset(&this->n_stream);
    }

private:
    z_stream n_stream{};
    DeflateFormat n_format;
    Int32 n_init = Z_OK;
};

} // namespace

auto NewDeflateEncoder(ZlibEncoderOptions options) -> violet::experimental::ptr::Unique<Codec>
{
    return ptr::Unique<Codec>::New<Encoder>(options);
}

auto NewDeflateDecoder(DeflateFormat format) -> violet::experimental::ptr::Unique<Codec>
{
    return ptr::Unique<Codec>::New<Decoder>(format);
}

auto NewGzipEncoder(Int32 level) -> violet::experimental::ptr::Unique<Codec>
{
    return NewDeflateEncoder({.Format = DeflateFormat::Gzip, .Level = level});
}

auto NewGzipDecoder() -> violet::experimental::ptr::Unique<Codec>
{
    return NewDeflateDecoder(DeflateFormat::Gzip);
}

} // namespace violet::io::experimental::compress
#endif
