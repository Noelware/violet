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

#pragma once

#include <violet/Language/Macros.h>

#if VIOLET_PLATFORM(UNIX)

#include <violet/Experimental/Collections/HashMap.h>
#include <violet/Experimental/Filesystem/FileAttribute.h>
#include <violet/Experimental/Filesystem/FileType.h>
#include <violet/Experimental/Filesystem/OpenOptions.h>
#include <violet/Experimental/Filesystem/Unix/Permission.h>
#include <violet/Filesystem/Path.h>
#include <violet/IO/Experimental/Descriptor.h>
#include <violet/IO/Experimental/Error.h>

#include <cerrno>
#include <fcntl.h>
#include <sys/stat.h>
#include <unistd.h>

#define __violet_perform_impl__(rc, ...)                                                                               \
    __extension__({                                                                                                    \
        decltype(__VA_ARGS__) rc;                                                                                      \
        do {                                                                                                           \
            rc = (__VA_ARGS__);                                                                                        \
        } while (rc == -1 && errno == EINTR);                                                                          \
                                                                                                                       \
        rc;                                                                                                            \
    })

#define VIOLET_PERFORM(...) __violet_perform_impl__(VIOLET_UNIQUE_NAME(__violet_perform_rc_), __VA_ARGS__)

namespace violet::fs::experimental::internal {

constexpr auto IntoFileType(mode_t mode) -> FileType
{
    switch (mode & S_IFMT) {
    case S_IFREG:
        return FileType::MkFile();

    case S_IFDIR:
        return FileType::MkDir();

    case S_IFLNK:
        return FileType::MkSymlink();

    case S_IFBLK:
        return FileType::MkBlkDev();

    case S_IFCHR:
        return FileType::MkCharDev();

    case S_IFIFO:
        return FileType::MkFIFO();

    case S_IFSOCK:
        return FileType::MkSocket();

    default:
        return {};
    }
}

inline auto CreationMode(FileAttributes attrs, mode_t fallback) -> io::experimental::Result<mode_t>
{
    VIOLET_TRY_VOID(attrs.RequireOnly<posix::PermissionsAttribute>());
    if (const auto* perms = attrs.Find<posix::PermissionsAttribute>()) {
        return static_cast<mode_t>(perms->Value.Get().Bits());
    }

    return fallback;
}

inline auto GetOpenFlags(const OpenOptions& opts) -> io::experimental::Result<Int32>
{
    VIOLET_TRY_VOID(opts.Validate());

    Int32 flags = O_CLOEXEC;
    if (opts.IsRead() && opts.IsWritable()) {
        flags |= O_RDWR;
    } else if (opts.IsWritable()) {
        flags |= O_WRONLY;
    } else {
        flags |= O_RDONLY;
    }

    if (opts.IsAppend()) {
        flags |= O_APPEND;
    }

    if (opts.IsTruncate()) {
        flags |= O_TRUNC;
    }

    if (opts.IsCreateNew()) {
        flags |= O_CREAT | O_EXCL;
    } else if (opts.IsCreate()) {
        flags |= O_CREAT;
    }

    if (opts.IsNoFollowLinks()) {
        flags |= O_NOFOLLOW;
    }

    if (opts.IsSync()) {
        flags |= O_SYNC;
    }

    if (opts.IsDSync()) {
        flags |= O_DSYNC;
    }

    return flags;
}

inline auto OpenAt(Int32 dirfd, filesystem::PathRef path, const OpenOptions& opts, FileAttributes attrs)
    -> io::experimental::Result<io::experimental::Descriptor>
{
    VIOLET_TRY(const auto flags, GetOpenFlags(opts));
    VIOLET_TRY(const auto mode, CreationMode(attrs, 0666));

    auto fd = io::experimental::Descriptor::FromRaw(path.WithCStr(
        [&](const auto* cpath) -> decltype(auto) { return VIOLET_PERFORM(::openat(dirfd, cpath, flags, mode)); }));

    if (!fd.Valid()) {
        return Err(io::experimental::Error::OSError());
    }

    if (opts.IsDeleteOnClose()) {
        if (path.WithCStr([&](const auto* cpath) -> decltype(auto) { return ::unlinkat(dirfd, cpath, 0); }) == -1) {
            return Err(io::experimental::Error::OSError());
        }
    }

    return fd;
}

inline auto UnlinkAt(Int32 dirfd, filesystem::PathRef path, Int32 flags) -> io::experimental::Result<void>
{
    if (path.WithCStr([&](const auto* cpath) -> Int32 { return ::unlinkat(dirfd, cpath, flags); }) == 0) {
        return {};
    }

    if (errno == EPERM && (flags & AT_REMOVEDIR) == 0) {
        struct stat st{};
        const Int32 rc = path.WithCStr(
            [&](const auto* cpath) -> Int32 { return ::fstatat(dirfd, cpath, &st, AT_SYMLINK_NOFOLLOW); });

        if (rc == 0 && S_ISDIR(st.st_mode)) {
            return Err(VIOLET_IO_ERROR(IsADirectory, "cannot remove a directory as a file"));
        }

        errno = EPERM;
    }

    return Err(io::experimental::Error::OSError());
}

inline auto ReadLinkAt(Int32 dirfd, filesystem::PathRef path) -> io::experimental::Result<filesystem::Path>
{
    Vec<char> buf(256);
    while (true) {
        const auto length = path.WithCStr(
            [&](const auto* cpath) -> ssize_t { return ::readlinkat(dirfd, cpath, buf.data(), buf.size()); });

        if (length == -1) {
            return Err(io::experimental::Error::OSError());
        }

        if (static_cast<UInt>(length) < buf.size()) {
            return filesystem::Path(String(buf.data(), static_cast<UInt>(length)));
        }

        buf.resize(buf.size() * 2);
    }
}

auto RawGetXAttr(Int32 fd, const char* key, void* buf, UInt size) noexcept -> ssize_t;
auto RawListXAttr(Int32 fd, char* buf, UInt size) noexcept -> ssize_t;
auto RawSetXAttr(Int32 fd, const char* key, const void* value, UInt size) noexcept -> Int32;
auto RawRemoveXAttr(Int32 fd, const char* key) noexcept -> Int32;
auto IsNoXAttr(Int32 error) noexcept -> bool;
auto CopyContents(Int32 input, Int32 output) -> io::experimental::Result<UInt64>;

struct MountEntry final {
    String Source;
    String Kind;
    String MountPoint;
    violet::experimental::HashMap<String, String> Options;
};

auto ReadMounts() -> io::experimental::Result<Vec<MountEntry>>;
auto MountFor(filesystem::PathRef path) -> io::experimental::Result<MountEntry>;
auto DefaultTempDirectory() -> filesystem::Path;

auto CopyByReading(Int32 input, Int32 output) -> io::experimental::Result<UInt64>;
void ParseMountOptions(Str list, violet::experimental::HashMap<String, String>& out);
auto MkstempAnon(filesystem::PathRef dir) -> io::experimental::Result<Int32>;

} // namespace violet::fs::experimental::internal

#endif
