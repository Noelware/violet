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

#include <violet/Experimental/Filesystem/Metadata.h>
#include <violet/Experimental/Filesystem/Unix/internals.h>

#include <fcntl.h>
#include <sys/stat.h>
#include <sys/sysmacros.h>

using namespace violet::experimental::chrono;
using namespace violet::filesystem;

namespace violet::fs::experimental {
namespace {

auto toTimePoint(const struct statx_timestamp& ts) -> violet::experimental::chrono::TimePoint
{
    return TimePoint::FromUnixNanos((ts.tv_sec * 1'000'000'000) + ts.tv_nsec);
}

} // namespace

auto Metadata::For(io::experimental::RawFd dirfd, PathRef path, SymlinkResolution resolution)
    -> io::experimental::Result<Metadata>
{
    Int32 flags = resolution == SymlinkResolution::NoFollow ? AT_SYMLINK_NOFOLLOW : 0;
    if (path.Empty()) {
        flags |= AT_EMPTY_PATH;
    }

    struct statx st{};
    const Int32 rc = path.WithCStr(
        [&](const char* cpath) -> Int32 { return ::statx(dirfd, cpath, flags, STATX_BASIC_STATS | STATX_BTIME, &st); });

    if (rc == -1) {
        return Err(io::experimental::Error::OSError());
    }

    Metadata metadata{};
    metadata.Permissions = posix::Mode(st.stx_mode);
    metadata.Type = internal::IntoFileType(st.stx_mode);
    metadata.Size = st.stx_size;
    metadata.ModifiedAt = toTimePoint(st.stx_mtime);

    if ((st.stx_mask & STATX_ATIME) != 0U) {
        metadata.AccessedAt = toTimePoint(st.stx_atime);
    }

    if ((st.stx_mask & STATX_BTIME) != 0U) {
        metadata.CreatedAt = toTimePoint(st.stx_btime);
    }

    posix::Metadata px{};
    px.Inode = st.stx_ino;
    px.DeviceMajor = st.stx_dev_major;
    px.DeviceMinor = st.stx_dev_minor;
    px.Device = makedev(st.stx_dev_major, st.stx_dev_minor);
    if (S_ISBLK(st.stx_mode) || S_ISCHR(st.stx_mode)) {
        px.Rdev = makedev(st.stx_rdev_major, st.stx_rdev_minor);
        px.RdevMajor = st.stx_rdev_major;
        px.RdevMinor = st.stx_rdev_minor;
    }

    px.User = st.stx_uid;
    px.Group = st.stx_gid;
    px.Hardlinks = st.stx_nlink;
    metadata.Posix = px;

    return metadata;
}

} // namespace violet::fs::experimental

#endif
