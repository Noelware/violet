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

#include <violet/IO/Experimental/BufferedInputStream.h>

using namespace violet::experimental;

namespace violet::io::experimental {
namespace {

auto unread(const Bytes& buf, UInt pos) noexcept -> Span<const UInt8>
{
    const auto all = buf.AsSpan();
    return {reinterpret_cast<const UInt8*>(all.data()) + pos, all.size() - pos};
}

} // namespace

BufferedInputStream::~BufferedInputStream() = default;

auto BufferedInputStream::Read(Span<UInt8> buf) -> Result<UInt>
{
    this->n_lastNext = 0;
    if (buf.empty()) {
        return 0;
    }

    if (this->n_pos == this->n_buf.Size() && buf.size() >= this->n_capacity) {
        VIOLET_TRY(const auto consumed, this->n_source->Read(buf));
        this->n_consumed += consumed;

        return consumed;
    }

    if (this->n_pos == this->n_buf.Size()) {
        VIOLET_TRY_VOID(this->refill());
    }

    const auto available = this->Buffer();
    const auto size = std::min(buf.size(), available.size());
    if (size > 0) {
        ::memcpy(buf.data(), available.data(), size);
    }

    this->n_pos += size;
    this->n_consumed += size;

    return size;
}

auto BufferedInputStream::Skip(UInt64 count) -> Result<UInt64>
{
    this->n_lastNext = 0;

    const UInt64 buffered = std::min(count, this->n_buf.Size() - this->n_pos);
    this->n_pos += static_cast<UInt>(buffered);
    this->n_consumed += buffered;

    if (buffered == count) {
        return count;
    }

    VIOLET_TRY(const auto skipped, this->n_source->Skip(count - buffered));
    this->n_consumed += skipped;

    return buffered + skipped;
}

auto BufferedInputStream::Next() -> Result<Span<const UInt8>>
{
    if (this->n_pos == this->n_buf.Size()) {
        VIOLET_TRY_VOID(this->refill());
    }

    const auto chunk = this->Buffer();
    this->n_pos = this->n_buf.Size();
    this->n_lastNext = chunk.size();
    this->n_consumed += chunk.size();

    return chunk;
}

auto BufferedInputStream::NextOwned(UInt max) -> Result<Buf>
{
    this->n_lastNext = 0;
    if (this->n_pos == this->n_buf.Size()) {
        VIOLET_TRY_VOID(this->refill());
    }

    const UInt take = std::min(max, this->n_buf.Size() - this->n_pos);
    if (take == 0) {
        return Buf{};
    }

    this->n_buf.Advance(this->n_pos);
    this->n_pos = 0;
    this->n_consumed += take;

    return this->n_buf.SplitTo(take).Freeze();
}

void BufferedInputStream::Backup(UInt count)
{
    VIOLET_ASSERT(count <= this->n_lastNext, "`Backup()` past the chunk from the last `Next()`");

    this->n_pos -= count;
    this->n_consumed -= count;
    this->n_lastNext = 0;
}

auto BufferedInputStream::Seek(SeekFrom pos) -> Result<UInt64>
{
    auto* seekable = dynamic_cast<Seekable*>(&*this->n_source);
    if (seekable == nullptr) {
        return Err(VIOLET_IO_ERROR(Unsupported, "buffered stream source isn't seekable"));
    }

    if (pos.From == SeekFrom::Whence::Current) {
        pos.Offset -= static_cast<Int64>(this->n_buf.Size() - this->n_pos);
    }

    VIOLET_TRY(const auto position, seekable->Seek(pos));

    this->n_buf.Clear();
    this->n_pos = 0;
    this->n_lastNext = 0;
    this->n_consumed = position;

    return position;
}

auto BufferedInputStream::Buffer() const noexcept -> Span<const UInt8>
{
    return unread(this->n_buf, this->n_pos);
}

auto BufferedInputStream::refill() -> Result<void>
{
    this->n_buf.Clear();
    this->n_pos = 0;
    this->n_buf.Reserve(this->n_capacity);

    const Span<UInt8> spare(
        reinterpret_cast<UInt8*>(this->n_buf.SpareData()), std::min(this->n_buf.Spare(), this->n_capacity));

    VIOLET_TRY(const auto bytes, this->n_source->Read(spare));
    this->n_buf.AssumeInit(Unsafe{"`Read()` initialized the first N `bytes` of spare capacity"}, bytes);

    return {};
}

} // namespace violet::io::experimental
