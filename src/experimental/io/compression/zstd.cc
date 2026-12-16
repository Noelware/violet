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

#if VIOLET_FEATURE(IO_COMPRESSION_ZSTD)
#include <zstd.h>

using namespace violet::experimental;

namespace violet::io::experimental::compress {
namespace {

auto toZstdError(UInt code) -> Error
{
    return VIOLET_IO_ERROR(InvalidData, std::format("zstd: {}", ::ZSTD_getErrorName(code)));
}

struct Encoder final: public compress::Codec {
    VIOLET_DISALLOW_COPY_AND_MOVE(Encoder);

    VIOLET_EXPLICIT Encoder(ZstdEncoderOptions options)
        : n_context(::ZSTD_createCCtx())
        , n_options(options)
    {
        this->configure();
    }

    ~Encoder() override
    {
        ::ZSTD_freeCCtx(this->n_context);
    }

    [[nodiscard]]
    auto Name() const noexcept -> Str override
    {
        return "zstd/encoder";
    }

    auto Step(Span<const UInt8> in, Span<UInt8> out, compress::codec::Mode mode)
        -> Result<compress::codec::Step> override
    {
        if (this->n_setupError != 0) {
            return Err(toZstdError(this->n_setupError));
        }

        ZSTD_inBuffer input{
            .src = in.data(),
            .size = in.size(),
            .pos = 0,
        };

        ZSTD_outBuffer output{
            .dst = out.data(),
            .size = out.size(),
            .pos = 0,
        };

        ZSTD_EndDirective directive{};
        if (mode == compress::codec::Mode::Finish) {
            directive = ZSTD_e_end;
        } else if (mode == compress::codec::Mode::Flush) {
            directive = ZSTD_e_flush;
        } else {
            directive = ZSTD_e_continue;
        }

        const auto remaining = ::ZSTD_compressStream2(this->n_context, &output, &input, directive);
        if (::ZSTD_isError(remaining) != 0U) {
            return Err(toZstdError(remaining));
        }

        return compress::codec::Step{
            .Consumed = input.pos,
            .Produced = output.pos,
            .Done = mode != compress::codec::Mode::Run && remaining == 0,
        };
    }

    void Reset() override
    {
        ::ZSTD_CCtx_reset(this->n_context, ZSTD_reset_session_only);
    }

private:
    void configure()
    {
        const auto set = [&](ZSTD_cParameter param, Int32 value) -> void {
            if (this->n_setupError == 0) {
                if (const auto rc = ::ZSTD_CCtx_setParameter(this->n_context, param, value); ZSTD_isError(rc) != 0U) {
                    this->n_setupError = rc;
                }
            }
        };

        set(ZSTD_c_compressionLevel, this->n_options.Level);
        set(ZSTD_c_checksumFlag, this->n_options.Checksum ? 1 : 0);
        if (this->n_options.WindowLog != 0) {
            set(ZSTD_c_windowLog, static_cast<Int32>(this->n_options.WindowLog));
        }

        if (this->n_options.Workers != 0) {
            set(ZSTD_c_nbWorkers, static_cast<Int32>(this->n_options.Workers));
        }
    }

    ZSTD_CCtx* n_context;
    compress::ZstdEncoderOptions n_options;
    UInt n_setupError = 0;
};

struct Decoder final: public compress::Codec {
    VIOLET_DISALLOW_COPY_AND_MOVE(Decoder);

    VIOLET_EXPLICIT Decoder(ZstdDecoderOptions options)
        : n_context(::ZSTD_createDCtx())
    {
        if (const auto rc
            = ::ZSTD_DCtx_setParameter(this->n_context, ZSTD_d_windowLogMax, static_cast<Int32>(options.WindowLogMax));
            ::ZSTD_isError(rc) != 0U) {
            this->n_setupError = rc;
        }
    }

    ~Decoder() override
    {
        ::ZSTD_freeDCtx(this->n_context);
    }

    [[nodiscard]]
    auto Name() const noexcept -> Str override
    {
        return "zstd/decoder";
    }

    auto Step(Span<const UInt8> in, Span<UInt8> out, compress::codec::Mode) -> Result<compress::codec::Step> override
    {
        if (this->n_setupError != 0) {
            return Err(toZstdError(this->n_setupError));
        }

        ZSTD_inBuffer input{
            .src = in.data(),
            .size = in.size(),
            .pos = 0,
        };

        ZSTD_outBuffer output{
            .dst = out.data(),
            .size = out.size(),
            .pos = 0,
        };

        const auto hint = ::ZSTD_decompressStream(this->n_context, &output, &input);
        if (::ZSTD_isError(hint) != 0U) {
            return Err(toZstdError(hint));
        }

        return compress::codec::Step{
            .Consumed = input.pos,
            .Produced = output.pos,
            .Done = hint == 0,
        };
    }

    void Reset() override
    {
        ::ZSTD_DCtx_reset(this->n_context, ZSTD_reset_session_only);
    }

private:
    ZSTD_DCtx* n_context;
    UInt n_setupError = 0;
};

} // namespace

auto NewZstdEncoder(ZstdEncoderOptions options) -> ptr::Unique<compress::Codec>
{
    return ptr::Unique<compress::Codec>::New<Encoder>(options);
}

auto NewZstdDecoder(ZstdDecoderOptions options) -> ptr::Unique<compress::Codec>
{
    return ptr::Unique<compress::Codec>::New<Decoder>(options);
}

} // namespace violet::io::experimental::compress

#endif
