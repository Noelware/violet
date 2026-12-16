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

#include <violet/Experimental/Filesystem/Temporary.h>
#include <violet/Experimental/Filesystem/Unix/internals.h>

#include <cerrno>
#include <fcntl.h>

using namespace violet::filesystem;

namespace violet::fs::experimental {

auto internal::DefaultTempDirectory() -> Path
{
    return "/tmp";
}

auto CreateAnonTempFile() -> io::experimental::Result<OSFile>
{
    VIOLET_TRY(const auto dir, SystemTempDirectory());

    const Int32 fd = dir.WithCStr(
        [](const char* cpath) -> Int32 { return VIOLET_PERFORM(::open(cpath, O_TMPFILE | O_RDWR | O_CLOEXEC, 0600)); });

    if (fd != -1) {
        return OSFile::FromRaw(fd);
    }

    // older kernels, or filesystems without `O_TMPFILE` support
    if (errno != EOPNOTSUPP && errno != EISDIR && errno != EINVAL) {
        return Err(io::experimental::Error::OSError());
    }

    VIOLET_TRY(const Int32 temp, internal::MkstempAnon(dir));
    return OSFile::FromRaw(temp);
}

} // namespace violet::fs::experimental

#endif
