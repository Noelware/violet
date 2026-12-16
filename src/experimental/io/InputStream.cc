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

#include <violet/IO/Experimental/InputStream.h>

namespace violet::io::experimental {
namespace {

auto interrupted(const Error& error) -> bool
{
    return error.Kind() == ErrorKind::Interrupted;
}

} // namespace

auto InputStream::Skip(UInt64 count) -> Result<UInt64>
{
    Array<UInt8, 4096> scratch;
    UInt64 skipped = 0;
    while (skipped < count) {
        const auto want = static_cast<UInt>(std::min<UInt64>(count - skipped, scratch.size()));
        auto bytes = this->Read({scratch.data(), want});
        if (bytes.Err()) {
            if (interrupted(bytes.Error())) {
                continue;
            }

            return Err(VIOLET_MOVE(bytes).Error());
        }

        if (*bytes == 0) {
            break;
        }

        skipped += bytes.Value();
    }

    return skipped;
}

} // namespace violet::io::experimental
