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

#include <violet/Experimental/Filesystem/FileType.h>
#include <violet/Experimental/Filesystem/Permissions.h>
#include <violet/Experimental/Time/TimePoint.h>
#include <violet/Filesystem/Metadata.h>
#include <violet/Filesystem/Path.h>
#include <violet/IO/Experimental/Descriptor.h>
#include <violet/IO/Experimental/Error.h>

namespace violet::fs::experimental {

using violet::filesystem::SymlinkResolution;

#if VIOLET_PLATFORM(UNIX)
namespace posix {

/// Metadata that only POSIX systems have: inode and device numbers, ownership, and hard link count.
///
/// You usually get this through [`fs::experimental::Metadata::Posix`], which fills it in from the
/// same `stat` call. Use `posix::Metadata::For` directly when this is all you need.
///
/// ## Example
/// ```cpp
/// #include <violet/Experimental/Filesystem/Metadata.h>
///
/// namespace posix = violet::fs::experimental::posix;
///
/// auto a = posix::Metadata::For("/etc/hosts");
/// auto b = posix::Metadata::For("/etc/./hosts");
/// VIOLET_ASSERT(a && b);
///
/// // the same file: compare (Device, Inode), never the inode alone
/// VIOLET_ASSERT(a->Device == b->Device && a->Inode == b->Inode);
/// ```
struct VIOLET_API NOELDOC_EXPERIMENTAL_SINCE("current") Metadata final {
    /// The file's inode number (`st_ino`).
    ///
    /// ## Remarks
    /// Inode numbers are only unique *within one filesystem*, and are reused after a file is deleted.
    /// To check whether two paths are the same file, compare `(Device, Inode)` together, never the
    /// inode alone.
    UInt64 Inode;

    /// The ID of the device the file is stored on (`st_dev`). Pair it with [`Metadata::Inode`] to
    /// identify a file.
    UInt64 Device;

    /// The major number of [`Metadata::Device`], as returned by `major(3)`.
    UInt64 DeviceMajor;

    /// The minor number of [`Metadata::Device`], as returned by `minor(3)`.
    UInt64 DeviceMinor;

    /// The device this file *represents* (`st_rdev`), if it is a block or character device;
    /// `Nothing` for every other file type.
    ///
    /// ## Remarks
    /// This is not the same as [`Metadata::Device`]. `Device` is the device the file is stored
    /// *on*. `Rdev` is the device a device node such as `/dev/kvm` *points to*. Treat it as an
    /// opaque value: compare it for equality, and use [`Metadata::RdevMajor`] and
    /// [`Metadata::RdevMinor`] instead of decoding the bits yourself.
    Optional<UInt64> Rdev;

    /// The major number of [`Metadata::Rdev`], or `Nothing` if the file isn't a device.
    ///
    /// Together with [`Metadata::RdevMinor`], this is the `major, minor` pair that `ls -l` shows
    /// for a device node.
    Optional<UInt64> RdevMajor;

    /// The minor number of [`Metadata::Rdev`], or `Nothing` if the file isn't a device.
    Optional<UInt64> RdevMinor;

    /// The user ID of the file's owner (`st_uid`).
    UInt32 User;

    /// The group ID of the file's owning group (`st_gid`).
    UInt32 Group;

    /// The number of hard links to the file (`st_nlink`).
    ///
    /// ## Remarks
    /// For a directory, this is usually `2` plus its number of subdirectories, but some
    /// filesystems (such as `btrfs`) always report `1`. Don't rely on it to count entries.
    UInt32 Hardlinks;

    /// Returns the POSIX metadata of the open file `fd`, using `fstat(2)`.
    ///
    /// @param fd an open file descriptor. It is borrowed, never closed.
    /// @return the metadata, or an I/O error, such as `EBADF` if `fd` isn't an open descriptor.
    static auto For(io::experimental::RawFd fd) -> io::experimental::Result<Metadata>;

    /// Returns the POSIX metadata of the open file `fd`, using `fstat(2)`.
    ///
    /// The same as [`Metadata::For(RawFd)`], for anything that can lend out a file descriptor.
    ///
    /// @param fd the file to query. It is borrowed, never closed.
    /// @return the metadata, or an I/O error.
    template<io::experimental::AsFd Fd>
    static auto For(Fd fd) -> io::experimental::Result<Metadata>
    {
        return Metadata::For(fd.Borrow().Get());
    }

