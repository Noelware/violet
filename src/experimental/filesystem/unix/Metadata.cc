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

#include <violet/Experimental/Filesystem/Metadata.h>

#include <fcntl.h>

using namespace violet::io::experimental;
using namespace violet::filesystem;

namespace violet::fs::experimental {

using io::experimental::Result;

auto Metadata::For(RawFd fd) -> Result<Metadata>
{
    return Metadata::For(fd, "", SymlinkResolution::Follow);
}

auto Metadata::For(PathRef path, SymlinkResolution resolution) -> Result<Metadata>
{
    if (path.Empty()) {
        return Err(VIOLET_IO_ERROR(NotFound, "`Metadata::For`: path is empty"));
    }

    return Metadata::For(AT_FDCWD, path, resolution);
}

namespace posix {

auto Metadata::For(RawFd fd) -> Result<Metadata>
{
    VIOLET_TRY(const auto metadata, violet::fs::experimental::Metadata::For(fd));
    return *metadata.Posix;
}

auto Metadata::For(RawFd dirfd, PathRef path, SymlinkResolution resolution) -> Result<Metadata>
{
    VIOLET_TRY(const auto metadata, violet::fs::experimental::Metadata::For(dirfd, path, resolution));
    return *metadata.Posix;
}

auto Metadata::For(PathRef path, SymlinkResolution resolution) -> Result<Metadata>
{
    VIOLET_TRY(const auto metadata, violet::fs::experimental::Metadata::For(path, resolution));
    return *metadata.Posix;
}

} // namespace posix
} // namespace violet::fs::experimental

#endif
