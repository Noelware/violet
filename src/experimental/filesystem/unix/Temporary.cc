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

#if VIOLET_PLATFORM(UNIX)

#include <violet/Experimental/Filesystem/Temporary.h>
#include <violet/Experimental/Filesystem/Unix/internals.h>

#include <cstdlib>
#include <fcntl.h>
#include <unistd.h>

using namespace violet::filesystem;

namespace violet::fs::experimental {

using io::experimental::Result;

auto SystemTempDirectory() -> Result<Path>
{
    if (const char* dir = std::getenv("TMPDIR"); dir != nullptr && *dir != '\0') {
        return violet::filesystem::Path(dir);
    }

    return internal::DefaultTempDirectory();
}

auto internal::MkstempAnon(PathRef dir) -> io::experimental::Result<Int32>
{
    String templ(dir.Join("violet-XXXXXX"));
    const Int32 fd = ::mkstemp(templ.data());
    if (fd == -1) {
        return Err(io::experimental::Error::OSError());
    }

    ::fcntl(fd, F_SETFD, FD_CLOEXEC);
    if (::unlink(templ.c_str()) == -1) {
        auto error = io::experimental::Error::OSError();
        ::close(fd);

        return Err(VIOLET_MOVE(error));
    }

    return fd;
}

} // namespace violet::fs::experimental

#endif
