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

#include <violet/Language/Macros.h>

#if VIOLET_PLATFORM(LINUX)
#ifndef _GNU_SOURCE
#define _GNU_SOURCE
#endif

#include <violet/Experimental/Filesystem/Unix/internals.h>

#include <cerrno>
#include <unistd.h>

namespace violet::fs::experimental::internal {

auto CopyContents(Int32 input, Int32 output) -> io::experimental::Result<UInt64>
{
    UInt64 total = 0;
    while (true) {
        const auto copied = VIOLET_PERFORM(::copy_file_range(input, nullptr, output, nullptr, 1U << 30, 0));
        if (copied == 0) {
            return total;
        }

        if (copied == -1) {
            // not supported between these files; nothing has been copied yet, so start over by hand
            if (total == 0 && (errno == EXDEV || errno == ENOSYS || errno == EINVAL || errno == EOPNOTSUPP)) {
                return CopyByReading(input, output);
            }

            return Err(io::experimental::Error::OSError());
        }

        total += static_cast<UInt64>(copied);
    }
}

} // namespace violet::fs::experimental::internal

#endif
