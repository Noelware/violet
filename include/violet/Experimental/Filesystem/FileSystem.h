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

#include <violet/Experimental/Filesystem/FileAttribute.h>
#include <violet/Experimental/Filesystem/Metadata.h>
#include <violet/Experimental/Filesystem/OpenOptions.h>
#include <violet/Experimental/Language/Cast.h>
#include <violet/Filesystem/Path.h>
#include <violet/IO/Experimental/Error.h>
#include <violet/Support/Bitflags.h>

namespace violet::fs::experimental {

struct FileSystemProvider;
struct DirEntries;
struct FileStores;
struct FileStore;
struct File;
struct Dir;

enum struct NOELDOC_SINCE("26.12") Feature : UInt8 {
    /// `Metadata(path, SymlinkResolution::NoFollow)` can report symbolic links.
    Symlinks = 1 << 0,

    /// `SetPermissions` and `Executable` are supported.
    Permissions = 1 << 1,

    /// Extended attributes are supported.
    ExtendedAttributes = 1 << 2,

    /// `FileStores` and `FileStore` are supported.
    FileStores = 1 << 3
};

/// A filesystem: the local disk, an archive, an in-memory tree, or anything else a
/// [`FileSystemProvider`] can open.
///
/// `FileSystem` works with paths. To work relative to a directory instead, without races
/// against other processes renaming things, open a [`Dir`] with [`FileSystem::OpenDir`] and use
/// that.
///
/// ## Remarks
/// A backend only has to implement the pure virtual methods. The rest fall into two groups:
///
/// * Methods with portable defaults, built on [`FileSystem::OpenDir`] and the [`Dir`] it
///   returns. For example, `RemoveFile("a/b/c")` opens `a/b` and calls [`Dir::RemoveFile`] with
///   `c`. Override them if the backend can do it in one step.
/// * Optional methods that fail with `Unsupported` unless overridden. [`FileSystem::Features`]
///   says which ones a filesystem supports.
///
/// ## Example
/// ```cpp
/// violet::fs::experimental::FileSystem& fs = /* ... */;
///
/// VIOLET_ASSERT(fs.CreateDirAll("/srv/app/logs"), "failed to create directories");
///
/// auto file = fs.CreateFile("/srv/app/logs/app.log");
/// VIOLET_ASSERT(file, "failed to create log file");
/// ```
struct VIOLET_API NOELDOC_EXPERIMENTAL_SINCE("current") FileSystem: public violet::experimental::Typed {
    virtual ~FileSystem() = default;

    // ---- identity ------------------------------------------------------------------------------

    /// Returns the provider that created this filesystem.
    [[nodiscard]]
    virtual auto Provider() const noexcept -> FileSystemProvider& = 0;

    /// Returns which optional features this filesystem supports.
    [[nodiscard]]
    virtual auto Features() const noexcept -> Bitflags<Feature> = 0;

    /// Returns the character that separates path components.
    [[nodiscard]]
    virtual auto Separator() const noexcept -> char
    {
        return violet::filesystem::PathSeparator;
    }

    /// Returns the top-level directories of this filesystem, such as `/` on Unix.
    [[nodiscard]]
    virtual auto RootDirectories() const -> Vec<violet::filesystem::Path>;

    /// Returns `true` if this filesystem can't be changed.
    ///
    /// Every operation that would change it fails with `ReadOnlyFilesystem`.
    [[nodiscard]]
    virtual auto ReadOnly() const noexcept -> bool
    {
        return false;
    }

    /// Returns `true` until [`FileSystem::Close`] is called.
    [[nodiscard]]
    virtual auto Opened() const noexcept -> bool
    {
        return true;
    }

    /// Closes this filesystem.
    ///
    /// After this, every operation fails. Files and directories already opened from it may stop
    /// working too, depending on the backend. The default does nothing, which suits filesystems
    /// that can't be closed, such as the local disk.
    ///
    /// @return nothing on success, or an I/O error.
    virtual auto Close() -> io::experimental::Result<void>
    {
        return {};
    }

