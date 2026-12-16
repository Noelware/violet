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

#include <sys/mount.h>
#include <sys/param.h>

namespace violet::fs::experimental::internal {
namespace {

auto fromStatfs(const struct statfs& fs) -> MountEntry
{
    MountEntry entry;
    entry.Source = fs.f_mntfromname;
    entry.Kind = fs.f_fstypename;
    entry.MountPoint = fs.f_mntonname;
    entry.Options.Insert((fs.f_flags & MNT_RDONLY) != 0 ? "ro" : "rw", "");

    if ((fs.f_flags & MNT_NOSUID) != 0) {
        entry.Options.Insert("nosuid", "");
    }

    if ((fs.f_flags & MNT_NODEV) != 0) {
        entry.Options.Insert("nodev", "");
    }

    if ((fs.f_flags & MNT_NOEXEC) != 0) {
        entry.Options.Insert("noexec", "");
    }

    return entry;
}

} // namespace

auto ReadMounts() -> io::experimental::Result<Vec<MountEntry>>
{
    const Int32 count = ::getfsstat(nullptr, 0, MNT_NOWAIT);
    if (count == -1) {
        return Err(io::experimental::Error::OSError());
    }

    Vec<struct statfs> buf(static_cast<UInt>(count));
    const Int32 read = ::getfsstat(buf.data(), static_cast<Int32>(buf.size() * sizeof(struct statfs)), MNT_NOWAIT);
    if (read == -1) {
        return Err(io::experimental::Error::OSError());
    }

    Vec<MountEntry> mounts;
    mounts.reserve(static_cast<UInt>(read));
    for (Int32 i = 0; i < read; i++) {
        mounts.push_back(fromStatfs(buf[static_cast<UInt>(i)]));
    }

    return mounts;
}

auto MountFor(filesystem::PathRef path) -> io::experimental::Result<MountEntry>
{
    struct statfs fs{};
    if (path.WithCStr([&](const char* cpath) -> Int32 { return ::statfs(cpath, &fs); }) == -1) {
        return Err(io::experimental::Error::OSError());
    }

    return fromStatfs(fs);
}

} // namespace violet::fs::experimental::internal
#endif
