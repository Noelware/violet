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

#if VIOLET_FEATURE(IO_COMPRESSION_BROTLI)

#include <brotli/decode.h>
#include <brotli/encode.h>

using namespace violet::experimental;

namespace violet::io::experimental::compress {
namespace {

struct Encoder final: public Codec {
    VIOLET_DISALLOW_COPY_AND_MOVE(Encoder);

    VIOLET_EXPLICIT Encoder(BrotliEncoderOptions options)
        : n_options(options)
        , n_state(::BrotliEncoderCreateInstance(nullptr, nullptr, nullptr))
    {
        this->setParams();
    }

    ~Encoder() override
    {
        ::BrotliEncoderDestroyInstance(this->n_state);
    }

    [[nodiscard]]
    auto Name() const noexcept -> Str override
    {
        return "brotli/encoder";
    }

    auto Step(Span<const UInt8> in, Span<UInt8> out, codec::Mode mode) -> Result<codec::Step> override
    {
        auto availIn = in.size();
        const auto* nextIn = in.data();
        auto availOut = out.size();
        auto* nextOut = out.data();

        BrotliEncoderOperation op = BROTLI_OPERATION_PROCESS;
        if (mode == codec::Mode::Finish) {
            op = BROTLI_OPERATION_FINISH;
        } else if (mode == codec::Mode::Flush) {
            op = BROTLI_OPERATION_FLUSH;
        }

        if (::BrotliEncoderCompressStream(
                /*state=*/this->n_state,
                /*op=*/op,
                /*available_in=*/&availIn,
                /*next_in=*/&nextIn,
                /*available_out=*/&availOut,
                /*next_out=*/&nextOut,
                /*total_out=*/nullptr)
            == BROTLI_FALSE) {
            return Err(VIOLET_IO_ERROR(InvalidData, "brotli: compression failed"));
        }

        const bool settled = availIn == 0 && ::BrotliEncoderHasMoreOutput(this->n_state) == BROTLI_FALSE;
        const bool done = (mode == codec::Mode::Finish && ::BrotliEncoderIsFinished(this->n_state) == BROTLI_TRUE)
            || (mode == codec::Mode::Flush && settled);

        return codec::Step{
            .Consumed = in.size() - availIn,
            .Produced = out.size() - availOut,
            .Done = done,
        };
    }

    void Reset() override
    {
        ::BrotliEncoderDestroyInstance(this->n_state);

        this->n_state = ::BrotliEncoderCreateInstance(nullptr, nullptr, nullptr);
        this->setParams();
    }

private:
    BrotliEncoderOptions n_options;
    BrotliEncoderState* n_state = nullptr;

    void setParams()
    {
        ::BrotliEncoderSetParameter(this->n_state, BROTLI_PARAM_QUALITY, this->n_options.Quality);
        ::BrotliEncoderSetParameter(this->n_state, BROTLI_PARAM_LGWIN, this->n_options.WindowLog);
    }
};

struct Decoder final: public Codec {
    VIOLET_DISALLOW_COPY_AND_MOVE(Decoder);
    VIOLET_IMPLICIT Decoder()
        : n_state(::BrotliDecoderCreateInstance(nullptr, nullptr, nullptr))
    {
    }

    ~Decoder() override
    {
        ::BrotliDecoderDestroyInstance(this->n_state);
    }

    [[nodiscard]]
    auto Name() const noexcept -> Str override
    {
        return "brotli/decoder";
    }

    auto Step(Span<const UInt8> in, Span<UInt8> out, codec::Mode) -> Result<codec::Step> override
    {
        auto availIn = in.size();
        const auto* nextIn = in.data();
        auto availOut = out.size();
        auto* nextOut = out.data();

        const auto rc = ::BrotliDecoderDecompressStream(
            /*state=*/this->n_state,
            /*available_in=*/&availIn,
            /*next_in=*/&nextIn,
            /*available_out=*/&availOut,
            /*next_out=*/&nextOut,
            /*total_out=*/nullptr);

        if (rc == BROTLI_DECODER_RESULT_ERROR) {
            return Err(VIOLET_IO_ERROR(InvalidData,
                std::format("brotli: {}", ::BrotliDecoderErrorString(::BrotliDecoderGetErrorCode(this->n_state)))));
        }

        return codec::Step{
            .Consumed = in.size() - availIn,
            .Produced = out.size() - availOut,
            .Done = rc == BROTLI_DECODER_RESULT_SUCCESS,
        };
    }

    void Reset() override
    {
        ::BrotliDecoderDestroyInstance(this->n_state);
        this->n_state = ::BrotliDecoderCreateInstance(nullptr, nullptr, nullptr);
    }

private:
    BrotliDecoderState* n_state;
};

} // namespace

auto NewBrotliEncoder(BrotliEncoderOptions options) -> ptr::Unique<Codec>
{
    return ptr::Unique<Codec>::New<Encoder>(options);
}

auto NewBrotliDecoder() -> ptr::Unique<Codec>
{
    return ptr::Unique<Codec>::New<Decoder>();
}

} // namespace violet::io::experimental::compress
#endif