    /// Opens the file at `path`.
    ///
    /// @param path the file to open.
    /// @param options how to open it.
    /// @param attrs attributes to set if the file gets created.
    /// @return the opened file, or an I/O error.
    [[nodiscard]]
    virtual auto Open(violet::filesystem::PathRef path, const OpenOptions& options, FileAttributes attrs = {})
        -> io::experimental::Result<violet::experimental::ptr::Unique<File>> = 0;

    /// Opens the directory at `path`.
    ///
    /// @param path the directory to open.
    /// @return the opened directory, or an I/O error such as `NotADirectory`.
    [[nodiscard]]
    virtual auto OpenDir(violet::filesystem::PathRef path)
        -> io::experimental::Result<violet::experimental::ptr::Unique<Dir>> = 0;

    /// Returns the metadata of the entry at `path`.
    ///
    /// @param path the entry to look at.
    /// @param resolution whether to follow `path` if it is a symbolic link.
    /// @return the metadata, or an I/O error such as `NotFound`.
    [[nodiscard]]
    virtual auto Metadata(violet::filesystem::PathRef path, SymlinkResolution resolution = SymlinkResolution::Follow)
        -> io::experimental::Result<struct Metadata> = 0;

    /// Returns the absolute form of `path`, with `.`, `..` and symbolic links resolved.
    ///
    /// @param path the path to resolve. It must exist.
    /// @return the canonical path, or an I/O error.
    [[nodiscard]]
    virtual auto Canonicalize(violet::filesystem::PathRef path)
        -> io::experimental::Result<violet::filesystem::Path> = 0;

    /// Returns an iterator over the entries of the directory at `path`.
    ///
    /// The same as `OpenDir(path)` followed by [`Dir::Entries`].
    ///
    /// @param path the directory to list.
    /// @return an iterator over the entries, or an I/O error.
    [[nodiscard]]
    virtual auto Entries(violet::filesystem::PathRef path) -> io::experimental::Result<DirEntries>;

    /// Creates a directory at `path`. The parent must already exist.
    ///
    /// @param path the directory to create.
    /// @param attrs attributes to set on the new directory.
    /// @return nothing on success, or an I/O error such as `AlreadyExists` or `NotFound`.
    virtual auto CreateDirectory(violet::filesystem::PathRef path, FileAttributes attrs = {})
        -> io::experimental::Result<void>;

    /// Creates the directory at `path` and any parents that are missing, like `mkdir -p`.
    ///
    /// @param path the directory to create.
    /// @return nothing on success, or an I/O error.
    virtual auto CreateDirectories(violet::filesystem::PathRef path) -> io::experimental::Result<void>;

    /// Creates the file at `path` for writing, or truncates it if it already exists.
    ///
    /// The same as [`FileSystem::Open`] with `OpenOptions().Write().Create().Truncate()`.
    ///
    /// @param path the file to create.
    /// @param attrs attributes to set if the file gets created.
    /// @return the opened file, or an I/O error.
    [[nodiscard]]
    virtual auto CreateFile(violet::filesystem::PathRef path, FileAttributes attrs = {})
        -> io::experimental::Result<violet::experimental::ptr::Unique<File>>;

    /// Removes the file at `path`. A symbolic link is removed itself, not what it points to.
    ///
    /// @param path the file to remove.
    /// @return nothing on success, or an I/O error such as `NotFound` or `IsADirectory`.
    virtual auto RemoveFile(violet::filesystem::PathRef path) -> io::experimental::Result<void>;

    /// Removes the empty directory at `path`.
    ///
    /// @param path the directory to remove.
    /// @return nothing on success, or an I/O error such as `DirectoryNotEmpty`.
    virtual auto RemoveDirectory(violet::filesystem::PathRef path) -> io::experimental::Result<void>;

    /// Removes the entry at `path` and, if it's a directory, everything inside it.
    ///
    /// Symbolic links are never followed. See [`Dir::RemoveAll`].
    ///
    /// @param path the entry to remove.
    /// @return nothing on success, or an I/O error.
    virtual auto RemoveAllDirs(violet::filesystem::PathRef path) -> io::experimental::Result<void>;

