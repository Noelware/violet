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

//! Violet's experimental filesystem API in one include, plus free functions for the local disk.
//!
//! Every free function here works on [`FileSystems::Default`], the local disk. For example,
//! `CreateDirectories(path)` does the same as `FileSystems::Default().CreateDirAll(path)`. To
//! work with any other [`FileSystem`], such as an archive or an in-memory tree, call the methods
//! on it directly.
//!
//! ## Remarks
//! Every function here takes a path and looks it up from scratch on each call. If another
//! process can rename directories in between two calls, open a [`Dir`] with [`OpenDir`] and work
//! relative to it instead.
//!
//! ## Example
//! ```cpp
//! #include <violet/Experimental/Filesystem.h>
//!
//! namespace fs = violet::fs::experimental;
//!
//! VIOLET_ASSERT(fs::CreateDirectories("/srv/app/logs"), "failed to create directories");
//!
//! auto file = fs::CreateFile("/srv/app/logs/app.log");
//! VIOLET_ASSERT(file, "failed to create log file");
//!
//! auto meta = fs::Metadata::For("/srv/app/logs/app.log");
//! VIOLET_ASSERT(meta, "failed to read metadata");
//! ```

#pragma once

#include <violet/Experimental/Filesystem/Dir.h>
#include <violet/Experimental/Filesystem/File.h>
#include <violet/Experimental/Filesystem/FileAttribute.h>
#include <violet/Experimental/Filesystem/FileStore.h>
#include <violet/Experimental/Filesystem/FileSystem.h>
#include <violet/Experimental/Filesystem/FileSystemProvider.h>
#include <violet/Experimental/Filesystem/FileSystems.h>
#include <violet/Experimental/Filesystem/FileType.h>
#include <violet/Experimental/Filesystem/Metadata.h>
#include <violet/Experimental/Filesystem/OS/Dir.h>
#include <violet/Experimental/Filesystem/OS/File.h>
#include <violet/Experimental/Filesystem/OS/FileStore.h>
#include <violet/Experimental/Filesystem/OS/FileSystem.h>
#include <violet/Experimental/Filesystem/OpenOptions.h>
#include <violet/Experimental/Filesystem/Permissions.h>
#include <violet/Experimental/Filesystem/Temporary.h>
#include <violet/Filesystem/Path.h>

