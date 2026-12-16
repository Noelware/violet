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
#include <violet/Experimental/Filesystem/Unix/internals.h>

#include <cerrno>
#include <sys/xattr.h>

namespace violet::fs::experimental::internal {

auto RawGetXAttr(Int32 fd, const char* key, void* buf, UInt size) noexcept -> ssize_t
{
    return ::fgetxattr(fd, key, buf, size, 0, 0);
}

auto RawListXAttr(Int32 fd, char* buf, UInt size) noexcept -> ssize_t
{
    return ::flistxattr(fd, buf, size, 0);
}

auto RawSetXAttr(Int32 fd, const char* key, const void* value, UInt size) noexcept -> Int32
{
    return ::fsetxattr(fd, key, value, size, 0, 0);
}

auto RawRemoveXAttr(Int32 fd, const char* key) noexcept -> Int32
{
    return ::fremovexattr(fd, key, 0);
}

auto IsNoXAttr(Int32 error) noexcept -> bool
{
    return error == ENOATTR;
}

} // namespace violet::fs::experimental::internal
#endif
