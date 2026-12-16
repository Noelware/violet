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

#include <violet/Experimental/Filesystem/FileSystem.h>

namespace violet::fs::experimental {

/// The local disk, as the operating system sees it.
///
/// Paths are passed straight to the system calls (`open`, `stat`, `mkdir`, `rename`, ... on
/// Unix), so relative paths are resolved against the process's current working directory.
/// [`OSFileSystem::Open`] returns an [`OSFile`] and [`OSFileSystem::OpenDir`] returns an
/// [`OSDir`].
///
/// ## Remarks
/// Unlike [`FileSystem`]'s defaults, the path-based operations here don't open the parent
/// directory first. Each one is a single system call on the full path, so another process can
/// rename a parent in between two calls. To avoid that race, open an [`OSDir`] and work relative
/// to it.
///
/// The local disk can't be closed: [`FileSystem::Close`] does nothing and
/// [`FileSystem::IsOpen`] is always `true`.
///
/// ## Example
/// ```cpp
/// #include <violet/Experimental/Filesystem/OS/FileSystem.h>
///
/// violet::fs::experimental::OSFileSystem fs;
///
/// VIOLET_ASSERT(fs.CreateDirAll("/tmp/violet/cache"), "failed to create directories");
/// VIOLET_ASSERT(fs.Rename("/tmp/violet/cache", "/tmp/violet/cache.old"), "failed to rename");
///
/// auto exists = fs.TryExists("/tmp/violet/cache.old");
/// VIOLET_ASSERT(exists && *exists, "directory should exist");
/// ```
struct VIOLET_API NOELDOC_EXPERIMENTAL_SINCE("current") OSFileSystem final: public FileSystem {
    VIOLET_IMPLEMENTS_TYPE(OSFileSystem);

    NOELDOC_SEE("violet::fs::experimental::FileSystem::Provider()")
    [[nodiscard]] auto Provider() const noexcept -> FileSystemProvider& override;

    [[nodiscard]] auto Features() const noexcept -> Bitflags<Feature> override;

    /// Returns `/` on Unix, and every mounted drive (`C:\`, `D:\`, ...) on Windows.
    NOELDOC_SEE("violet::fs::experimental::FileSystem::RootDirectories()")
    [[nodiscard]] auto RootDirectories() const -> Vec<violet::filesystem::Path> override;

    NOELDOC_SEE("violet::fs::experimental::FileSystem::Open(violet::filesystem::PathRef, const "
                "violet::fs::experimental::OpenOptions&, violet::fs::experimental::FileAttributes)")
    [[nodiscard]] auto Open(violet::filesystem::PathRef path, const OpenOptions& options, FileAttributes attrs = {})
        -> io::experimental::Result<violet::experimental::ptr::Unique<File>> override;

    NOELDOC_SEE("violet::fs::experimental::FileSystem::OpenDir(violet::filesystem::PathRef)")
    [[nodiscard]] auto OpenDir(violet::filesystem::PathRef path)
        -> io::experimental::Result<violet::experimental::ptr::Unique<Dir>> override;

    NOELDOC_SEE("violet::fs::experimental::FileSystem::Metadata(violet::filesystem::PathRef, "
                "violet::fs::experimental::SymlinkResolution)")
    [[nodiscard]] auto Metadata(violet::filesystem::PathRef path,
        SymlinkResolution resolution = SymlinkResolution::Follow) -> io::experimental::Result<struct Metadata> override;

    NOELDOC_SEE("violet::fs::experimental::FileSystem::Canonicalize(violet::filesystem::PathRef)")
    [[nodiscard]] auto Canonicalize(violet::filesystem::PathRef path)
        -> io::experimental::Result<violet::filesystem::Path> override;

    NOELDOC_SEE("violet::fs::experimental::FileSystem::CreateDir(violet::filesystem::PathRef, "
                "violet::fs::experimental::FileAttributes)")
    auto CreateDirectory(violet::filesystem::PathRef path, FileAttributes attrs = {})
        -> io::experimental::Result<void> override;

    NOELDOC_SEE("violet::fs::experimental::FileSystem::RemoveFile(violet::filesystem::PathRef)")
    auto RemoveFile(violet::filesystem::PathRef path) -> io::experimental::Result<void> override;

    NOELDOC_SEE("violet::fs::experimental::FileSystem::RemoveDir(violet::filesystem::PathRef)")
    auto RemoveDirectory(violet::filesystem::PathRef path) -> io::experimental::Result<void> override;

    NOELDOC_SEE(
        "violet::fs::experimental::FileSystem::Rename(violet::filesystem::PathRef, violet::filesystem::PathRef)")
    auto Rename(violet::filesystem::PathRef from, violet::filesystem::PathRef to)
        -> io::experimental::Result<void> override;

    /// Copies with the fastest method the platform has, letting the kernel move the bytes
    /// whenever it can.
    ///
    /// That's `copy_file_range` on Linux (which can share blocks on Btrfs and XFS),
    /// `fcopyfile` on macOS, and `CopyFileExW` on Windows. Otherwise it falls back to a
    /// read/write loop.
    NOELDOC_SEE("violet::fs::experimental::FileSystem::Copy(violet::filesystem::PathRef, violet::filesystem::PathRef)")
    auto Copy(violet::filesystem::PathRef src, violet::filesystem::PathRef dst)
        -> io::experimental::Result<UInt64> override;

    NOELDOC_SEE("violet::fs::experimental::FileSystem::TryExists(violet::filesystem::PathRef)")
    [[nodiscard]] auto TryExists(violet::filesystem::PathRef path) -> io::experimental::Result<bool> override;

    NOELDOC_SEE("violet::fs::experimental::FileSystem::SetPermissions(violet::filesystem::PathRef, "
                "violet::fs::experimental::Permissions)")
    auto SetPermissions(violet::filesystem::PathRef path, Permissions perms) -> io::experimental::Result<void> override;

    NOELDOC_SEE("violet::fs::experimental::FileSystem::Executable(violet::filesystem::PathRef)")
    [[nodiscard]] auto Executable(violet::filesystem::PathRef path) -> io::experimental::Result<bool> override;

    NOELDOC_SEE(
        "violet::fs::experimental::FileSystem::Symlink(violet::filesystem::PathRef, violet::filesystem::PathRef)")
    auto Symlink(violet::filesystem::PathRef original, violet::filesystem::PathRef link)
        -> io::experimental::Result<void> override;

    NOELDOC_SEE("violet::fs::experimental::FileSystem::ReadLink(violet::filesystem::PathRef)")
    [[nodiscard]] auto ReadLink(violet::filesystem::PathRef path)
        -> io::experimental::Result<violet::filesystem::Path> override;

private:
    friend struct FileSystems;

    static auto shared() -> OSFileSystem&;
};

} // namespace violet::fs::experimental
