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
#include <violet/Experimental/Filesystem/Metadata.h>
#include <violet/Experimental/Filesystem/Unix/internals.h>

#include <fcntl.h>
#include <sys/stat.h>
#include <sys/types.h>

using namespace violet::experimental::chrono;
using namespace violet::filesystem;

namespace violet::fs::experimental {
namespace {

auto toTimePoint(const struct timespec& ts) -> TimePoint
{
    return TimePoint::FromUnixNanos((ts.tv_sec * 1'000'000'000) + ts.tv_nsec);
}

} // namespace

auto Metadata::For(io::experimental::RawFd dirfd, PathRef path, SymlinkResolution resolution)
    -> io::experimental::Result<Metadata>
{
    const Int32 flags = resolution == SymlinkResolution::NoFollow ? AT_SYMLINK_NOFOLLOW : 0;

    struct stat st{};
    const Int32 rc = path.Empty()
        ? ::fstat(dirfd, &st)
        : path.WithCStr([&](const char* cpath) -> Int32 { return ::fstatat(dirfd, cpath, &st, flags); });

    if (rc == -1) {
        return Err(io::experimental::Error::OSError());
    }

    Metadata metadata{};
    metadata.Permissions = posix::Mode(st.st_mode);
    metadata.Type = internal::IntoFileType(st.st_mode);
    metadata.Size = static_cast<UInt64>(st.st_size);
    metadata.ModifiedAt = toTimePoint(st.st_mtimespec);
    metadata.AccessedAt = toTimePoint(st.st_atimespec);
    metadata.CreatedAt = toTimePoint(st.st_birthtimespec);

    posix::Metadata px{};
    px.Inode = st.st_ino;
    px.Device = static_cast<UInt64>(st.st_dev);
    px.DeviceMajor = major(st.st_dev);
    px.DeviceMinor = minor(st.st_dev);
    if (S_ISBLK(st.st_mode) || S_ISCHR(st.st_mode)) {
        px.Rdev = static_cast<UInt64>(st.st_rdev);
        px.RdevMajor = major(st.st_rdev);
        px.RdevMinor = minor(st.st_rdev);
    }

    px.User = st.st_uid;
    px.Group = st.st_gid;
    px.Hardlinks = st.st_nlink;
    metadata.Posix = px;

    return metadata;
}

} // namespace violet::fs::experimental
#endif