    /// Returns the POSIX metadata of `path`, looked up relative to the directory `dirfd`, using
    /// `fstatat(2)`.
    ///
    /// ## Remarks
    /// If `path` is absolute, `dirfd` is ignored.
    ///
    /// @param dirfd an open directory that relative paths are resolved against. It is borrowed,
    ///              never closed.
    /// @param path the path to query.
    /// @param resolution whether a symbolic link at the *end* of `path` is followed. Symbolic links
    ///                   earlier in the path are always followed.
    /// @return the metadata, or an I/O error, such as `ENOENT` if `path` doesn't exist or
    ///         `ENOTDIR` if `dirfd` isn't a directory.
    static auto For(io::experimental::RawFd dirfd, filesystem::PathRef path,
        SymlinkResolution resolution = SymlinkResolution::Follow) -> io::experimental::Result<Metadata>;

    /// Returns the POSIX metadata of `path`, looked up relative to the directory `dirfd`, using
    /// `fstatat(2)`.
    ///
    /// The same as [`Metadata::For(RawFd, PathRef, SymlinkResolution)`], for anything that can
    /// lend out a file descriptor.
    ///
    /// @param dirfd the directory that relative paths are resolved against. It is borrowed, never
    ///              closed.
    /// @param path the path to query.
    /// @param resolution whether a symbolic link at the *end* of `path` is followed.
    /// @return the metadata, or an I/O error.
    template<io::experimental::AsFd Fd>
    static auto For(Fd dirfd, filesystem::PathRef path, SymlinkResolution resolution = SymlinkResolution::Follow)
        -> io::experimental::Result<Metadata>
    {
        return Metadata::For(dirfd.Borrow().Get(), path, resolution);
    }

    /// Returns the POSIX metadata of `path`, using `stat(2)`, or `lstat(2)` when `resolution` is
    /// `SymlinkResolution::NoFollow`.
    ///
    /// Relative paths are resolved against the current working directory.
    ///
    /// @param path the path to query.
    /// @param resolution whether a symbolic link at the *end* of `path` is followed. Symbolic links
    ///                   earlier in the path are always followed.
    /// @return the metadata, or an I/O error, such as `ENOENT` if `path` doesn't exist or `EACCES`
    ///         if a directory along the way can't be searched.
    static auto For(filesystem::PathRef path, SymlinkResolution resolution = SymlinkResolution::Follow)
        -> io::experimental::Result<Metadata>;
};

} // namespace posix
#endif

/// Metadata about an entry in the filesystem: its type, size, permissions, and timestamps.
///
/// `Metadata` is a snapshot. It is read once, when `For` is called, and does not change when
/// the file does. Call `For` again to see newer values.
///
/// ## Remarks
/// Platform-specific metadata lives in its own optional field, such as [`Metadata::Posix`]. Those
/// fields are `Nothing` on platforms that don't have that kind of metadata.
///
/// Every `For` overload that takes a path follows a symbolic link at the end of the path by
/// default, so the metadata describes the link's *target*. Pass `SymlinkResolution::NoFollow` to
/// describe the link itself, which is the only way [`FileType::Symlink`] can be `true`.
///
/// ## Example
/// ```cpp
/// #include <violet/Experimental/Filesystem/Metadata.h>
/// #include <violet/Print.h>
///
/// namespace fs = violet::fs::experimental;
///
/// auto metadata = fs::Metadata::For("/etc/hosts");
/// VIOLET_ASSERT(metadata);
/// VIOLET_ASSERT(metadata->Type.File());
///
/// violet::Println("size: {} bytes", metadata->Size);
/// violet::Println("permissions: {}", metadata->Permissions);
///
/// if (auto created = metadata->CreatedAt) {
///     violet::Println("created at: {}", created->IntoISO8601());
/// }
///
/// #if VIOLET_PLATFORM(UNIX)
/// violet::Println("owned by uid {}", metadata->Posix.User);
/// #endif
/// ```
struct VIOLET_API NOELDOC_EXPERIMENTAL_SINCE("current") Metadata final {
    /// The file's permissions.
    struct Permissions Permissions;

    /// When the file was created, or `Nothing` if the platform or filesystem doesn't record it.
    ///
    /// ## Remarks
    /// On Linux, this comes from `statx(2)` (`STATX_BTIME`), and is `Nothing` on kernels before
    /// 4.11 or on filesystems that don't store it, such as `tmpfs` before Linux 6.x, or NFS. On
    /// macOS, it comes from `st_birthtimespec`.
    Optional<violet::experimental::chrono::TimePoint> CreatedAt;

    /// When the file was last read, or `Nothing` if the platform doesn't report it.
    ///
    /// ## Remarks
    /// Don't count on this being accurate. Most Linux systems mount filesystems with `relatime`,
    /// which only updates the access time about once a day, and with `noatime` it is never
    /// updated at all.
    Optional<violet::experimental::chrono::TimePoint> AccessedAt;

#if VIOLET_PLATFORM(UNIX)
    /// POSIX-only metadata such as inode number and ownership.
    Optional<posix::Metadata> Posix;
#endif

