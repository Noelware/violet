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

#if VIOLET_PLATFORM(APPLE_MACOS)
#include <violet/Experimental/Filesystem/Temporary.h>
#include <violet/Experimental/Filesystem/Unix/internals.h>

#include <unistd.h>

using namespace violet::filesystem;

namespace violet::fs::experimental {

auto internal::DefaultTempDirectory() -> Path
{
    const UInt size = ::confstr(_CS_DARWIN_USER_TEMP_DIR, nullptr, 0);
    if (size > 1) {
        String dir(size, '\0');
        if (::confstr(_CS_DARWIN_USER_TEMP_DIR, dir.data(), dir.size()) == size) {
            dir.resize(size - 1);
            return VIOLET_MOVE(dir);
        }
    }

    return "/tmp";
}

auto CreateAnonTempFile() -> io::experimental::Result<OSFile>
{
    VIOLET_TRY(const auto dir, SystemTempDirectory());
    VIOLET_TRY(const Int32 fd, internal::MkstempAnon(dir));

    return OSFile::FromRaw(fd);
}

} // namespace violet::fs::experimental
#endif
