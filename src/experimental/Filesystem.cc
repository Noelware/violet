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

#include <violet/Experimental/Filesystem.h>

using namespace violet::experimental;

namespace violet::fs::experimental {

auto Open(PathRef path, const OpenOptions& options, FileAttributes attrs) -> Result<ptr::Unique<File>>
{
    return FileSystems::Default().Open(path, options, attrs);
}

auto OpenDir(PathRef path) -> Result<ptr::Unique<Dir>>
{
    return FileSystems::Default().OpenDir(path);
}

auto ReadDir(PathRef path) -> Result<DirEntries>
{
    return FileSystems::Default().Entries(path);
}

auto Canonicalize(PathRef path) -> Result<Path>
{
    return FileSystems::Default().Canonicalize(path);
}

auto CreateDirectory(PathRef path, FileAttributes attrs) -> Result<void>
{
    return FileSystems::Default().CreateDirectory(path, attrs);
}

auto RemoveDirectory(PathRef path) -> Result<void>
{
    return FileSystems::Default().RemoveDirectory(path);
}

auto CreateDirectories(PathRef path) -> Result<void>
{
    return FileSystems::Default().CreateDirectories(path);
}

auto RemoveAllDirs(PathRef path) -> Result<void>
{
    return FileSystems::Default().RemoveAllDirs(path);
}

auto CreateFile(PathRef path, FileAttributes attrs) -> Result<violet::experimental::ptr::Unique<File>>
{
    return FileSystems::Default().CreateFile(path, attrs);
}

auto RemoveFile(PathRef path) -> Result<void>
{
    return FileSystems::Default().RemoveFile(path);
}

auto Rename(PathRef from, PathRef to) -> Result<void>
{
    return FileSystems::Default().Rename(from, to);
}

auto Copy(PathRef src, PathRef dst) -> Result<UInt64>
{
    return FileSystems::Default().Copy(src, dst);
}

auto TryExists(PathRef path) -> Result<bool>
{
    return FileSystems::Default().TryExists(path);
}

auto Exists(PathRef path) -> bool
{
    return FileSystems::Default().Exists(path);
}

auto SetPermissions(PathRef path, Permissions permissions) -> Result<void>
{
    return FileSystems::Default().SetPermissions(path, permissions);
}

auto Executable(PathRef path) -> Result<bool>
{
    return FileSystems::Default().Executable(path);
}

auto Symlink(PathRef target, PathRef location) -> Result<void>
{
    return FileSystems::Default().Symlink(target, location);
}

auto ReadLink(PathRef path) -> Result<Path>
{
    return FileSystems::Default().ReadLink(path);
}

} // namespace violet::fs::experimental
