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

#include <violet/IO/Experimental/ZeroCopyInputStream.h>

using namespace violet::experimental;

namespace violet::io::experimental {
namespace {

auto interrupted(const Error& error) noexcept -> bool
{
    return error.Kind() == ErrorKind::Interrupted;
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

} // namespace

auto ZeroCopyInputStream::Skip(UInt64 count) -> Result<UInt64>
{
    UInt64 skipped = 0;
    while (skipped < count) {
        VIOLET_TRY(const auto chunk, getNextChunk(*this));
        if (chunk.empty()) {
            break;
        }

        const auto take = std::min<UInt64>(chunk.size(), count - skipped);
        if (take < chunk.size()) {
            this->Backup(chunk.size() - static_cast<UInt>(take));
        }

        skipped += take;
    }

    return skipped;
}

auto ZeroCopyInputStream::NextOwned(UInt max) -> Result<Buf>
{
    VIOLET_TRY(const auto chunk, getNextChunk(*this));
    const auto take = std::min(max, chunk.size());
    if (take < chunk.size()) {
        this->Backup(chunk.size() - take);
    }

    return Buf::CopyFrom(std::as_bytes(chunk.first(take)));
}

} // namespace violet::io::experimental