    /// When the file's contents were last changed (`st_mtime`).
    violet::experimental::chrono::TimePoint ModifiedAt;

    /// What kind of entry this is: regular file, directory, symbolic link, and so on.
    FileType Type;

    /// The size of the file in bytes.
    ///
    /// ## Remarks
    /// This is only meaningful for regular files. For a symbolic link (with
    /// `SymlinkResolution::NoFollow`), it is the length of the path the link points to. For a
    /// directory, the value depends on the filesystem.
    UInt64 Size = 0;

    /// Returns the metadata of the open file `fd`.
    ///
    /// Works on any kind of descriptor (regular file, directory, pipe, or socket) and reports its
    /// type. A descriptor already refers to a resolved file, so there are no symbolic links to
    /// follow.
    ///
    /// @param fd an open file descriptor. It is borrowed, never closed.
    /// @return the metadata, or an I/O error, such as `EBADF` if `fd` isn't an open descriptor.
    static auto For(io::experimental::RawFd fd) -> io::experimental::Result<Metadata>;

    /// Returns the metadata of the open file `fd`.
    ///
    /// The same as [`Metadata::For(RawFd)`], for anything that can lend out a file descriptor.
    ///
    /// @param fd the file to query. It is borrowed, never closed.
    /// @return the metadata, or an I/O error.
    template<io::experimental::AsFd Fd>
    static auto For(Fd fd) -> io::experimental::Result<Metadata>
    {
        return Metadata::For(fd.Borrow().Get());
    }

    /// Returns the metadata of `path`, looked up relative to the directory `dirfd`.
    ///
    /// Use this instead of [`Metadata::For(PathRef, SymlinkResolution)`] when you already have the
    /// parent directory open. It avoids resolving the directory's path again, and the race where
    /// that path is swapped out between calls.
    ///
    /// ## Remarks
    /// If `path` is absolute, `dirfd` is ignored.
    ///
    /// @param dirfd an open directory that relative paths are resolved against. It is borrowed,
    ///              never closed.
    /// @param path the path to query.
    /// @param resolution whether a symbolic link at the *end* of `path` is followed. Symbolic links
    ///                   earlier in the path are always followed.
    /// @return the metadata, or an I/O error, such as `ENOENT` if `path` doesn't exist or
    ///         `ENOTDIR` if `dirfd` isn't a directory.
    static auto For(io::experimental::RawFd dirfd, filesystem::PathRef path,
        SymlinkResolution resolution = SymlinkResolution::Follow) -> io::experimental::Result<Metadata>;

    /// Returns the metadata of `path`, looked up relative to the directory `dirfd`.
    ///
    /// The same as [`Metadata::For(RawFd, PathRef, SymlinkResolution)`], for anything that can
    /// lend out a file descriptor.
    ///
    /// @param dirfd the directory that relative paths are resolved against. It is borrowed, never
    ///              closed.
    /// @param path the path to query.
    /// @param resolution whether a symbolic link at the *end* of `path` is followed.
    /// @return the metadata, or an I/O error.
    template<io::experimental::AsFd Fd>
    static auto For(Fd dirfd, filesystem::PathRef path, SymlinkResolution resolution = SymlinkResolution::Follow)
        -> io::experimental::Result<Metadata>
    {
        return Metadata::For(dirfd.Borrow().Get(), path, resolution);
    }

    /// Returns the metadata of `path`.
    ///
    /// Relative paths are resolved against the current working directory.
    ///
    /// ## Example
    /// ```cpp
    /// namespace fs = violet::fs::experimental;
    ///
    /// // /etc/localtime is usually a symbolic link: NoFollow describes the link, Follow its target
    /// auto link = fs::Metadata::For("/etc/localtime", fs::SymlinkResolution::NoFollow);
    /// VIOLET_ASSERT(link && link->Type.Symlink());
    ///
    /// auto target = fs::Metadata::For("/etc/localtime");
    /// VIOLET_ASSERT(target && target->Type.File());
    /// ```
    ///
    /// @param path the path to query.
    /// @param resolution whether a symbolic link at the *end* of `path` is followed. Symbolic links
    ///                   earlier in the path are always followed.
    /// @return the metadata, or an I/O error, such as `ENOENT` if `path` doesn't exist, `EACCES` if
    ///         a directory along the way can't be searched, or `ENOTDIR` if a component of the path
    ///         isn't a directory.
    static auto For(filesystem::PathRef path, SymlinkResolution resolution = SymlinkResolution::Follow)
        -> io::experimental::Result<Metadata>;
};

} // namespace violet::fs::experimental
