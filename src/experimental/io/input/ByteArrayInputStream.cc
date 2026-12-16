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

#include <violet/IO/Experimental/Input/ByteArrayInputStream.h>

using namespace violet::experimental;

namespace violet::io::experimental {
namespace {

/// Resolves `pos` for a stream of `length` bytes positioned at `current`.
auto resolve(SeekFrom pos, UInt64 current, UInt64 length) -> io::Result<UInt64>
{
    Int64 base = 0;
    switch (pos.From) {
    case SeekFrom::Whence::Start:
        return static_cast<UInt64>(pos.Offset);

    case SeekFrom::Whence::Current:
        base = static_cast<Int64>(current);
        break;

    case SeekFrom::Whence::End:
        base = static_cast<Int64>(length);
        break;
    }

    if (pos.Offset < 0 && -pos.Offset > base) {
        return Err(io::Error(io::ErrorKind::InvalidInput, "invalid seek to a negative position"));
    }

    return static_cast<UInt64>(base + pos.Offset);
}

} // namespace

auto ByteArrayInputStream::Read(Span<UInt8> buf) -> Result<UInt>
{
    this->n_lastNext = 0;
    const auto available = this->Remaining();
    const UInt bytes = std::min(available.size(), buf.size());
    if (bytes > 0) {
        ::memcpy(buf.data(), available.data(), bytes);
    }

    this->n_pos += bytes;
    return bytes;
}

auto ByteArrayInputStream::Next() -> Result<Span<const UInt8>>
{
    const auto available = this->Remaining();
    const auto chunk = available.first(std::min(available.size(), this->n_blockSize));
    this->n_pos += chunk.size();
    this->n_lastNext = chunk.size();
    return chunk;
}

void ByteArrayInputStream::Backup(UInt count)
{
    VIOLET_ASSERT(count <= this->n_lastNext, "BackUp() past the chunk from the last Next()");
    this->n_pos -= count;
    this->n_lastNext = 0;
}

auto ByteArrayInputStream::Skip(UInt64 count) -> Result<UInt64>
{
    this->n_lastNext = 0;
    const UInt skip = static_cast<UInt>(std::min<UInt64>(count, this->Remaining().size()));
    this->n_pos += skip;
    return skip;
}

auto ByteArrayInputStream::Seek(SeekFrom pos) -> Result<UInt64>
{
    this->n_lastNext = 0;
    VIOLET_TRY(this->n_pos, resolve(pos, this->n_pos, this->n_data.size()));
    return this->n_pos;
}

} // namespace violet::io::experimental