    /// Renames `from` to `to`, replacing `to` if it exists.
    ///
    /// @param from the entry to rename.
    /// @param to its new path, on this same filesystem.
    /// @return nothing on success, or an I/O error.
    virtual auto Rename(violet::filesystem::PathRef from, violet::filesystem::PathRef to)
        -> io::experimental::Result<void>;

    /// Copies the contents of the file `src` to `dst`, creating or truncating `dst`.
    ///
    /// @param src the file to copy from.
    /// @param dst the file to copy to.
    /// @return the number of bytes copied, or an I/O error.
    virtual auto Copy(violet::filesystem::PathRef src, violet::filesystem::PathRef dst)
        -> io::experimental::Result<UInt64>;

    /// Returns whether an entry exists at `path`.
    ///
    /// Symbolic links are followed, so a link whose target is missing counts as not existing.
    /// Only `NotFound` becomes `false`. Other errors are returned. See [`Dir::TryExists`].
    ///
    /// @param path the entry to check.
    /// @return `true` if it exists, `false` if it doesn't, or an I/O error.
    [[nodiscard]]
    virtual auto TryExists(violet::filesystem::PathRef path) -> io::experimental::Result<bool>;

    /// Returns whether an entry exists at `path`, treating every error as "doesn't exist".
    ///
    /// Prefer [`FileSystem::TryExists`] when an error such as `PermissionDenied` matters.
    ///
    /// @param path the entry to check.
    /// @return `true` if it exists and could be looked at.
    [[nodiscard]]
    auto Exists(violet::filesystem::PathRef path) -> bool
    {
        return this->TryExists(path).UnwrapOrDefault();
    }

    /// Sets the permissions of the entry at `path`. Requires [`Feature::Permissions`].
    ///
    /// @param path the entry to change.
    /// @param perms the new permissions.
    /// @return nothing on success, or an I/O error.
    virtual auto SetPermissions([[maybe_unused]] violet::filesystem::PathRef path, [[maybe_unused]] Permissions perms)
        -> io::experimental::Result<void>
    {
        return Err(VIOLET_IO_ERROR(Unsupported, "not supported by this filesystem"));
    }

    /// Returns whether the current process may execute the file at `path`. Requires
    /// [`Feature::Permissions`].
    ///
    /// @param path the file to check.
    /// @return `true` if it is executable, or an I/O error.
    [[nodiscard]]
    virtual auto Executable([[maybe_unused]] violet::filesystem::PathRef path) -> io::experimental::Result<bool>
    {
        return Err(VIOLET_IO_ERROR(Unsupported, "not supported by this filesystem"));
    }

    /// Creates a symbolic link at `link` that points to `original`. Requires [`Feature::Symlinks`].
    ///
    /// @param original what the link points to, stored as written.
    /// @param link where to create the link.
    /// @return nothing on success, or an I/O error.
    virtual auto Symlink([[maybe_unused]] violet::filesystem::PathRef original,
        [[maybe_unused]] violet::filesystem::PathRef link) -> io::experimental::Result<void>
    {
        return Err(VIOLET_IO_ERROR(Unsupported, "not supported by this filesystem"));
    }

    /// Returns what the symbolic link at `path` points to. Requires [`Feature::Symlinks`].
    ///
    /// @param path the link to read.
    /// @return the link's target as stored, or an I/O error.
    [[nodiscard]]
    virtual auto ReadLink([[maybe_unused]] violet::filesystem::PathRef path)
        -> io::experimental::Result<violet::filesystem::Path>
    {
        return Err(VIOLET_IO_ERROR(Unsupported, "not supported by this filesystem"));
    }

protected:
    VIOLET_DISALLOW_COPY_AND_MOVE(FileSystem);
    VIOLET_IMPLICIT FileSystem() = default;
};

} // namespace violet::fs::experimental
