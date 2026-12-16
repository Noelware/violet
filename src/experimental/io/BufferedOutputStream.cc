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

#include <violet/IO/Experimental/BufferedOutputStream.h>

using namespace violet::experimental;

namespace violet::io::experimental {
namespace {

auto interrupted(const Error& error) noexcept -> bool
{
    return error.Kind() == ErrorKind::Interrupted;
}

} // namespace

auto BufferedOutputStream::Write(Span<const UInt8> buf) -> Result<UInt>
{
    this->n_lastNext = 0;
    if (buf.empty()) {
        return 0;
    }

    if (this->n_used + buf.size() > this->n_buf.size()) {
        VIOLET_TRY_VOID(this->writeBuffer());
    }

    if (buf.size() >= this->n_buf.size()) {
        VIOLET_TRY(const auto bytes, this->n_sink->Write(buf));

        this->n_written += bytes;
        return bytes;
    }

    const auto from = this->n_used;
    ::memcpy(this->n_buf.data() + this->n_used, buf.data(), buf.size());

    this->n_used += buf.size();
    this->n_written += buf.size();

    // The bytes are accepted either way; a failed line flush stays buffered and surfaces on `Flush()`.
    static_cast<void>(this->afterCommit(from));

    return buf.size();
}

auto BufferedOutputStream::WriteVectored(Span<const Slice> bufs) -> Result<UInt>
{
    UInt total = 0;
    for (const auto& buf: bufs) {
        total += buf.Size();
    }

    if (total == 0) {
        return 0;
    }

    if (this->n_used + total > this->n_buf.size()) {
        VIOLET_TRY_VOID(this->writeBuffer());
    }

    if (total >= this->n_buf.size()) {
        VIOLET_TRY(const auto bytes, this->n_sink->WriteVectored(bufs));

        this->n_written += bytes;
        return bytes;
    }

    const auto from = this->n_used;
    for (const auto& buf: bufs) {
        if (!buf.Empty()) {
            ::memcpy(this->n_buf.data() + this->n_used, buf.Data(), buf.Size());
            this->n_used += buf.Size();
        }
    }

    this->n_written += total;
    static_cast<void>(this->afterCommit(from));

    return total;
}

auto BufferedOutputStream::Next() -> Result<Span<UInt8>>
{
    if (this->n_used == this->n_buf.size()) {
        VIOLET_TRY_VOID(this->writeBuffer());
        if (this->n_used == this->n_buf.size()) {
            return Err(VIOLET_IO_ERROR(WriteZero, "stream accepted zero bytes"));
        }
    }

    const Span<UInt8> space(this->n_buf.data() + this->n_used, this->n_buf.size() - this->n_used);
    this->n_lastNext = space.size();
    this->n_used = this->n_buf.size();
    this->n_written += space.size();

    return space;
}

void BufferedOutputStream::Backup(UInt count)
{
    VIOLET_ASSERT(count <= this->n_lastNext, "BackUp() past the buffer from the last Next()");

    const auto from = this->n_used - this->n_lastNext;
    this->n_used -= count;
    this->n_written -= count;
    this->n_lastNext = 0;

    if (this->n_mode == FlushMode::Line) {
        static_cast<void>(this->afterCommit(from));
    }
}

auto BufferedOutputStream::Flush() -> Result<void>
{
    this->n_lastNext = 0;

    VIOLET_TRY_VOID(this->writeBuffer());
    return this->n_sink->Flush();
}

auto BufferedOutputStream::ByteCount() const noexcept -> UInt64
{
    return this->n_written;
}

auto BufferedOutputStream::writeBuffer() -> Result<void>
{
    UInt written = 0;
    Result<void> result{};

    while (written < this->n_used) {
        auto bytes = this->n_sink->Write({this->n_buf.data() + written, this->n_used - written});
        if (bytes.Err()) {
            if (interrupted(bytes.Error())) {
                continue;
            }

            result = Err(VIOLET_MOVE(bytes).Error());
            break;
        }

        if (*bytes == 0) {
            result = Err(VIOLET_IO_ERROR(WriteZero, "stream accepted zero bytes"));
            break;
        }

        written += bytes.Value();
    }

    ::memmove(this->n_buf.data(), this->n_buf.data() + written, this->n_used - written);
    this->n_used -= written;

    return result;
}

auto BufferedOutputStream::afterCommit(UInt from) -> Result<void>
{
    if (this->n_mode == FlushMode::Line) {
        UInt through = this->n_used;
        while (through > from && this->n_buf[through - 1] != '\n') {
            --through;
        }

        if (through > from) {
            const auto keep = this->n_used - through;
            this->n_used = through;

            auto result = this->writeBuffer();
            ::memmove(this->n_buf.data() + this->n_used, this->n_buf.data() + through, keep);
            this->n_used += keep;

            VIOLET_TRY_VOID(result);
            return this->n_sink->Flush();
        }
    }

    if (this->n_used == this->n_buf.size()) {
        return this->writeBuffer();
    }

    return {};
}

} // namespace violet::io::experimental