namespace violet::fs::experimental {

/// Shorthand for [`io::experimental::Result`], the result of every operation in this namespace.
///
/// @tparam T the value on success. Defaults to `void` for operations that return nothing.
template<typename T = void>
using Result = io::experimental::Result<T>;

using violet::filesystem::Path;
using violet::filesystem::PathRef;

/// Opens the file at `path` on the local disk.
///
/// ## Example
/// ```cpp
/// namespace fs = violet::fs::experimental;
///
/// auto file = fs::Open("/var/log/app.log", fs::OpenOptions().Append().Create());
/// VIOLET_ASSERT(file, "failed to open log file");
/// ```
///
/// @param path the file to open.
/// @param options how to open it.
/// @param attrs attributes to set if the file gets created.
/// @return the opened file, or an I/O error.
VIOLET_API
NOELDOC_EXPERIMENTAL_SINCE("current")
[[nodiscard]] auto Open(PathRef path, const OpenOptions& options, FileAttributes attrs = {})
    -> Result<violet::experimental::ptr::Unique<File>>;

/// Opens the directory at `path` on the local disk.
///
/// The directory stays open, so work done through the returned [`Dir`] isn't affected if a
/// directory above it is renamed in the meantime.
///
/// @param path the directory to open.
/// @return the opened directory, or an I/O error such as `NotADirectory`.
VIOLET_API
NOELDOC_EXPERIMENTAL_SINCE("current")
[[nodiscard]] auto OpenDir(PathRef path) -> Result<violet::experimental::ptr::Unique<Dir>>;

/// Returns an iterator over the entries of the directory at `path` on the local disk.
///
/// Only the directory's direct entries are listed, not those of its subdirectories. `.` and `..`
/// are skipped.
///
/// ## Example
/// ```cpp
/// auto entries = violet::fs::experimental::ReadDir("/etc");
/// VIOLET_ASSERT(entries, "failed to list /etc");
///
/// while (auto entry = entries->Next()) {
///     VIOLET_ASSERT(*entry, "failed to read entry");
///     // ...
/// }
/// ```
///
/// @param path the directory to list.
/// @return an iterator over the entries, or an I/O error.
VIOLET_API
NOELDOC_EXPERIMENTAL_SINCE("current")
[[nodiscard]] auto ReadDir(PathRef path) -> Result<DirEntries>;

/// Returns the absolute form of `path`, with `.`, `..` and symbolic links resolved.
///
/// @param path the path to resolve. It must exist.
/// @return the canonical path, or an I/O error such as `NotFound`.
VIOLET_API
NOELDOC_EXPERIMENTAL_SINCE("current")
[[nodiscard]] auto Canonicalize(PathRef path) -> Result<Path>;

/// Creates a directory at `path` on the local disk. The parent must already exist.
///
/// Use [`CreateDirectories`] to create missing parents too.
///
/// @param path the directory to create.
/// @param attrs attributes to set on the new directory.
/// @return nothing on success, or an I/O error such as `AlreadyExists` or `NotFound`.
VIOLET_API
NOELDOC_EXPERIMENTAL_SINCE("current")
auto CreateDirectory(PathRef path, FileAttributes attrs = {}) -> Result<void>;

/// Removes the empty directory at `path` on the local disk.
///
/// Use [`RemoveAllDirs`] to remove a directory along with what's inside it.
///
/// @param path the directory to remove.
/// @return nothing on success, or an I/O error such as `DirectoryNotEmpty`.
VIOLET_API
NOELDOC_EXPERIMENTAL_SINCE("current")
auto RemoveDirectory(PathRef path) -> Result<void>;

/// Creates the directory at `path` and any parents that are missing, like `mkdir -p`.
///
/// Succeeds without doing anything if the directory already exists.
///
/// @param path the directory to create.
/// @return nothing on success, or an I/O error, such as `NotADirectory` if part of `path` is a
/// file.
VIOLET_API
NOELDOC_EXPERIMENTAL_SINCE("current")
auto CreateDirectories(PathRef path) -> Result<void>;

/// Removes the entry at `path` on the local disk and, if it's a directory, everything inside it.
///
/// ## Remarks
/// Symbolic links are never followed. A link inside the directory is removed itself, so this
/// never deletes anything outside `path`.
///
/// @param path the entry to remove.
/// @return nothing on success, or an I/O error.
VIOLET_API
NOELDOC_EXPERIMENTAL_SINCE("current")
auto RemoveAllDirs(PathRef path) -> Result<void>;

/// Creates the file at `path` on the local disk for writing, or truncates it if it already
/// exists.
///
/// The same as [`Open`] with `OpenOptions().Write().Create().Truncate()`.
///
/// @param path the file to create.
/// @param attrs attributes to set if the file gets created.
/// @return the opened file, or an I/O error.
VIOLET_API
NOELDOC_EXPERIMENTAL_SINCE("current")
auto CreateFile(PathRef path, FileAttributes attrs = {}) -> Result<violet::experimental::ptr::Unique<File>>;

/// Removes the file at `path` on the local disk.
///
/// A symbolic link is removed itself, not what it points to.
///
/// @param path the file to remove.
/// @return nothing on success, or an I/O error such as `NotFound` or `IsADirectory`.
VIOLET_API
NOELDOC_EXPERIMENTAL_SINCE("current")
auto RemoveFile(PathRef path) -> Result<void>;

/// Renames `from` to `to` on the local disk, replacing `to` if it exists.
///
/// ## Remarks
/// The rename is atomic, but only within one filesystem. Moving across mount points fails, and
/// you have to [`Copy`] then [`RemoveFile`] instead.
///
/// @param from the entry to rename.
/// @param to its new path.
/// @return nothing on success, or an I/O error.
VIOLET_API
NOELDOC_EXPERIMENTAL_SINCE("current")
auto Rename(PathRef from, PathRef to) -> Result<void>;

/// Copies the contents of the file `src` to `dst` on the local disk, creating or truncating `dst`.
///
/// @param src the file to copy from.
/// @param dst the file to copy to.
/// @return the number of bytes copied, or an I/O error.
VIOLET_API
NOELDOC_EXPERIMENTAL_SINCE("current")
auto Copy(PathRef src, PathRef dst) -> Result<UInt64>;

/// Returns whether an entry exists at `path` on the local disk.
///
/// Symbolic links are followed, so a link whose target is missing counts as not existing. Only
/// `NotFound` becomes `false`. Other errors are returned.
///
/// @param path the entry to check.
/// @return `true` if it exists, `false` if it doesn't, or an I/O error.
VIOLET_API
NOELDOC_EXPERIMENTAL_SINCE("current")
auto TryExists(PathRef path) -> Result<bool>;

/// Returns whether an entry exists at `path` on the local disk, treating every error as
/// "doesn't exist".
///
/// ## Remarks
/// Prefer [`TryExists`] when an error such as `PermissionDenied` matters. Checking first and
/// acting after is also racy: the answer can change before you use it. Where you can, try the
/// operation and handle `NotFound`.
///
/// @param path the entry to check.
/// @return `true` if it exists and could be looked at.
VIOLET_API
NOELDOC_EXPERIMENTAL_SINCE("current")
auto Exists(PathRef path) -> bool;

/// Sets the permissions of the entry at `path` on the local disk.
///
/// Symbolic links are followed: the permissions of the target change, not the link's.
///
/// @param path the entry to change.
/// @param permissions the new permissions.
/// @return nothing on success, or an I/O error.
VIOLET_API
NOELDOC_EXPERIMENTAL_SINCE("current")
auto SetPermissions(PathRef path, Permissions permissions) -> Result<void>;

/// Returns whether the current process may execute the file at `path` on the local disk.
///
/// This checks against the process's effective user and group, so the answer can differ from
/// just looking at the permission bits.
///
/// @param path the file to check.
/// @return `true` if it is executable, or an I/O error.
VIOLET_API
NOELDOC_EXPERIMENTAL_SINCE("current")
auto Executable(PathRef path) -> Result<bool>;

/// Creates a symbolic link at `location` that points to `target`.
///
/// `target` is stored as written. It doesn't have to exist, and a relative `target` is resolved
/// from the directory that contains `location`, not from the current working directory.
///
/// ## Example
/// ```cpp
/// // /srv/app/current -> releases/2026.12
/// VIOLET_ASSERT(violet::fs::experimental::Symlink("releases/2026.12", "/srv/app/current"), "failed to link");
/// ```
///
/// @param target what the link points to.
/// @param location where to create the link.
/// @return nothing on success, or an I/O error such as `AlreadyExists`.
VIOLET_API
NOELDOC_EXPERIMENTAL_SINCE("current")
auto Symlink(PathRef target, PathRef location) -> Result<void>;

/// Returns what the symbolic link at `path` points to, as it was stored.
///
/// The target isn't resolved or checked to exist. Use [`Canonicalize`] for the final path.
///
/// @param path the link to read.
/// @return the link's target, or an I/O error such as `InvalidInput` if `path` isn't a link.
VIOLET_API
NOELDOC_EXPERIMENTAL_SINCE("current")
auto ReadLink(PathRef path) -> Result<Path>;

} // namespace violet::fs::experimental
