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

#include <violet/IO/Experimental/IO.h>

#include <cstring>
#include <functional>

using namespace violet::experimental;

namespace violet::io::experimental {
namespace {

constexpr UInt kCopyBufferSize = 8192;

auto interrupted(const Error& error) noexcept -> bool
{
    return error.Kind() == ErrorKind::Interrupted;
}

auto readOnce(InputStream& in, Span<UInt8> buf) -> Result<UInt>
{
    while (true) {
        auto bytes = in.Read(buf);
        if (bytes.Err() && interrupted(bytes.Error())) {
            continue;
        }

        return bytes;
    }
}

auto getNextChunk(ZeroCopyInputStream& in) -> Result<Span<const UInt8>>
{
    while (true) {
        auto chunk = in.Next();
        if (chunk.Err() && interrupted(chunk.Error())) {
            continue;
        }

        return chunk;
    }
}

auto getNextSpace(ZeroCopyOutputStream& out) -> Result<Span<UInt8>>
{
    while (true) {
        auto space = out.Next();
        if (space.Err() && interrupted(space.Error())) {
            continue;
        }

        return space;
    }
}

template<typename Sink>
auto readUntil(ZeroCopyInputStream& in, UInt8 delim, Sink sink) -> Result<UInt>
{
    UInt consumed = 0;
    while (true) {
        VIOLET_TRY(const auto chunk, getNextChunk(in));
        if (chunk.empty()) {
            return consumed;
        }

        const auto* hit = static_cast<const UInt8*>(::memchr(chunk.data(), delim, chunk.size()));
        if (hit == nullptr) {
            std::invoke(sink, chunk);
            consumed += chunk.size();

            continue;
        }

        const auto take = static_cast<UInt>(hit - chunk.data()) + 1;
        std::invoke(sink, chunk.first(take));
        if (take < chunk.size()) {
            in.Backup(chunk.size() - take);
        }

        return consumed + take;
    }
}

template<typename Out>
auto copyChunks(ZeroCopyInputStream& in, Out& out) -> Result<UInt64>
{
    UInt64 total = 0;
    while (true) {
        VIOLET_TRY(const auto chunk, getNextChunk(in));
        if (chunk.empty()) {
            return total;
        }

        VIOLET_TRY_VOID(WriteAll(out, chunk));
        total += chunk.size();
    }
}

} // namespace

auto Read(InputStream& in, Bytes& bytes, UInt hintSize) -> Result<UInt>
{
    if (bytes.Spare() == 0) {
        bytes.Reserve(std::max<UInt>(hintSize, 1));
    }

    VIOLET_TRY(const auto data, readOnce(in, {reinterpret_cast<UInt8*>(bytes.SpareData()), bytes.Spare()}));
    bytes.AssumeInit(Unsafe{"`Read()` initialized the first N bytes of spare capacity"}, data);

    return data;
}

auto ReadExact(InputStream& in, Span<UInt8> buf) -> Result<void>
{
    while (!buf.empty()) {
        VIOLET_TRY(const auto bytes, readOnce(in, buf));
        if (bytes == 0) {
            return Err(VIOLET_IO_ERROR(UnexpectedEof, "stream ended before buffer was filled"));
        }

        buf = buf.subspan(bytes);
    }

    return {};
}

auto ReadUntil(ZeroCopyInputStream& in, UInt8 delim) -> Result<violet::experimental::Pair<UInt, Vec<UInt8>>>
{
    Vec<UInt8> bytes;
    VIOLET_TRY(const auto consumed, readUntil(in, delim, [&](Span<const UInt8> part) -> void {
        bytes.insert(bytes.end(), part.begin(), part.end());
    }));

    return violet::experimental::Pair(consumed, VIOLET_MOVE(bytes));
}

auto ReadToEnd(InputStream& in) -> Result<Vec<UInt8>>
{
    Vec<UInt8> bytes;
    Array<UInt8, kCopyBufferSize> scratch;

    while (true) {
        VIOLET_TRY(const auto num, readOnce(in, scratch));
        if (num == 0) {
            return bytes;
        }

        bytes.insert(bytes.end(), scratch.begin(), scratch.begin() + num);
    }
}

auto ReadToString(InputStream& in) -> Result<String>
{
    return ReadToEnd(in).Map([](auto it) -> String { return {it.begin(), it.end()}; });
}

auto WriteAll(OutputStream& out, Span<const UInt8> buf) -> Result<void>
{
    while (!buf.empty()) {
        auto bytes = out.Write(buf);
        if (bytes.Err()) {
            if (interrupted(bytes.Error())) {
                continue;
            }

            return Err(VIOLET_MOVE(bytes).Error());
        }

        if (*bytes == 0) {
            return Err(VIOLET_IO_ERROR(WriteZero, "stream accepted 0 bytes"));
        }

        buf = buf.subspan(bytes.Value());
    }

    return {};
}

auto WriteAll(OutputStream& out, Str text) -> Result<void>
{
    return WriteAll(out, Slice{text}.AsSpan());
}

auto WriteAll(OutputStream& out, const violet::experimental::Buf& buf) -> Result<void>
{
    return WriteAll(out, Slice{buf}.AsSpan());
}

auto WriteAll(ZeroCopyOutputStream& out, Span<const UInt8> data) -> Result<void>
{
    while (!data.empty()) {
        VIOLET_TRY(const auto space, getNextSpace(out));
        if (space.empty()) {
            return Err(VIOLET_IO_ERROR(WriteZero, "stream lent an empty buffer"));
        }

        const auto take = std::min(space.size(), data.size());
        ::memcpy(space.data(), data.data(), take);
        if (take < space.size()) {
            out.Backup(space.size() - take);
        }

        data = data.subspan(take);
    }

    return {};
}

namespace internals {

auto CopyZeroToZero(ZeroCopyInputStream& in, ZeroCopyOutputStream& out) -> Result<UInt64>
{
    return copyChunks(in, out);
}

auto CopyZeroToStream(ZeroCopyInputStream& in, OutputStream& out) -> Result<UInt64>
{
    return copyChunks(in, out);
}

auto CopyStreamToZero(InputStream& in, ZeroCopyOutputStream& out) -> Result<UInt64>
{
    UInt64 total = 0;
    while (true) {
        VIOLET_TRY(const auto space, getNextSpace(out));
        if (space.empty()) {
            return Err(VIOLET_IO_ERROR(WriteZero, "stream lent an empty buffer"));
        }

        auto read = readOnce(in, space);
        if (read.Err()) {
            out.Backup(space.size());
            return Err(VIOLET_MOVE(read).Error());
        }

        if (*read < space.size()) {
            out.Backup(space.size() - *read);
        }

        if (*read == 0) {
            return total;
        }

        total += read.Value();
    }
}

auto CopyStreamToStream(InputStream& in, OutputStream& out) -> Result<UInt64>
{
    Array<UInt8, kCopyBufferSize> scratch;
    UInt64 total = 0;

    while (true) {
        VIOLET_TRY(const auto read, readOnce(in, scratch));
        if (read == 0) {
            return total;
        }

        VIOLET_TRY_VOID(WriteAll(out, Span<const UInt8>{scratch.data(), read}));
        total += read;
    }
}

} // namespace internals

auto ReadLine(ZeroCopyInputStream& in) -> Result<violet::experimental::Pair<UInt, Buf>>
{
    Bytes line;
    VIOLET_TRY(const auto consumed,
        readUntil(in, '\n', [&](Span<const UInt8> part) -> void { line.Extend(std::as_bytes(part)); }));

    auto size = line.Size();
    const auto data = line.AsSpan();
    const auto endsWith = [&](char ch) -> bool { return size > 0 && std::to_integer<char>(data[size - 1]) == ch; };

    if (endsWith('\n')) {
        size--;
        if (endsWith('\r')) {
            size--;
        }
    }

    line.Truncate(size);
    return violet::experimental::Pair(consumed, VIOLET_MOVE(line).Freeze());
}

auto Lines::Next() -> Optional<Item>
{
    if (this->n_done) {
        return Nothing;
    }

    auto line = ReadLine(*this->n_src);
    if (line.Err()) {
        this->n_done = true;
        return Item(Err(VIOLET_MOVE(line).Error()));
    }

    if (line->First == 0) {
        this->n_done = true;
        return Nothing;
    }

    return Item(VIOLET_MOVE(line->Second));
}

} // namespace violet::io::experimental
