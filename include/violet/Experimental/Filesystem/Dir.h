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

#include <violet/Container/Optional.h>
#include <violet/Experimental/Filesystem/FileAttribute.h>
#include <violet/Experimental/Filesystem/FileType.h>
#include <violet/Experimental/Filesystem/Metadata.h>
#include <violet/Experimental/Language/Cast.h>
#include <violet/Experimental/Pair.h>
#include <violet/Experimental/Unique.h>
#include <violet/Filesystem/Path.h>
#include <violet/IO/Experimental/Error.h>
#include <violet/Iterator.h>

namespace violet::fs::experimental {

struct OpenOptions;
struct FileSystem;
struct File;
struct Dir;

/// One entry in a directory, yielded by [`DirEntries`].
///
/// An entry is a plain value. It doesn't keep the directory open, and it can't go stale in a
/// way that matters: to look at the entry, pass [`DirEntry::Name`] to the [`Dir`] it came from,
/// such as with [`Dir::MetadataAt`] or [`Dir::OpenFile`].
struct VIOLET_API NOELDOC_EXPERIMENTAL_SINCE("current") DirEntry final {
    /// The entry's name, relative to the directory it came from. Never `.` or `..`.
    String Name;

    /// The entry's type, if the backend learned it while listing the directory.
    ///
    /// ## Remarks
    /// This is `Nothing` when finding out would take an extra call, for example on Linux
    /// filesystems that report `DT_UNKNOWN`. Use [`Dir::MetadataAt`] in that case. For a
    /// symbolic link, this is the type of the link itself, not of what it points to.
    Optional<FileType> Type;
};

/// What a backend implements to produce the entries of a directory.
///
/// Users never see this type directly: [`Dir::Entries`] wraps it in [`DirEntries`], which gives
/// them every [`Iterator`] combinator. Backends subclass `DirStream` and implement
/// [`DirStream::NextEntry`].
///
/// ## Remarks
/// A stream must not yield `.` or `..`. It may or may not see entries that are added or
/// removed while it is being read, but it must yield each entry that stays in the directory
/// exactly once.
struct VIOLET_API NOELDOC_EXPERIMENTAL_SINCE("current") DirStream {
    /// The value a stream yields: an entry, or the error from reading it.
    using Item = io::experimental::Result<DirEntry>;

    virtual ~DirStream() = default;

    /// Reads the next entry, or returns `Nothing` once every entry has been yielded.
    ///
    /// An error doesn't have to end the stream. If the backend can continue after one, the next
    /// call moves on to the next entry.
    ///
    /// @return the next entry, an I/O error, or `Nothing` at the end.
    virtual auto NextEntry() -> Optional<Item> = 0;

protected:
    VIOLET_IMPLICIT DirStream() = default;
    VIOLET_DISALLOW_COPY(DirStream);
    VIOLET_IMPLICIT_MOVE(DirStream);
};

/// An iterator over the entries of a [`Dir`], returned by [`Dir::Entries`].
///
/// Each item is a [`DirEntry`], or an I/O error if that entry couldn't be read.
///
/// ## Example
/// ```cpp
/// auto entries = dir.Entries();
/// VIOLET_ASSERT(entries, "failed to list directory");
///
/// while (auto item = entries->Next()) {
///     VIOLET_ASSERT(*item, "failed to read entry");
///     std::cout << (*item)->Name << '\n';
/// }
/// ```
struct VIOLET_API NOELDOC_EXPERIMENTAL_SINCE("current") DirEntries final: public Iterator<DirEntries> {
    /// The value this iterator yields: an entry, or the error from reading it.
    using Item = DirStream::Item;

    /// Wraps a backend's stream. Backends call this from their [`Dir::Entries`] override.
    ///
    /// @param stream the stream to read entries from. It must not be empty.
    VIOLET_EXPLICIT DirEntries(violet::experimental::ptr::Unique<DirStream> stream)
        : n_stream(VIOLET_MOVE(stream))
    {
    }

    /// Returns the next entry, or `Nothing` once every entry has been yielded.
    auto Next() -> Optional<Item>
    {
        return this->n_stream->NextEntry();
    }

private:
    violet::experimental::ptr::Unique<DirStream> n_stream;
};

/// How [`Dir::Walk`] walks a directory tree.
struct VIOLET_API NOELDOC_EXPERIMENTAL_SINCE("current") WalkOptions final {
    /// The deepest level to descend to, where `1` lists only the directory's own entries.
    /// `Nothing` walks the whole tree.
    Optional<UInt32> MaxDepth;

    /// Whether to descend into symbolic links that point to directories.
    ///
    /// ## Remarks
    /// When this is set, the walker remembers the directories above the current one and yields
    /// [`ErrorKind::FilesystemLoop`] instead of descending into one of them again. That check
    /// needs [`posix::Metadata`], so on backends without it, set [`MaxDepth`] as well.
    bool FollowSymlinks = false;
};

/// One entry yielded by [`WalkDirs`].
struct VIOLET_API NOELDOC_EXPERIMENTAL_SINCE("current") WalkEntry final {
    /// The entry's path, relative to the directory the walk started from.
    violet::filesystem::Path Path;

    /// The entry's type. A symbolic link reports [`FileType::Symlink`] even when
    /// [`WalkOptions::FollowSymlinks`] descends into it.
    FileType Type;

    /// How deep the entry is: `1` for the starting directory's own entries.
    UInt32 Depth = 1;
};

/// An iterator that walks a directory tree depth-first, returned by [`Dir::Walk`].
///
/// Each directory is yielded before its contents. Entries inside one directory come in no
/// particular order.
///
/// ## Remarks
/// If the walker can't open a directory to descend into it, it yields the directory's entry
/// first and the error on the next call. Nothing is silently skipped, and the walk continues
/// after an error.
///
/// The walker owns every directory handle it opens, so it stays valid after the [`Dir`] it
/// came from is closed or destroyed.
///
/// ## Example
/// ```cpp
/// auto walk = dir.Walk();
/// VIOLET_ASSERT(walk, "failed to start walking");
///
/// while (auto item = walk->Next()) {
///     VIOLET_ASSERT(*item, "failed to read an entry");
///     if ((*item)->Path.Filename() == ".git") {
///         walk->SkipCurrentDir();
///         continue;
///     }
///
///     std::cout << (*item)->Path << '\n';
/// }
/// ```
struct VIOLET_API NOELDOC_EXPERIMENTAL_SINCE("current") WalkDirs final: public Iterator<WalkDirs> {
    /// The value this iterator yields: an entry, or the error from reading it.
    using Item = io::experimental::Result<WalkEntry>;

    /// Returns the next entry, or `Nothing` once the whole tree has been walked.
    auto Next() -> Optional<Item>;

    /// Skips the rest of a directory.
    ///
    /// If the last yielded entry was a directory that the walker descended into, its contents are
    /// skipped. Otherwise the rest of the directory holding that entry is skipped.
    void SkipCurrentDir() noexcept;

    /// Ends the walk: every later call to [`Next`] returns `Nothing`.
    void StopTraversing() noexcept;

private:
    friend struct Dir;

    struct Frame final {
        violet::experimental::ptr::Unique<Dir> Handle;
        DirEntries Entries;
        violet::filesystem::Path Prefix;
        Optional<violet::experimental::Pair<UInt64, UInt64>> Id; // (device, inode); only filled when following symlinks
    };

    VIOLET_EXPLICIT WalkDirs(WalkOptions options) noexcept
        : n_options(options)
    {
    }

    auto push(Dir& parent, violet::filesystem::PathRef name, violet::filesystem::Path prefix)
        -> io::experimental::Result<void>;

    Vec<Frame> n_stack;
    Optional<io::experimental::Error> n_pending;
    WalkOptions n_options;
    bool n_descended = false;
};

/// An open directory on some [`FileSystem`].
///
/// A `Dir` is a handle, not a path. Every path passed to it is resolved relative to the
/// directory itself, so it keeps working even if the directory is renamed or moved after it was
/// opened.
///
/// ## Remarks
/// Paths can't leave the directory: an absolute path, or a `..` that climbs above the
/// directory, fails with `InvalidInput`. That makes a `Dir` safe to hand to code that should
/// only touch what's inside it.
///
/// A backend implements the pure virtual methods. The rest fall into two groups:
///
/// * [`Dir::CreateDirAll`], [`Dir::RemoveAll`] and [`Dir::TryExists`] have portable defaults
///   built on the required methods. Override them if the backend has a faster way.
/// * [`Dir::SetPermissions`], [`Dir::Symlink`] and [`Dir::ReadLink`] fail with `Unsupported`
///   unless the backend overrides them.
///
/// To reach backend-specific features, cast with [`Cast`] or [`DynamicCast`], for example
/// `DynamicCast<OSDir>(dir)`.
///
/// ## Example
/// ```cpp
/// violet::experimental::ptr::Unique<violet::fs::experimental::Dir> dir = /* ... */;
///
/// VIOLET_ASSERT(dir->CreateDirAll("logs/2026"), "failed to create directories");
/// VIOLET_ASSERT(dir->Rename("app.log", *dir, "logs/2026/app.log"), "failed to move log");
///
/// auto md = dir->MetadataAt("logs/2026/app.log");
/// VIOLET_ASSERT(md && md->Type.File(), "expected a regular file");
/// ```
struct VIOLET_API NOELDOC_EXPERIMENTAL_SINCE("current") Dir: public violet::experimental::Typed {
    virtual ~Dir() = default;

    /// Returns `true` if this directory was opened from `fs`.
    ///
    /// Backends use this to check that two directories belong to the same filesystem before an
    /// operation that involves both, such as [`Dir::Rename`].
    ///
    /// @param fs the filesystem to compare against.
    /// @return `true` if `fs` is the filesystem this directory belongs to.
    [[nodiscard]]
    virtual auto Owns(const FileSystem& fs) const noexcept -> bool = 0;

    /// Opens the file at `path`, relative to this directory.
    ///
    /// ## Example
    /// ```cpp
    /// auto file = dir.OpenFile("config.toml", OpenOptions().Read());
    /// VIOLET_ASSERT(file, "failed to open config.toml");
    /// ```
    ///
    /// @param path the file to open, relative to this directory.
    /// @param options how to open it: for reading, writing, creating, and so on.
    /// @param attrs attributes to set if the file gets created.
    /// @return the opened file, or an I/O error.
    [[nodiscard]]
    virtual auto OpenFile(violet::filesystem::PathRef path, const OpenOptions& options, FileAttributes attrs = {})
        -> io::experimental::Result<violet::experimental::ptr::Unique<File>> = 0;

    /// Opens the directory at `path`, relative to this one.
    ///
    /// The returned `Dir` is independent of this one: closing either doesn't affect the other.
    ///
    /// @param path the directory to open, relative to this one.
    /// @return the opened directory, or an I/O error such as `NotADirectory`.
    [[nodiscard]]
    virtual auto OpenDir(violet::filesystem::PathRef path)
        -> io::experimental::Result<violet::experimental::ptr::Unique<Dir>> = 0;

    /// Returns an iterator over the entries of this directory.
    ///
    /// The entries come in no particular order, and `.` and `..` are never included. Every call
    /// starts from the beginning, and iterators don't affect each other.
    ///
    /// @return an iterator over the entries, or an I/O error if the directory couldn't be read.
    [[nodiscard]]
    virtual auto Entries() -> io::experimental::Result<DirEntries> = 0;

    /// Returns the metadata of this directory.
    ///
    /// @return the metadata, or an I/O error.
    [[nodiscard]]
    virtual auto Metadata() -> io::experimental::Result<struct Metadata> = 0;

    /// Returns the metadata of the entry at `path`, relative to this directory.
    ///
    /// ## Example
    /// ```cpp
    /// auto md = dir.MetadataAt("current", SymlinkResolution::NoFollow);
    /// VIOLET_ASSERT(md, "failed to stat `current`");
    ///
    /// if (md->Type.Symlink()) {
    ///     // `current` is a link; its target wasn't looked at
    /// }
    /// ```
    ///
    /// @param path the entry to look at, relative to this directory.
    /// @param resolution whether to follow `path` if it is a symbolic link.
    /// @return the metadata, or an I/O error such as `NotFound`.
    [[nodiscard]]
    virtual auto MetadataAt(violet::filesystem::PathRef path, SymlinkResolution resolution = SymlinkResolution::Follow)
        -> io::experimental::Result<struct Metadata> = 0;

    /// Creates a directory at `path`, relative to this one.
    ///
    /// The parent must already exist. Use [`Dir::CreateDirectories`] to create missing parents too.
    ///
    /// @param path the directory to create.
    /// @param attrs attributes to set on the new directory.
    /// @return nothing on success, or an I/O error such as `AlreadyExists` or `NotFound`.
    virtual auto CreateDirectory(violet::filesystem::PathRef path, FileAttributes attrs = {})
        -> io::experimental::Result<void> = 0;

    /// Removes the file at `path`, relative to this directory.
    ///
    /// If `path` is a symbolic link, the link itself is removed, not what it points to.
    ///
    /// @param path the file to remove.
    /// @return nothing on success, or an I/O error such as `NotFound` or `IsADirectory`.
    virtual auto RemoveFile(violet::filesystem::PathRef path) -> io::experimental::Result<void> = 0;

    /// Removes the empty directory at `path`, relative to this one.
    ///
    /// Use [`Dir::RemoveAll`] to remove a directory along with everything in it.
    ///
    /// @param path the directory to remove.
    /// @return nothing on success, or an I/O error such as `DirectoryNotEmpty`.
    virtual auto RemoveDirectory(violet::filesystem::PathRef path) -> io::experimental::Result<void> = 0;

    /// Renames `from` in this directory to `to` in `target`.
    ///
    /// If `to` already exists, it is replaced. `target` may be this directory.
    ///
    /// ## Remarks
    /// `target` must belong to the same filesystem as this directory (see [`Dir::Owns`]).
    /// Otherwise this fails with `CrossesDevices`. To move an entry between filesystems, copy it
    /// and remove the original.
    ///
    /// @param from the entry to rename, relative to this directory.
    /// @param target the directory to move it into.
    /// @param to the new name, relative to `target`.
    /// @return nothing on success, or an I/O error.
    virtual auto Rename(violet::filesystem::PathRef from, Dir& target, violet::filesystem::PathRef to)
        -> io::experimental::Result<void> = 0;

    /// Closes this directory.
    ///
    /// Files and directories opened from it stay open. After this, every operation on this
    /// `Dir` fails.
    ///
    /// @return nothing on success, or an I/O error.
    virtual auto Close() -> io::experimental::Result<void> = 0;

    /// Creates the directory at `path` and any parents that are missing.
    ///
    /// Succeeds without doing anything if `path` is already a directory. If another process
    /// creates the same directory at the same time, that also counts as success.
    ///
    /// @param path the directory to create, relative to this one.
    /// @return nothing on success, or an I/O error, such as `AlreadyExists` when `path` exists
    ///         but isn't a directory.
    virtual auto CreateDirectories(violet::filesystem::PathRef path) -> io::experimental::Result<void>;

    /// Removes the entry at `path` and, if it's a directory, everything inside it.
    ///
    /// ## Remarks
    /// Symbolic links are never followed: a link is removed as an entry, and what it points to is
    /// left alone. Entries that disappear while this runs are skipped. If an entry can't be
    /// removed, this stops and returns that error, leaving whatever wasn't removed yet in place.
    ///
    /// @param path the entry to remove, relative to this directory.
    /// @return nothing on success, or an I/O error.
    virtual auto RemoveAllDirs(violet::filesystem::PathRef path) -> io::experimental::Result<void>;

    /// Returns whether an entry exists at `path`.
    ///
    /// Symbolic links are followed, so a link whose target is missing counts as not existing.
    ///
    /// ## Remarks
    /// Only `NotFound` becomes `false`. Any other error, such as `PermissionDenied`, is returned
    /// as an error, because the honest answer then is "unknown".
    ///
    /// @param path the entry to check, relative to this directory.
    /// @return `true` if it exists, `false` if it doesn't, or an I/O error.
    [[nodiscard]]
    virtual auto TryExists(violet::filesystem::PathRef path) -> io::experimental::Result<bool>;

    /// Sets the permissions of the entry at `path`.
    ///
    /// Fails with `Unsupported` unless the backend overrides it.
    ///
    /// @param path the entry to change, relative to this directory.
    /// @param perms the new permissions.
    /// @return nothing on success, or an I/O error.
    virtual auto SetPermissions(violet::filesystem::PathRef, Permissions) -> io::experimental::Result<void>
    {
        return Err(VIOLET_IO_ERROR(Unsupported, "`Dir::SetPermissions`: operation not supported"));
    }

    /// Creates a symbolic link at `link` that points to `original`.
    ///
    /// `original` is stored as written and isn't checked: it may be missing, and if it's
    /// relative, it is resolved from the link's own location when the link is followed.
    ///
    /// Fails with `Unsupported` unless the backend overrides it.
    ///
    /// @param original what the link points to.
    /// @param link where to create the link, relative to this directory.
    /// @return nothing on success, or an I/O error such as `AlreadyExists`.
    virtual auto Symlink(violet::filesystem::PathRef, violet::filesystem::PathRef) -> io::experimental::Result<void>
    {
        return Err(VIOLET_IO_ERROR(Unsupported, "`Dir::Symlink`: operation not supported"));
    }

    /// Returns what the symbolic link at `path` points to.
    ///
    /// The target is returned as stored, without resolving it.
    ///
    /// Fails with `Unsupported` unless the backend overrides it.
    ///
    /// @param path the link to read, relative to this directory.
    /// @return the link's target, or an I/O error such as `InvalidInput` if `path` isn't a link.
    [[nodiscard]] virtual auto ReadLink(violet::filesystem::PathRef)
        -> io::experimental::Result<violet::filesystem::Path>
    {
        return Err(VIOLET_IO_ERROR(Unsupported, "`Dir::ReadLink`: operation not supported"));
    }

    /// Walks the tree under this directory, depth-first.
    ///
    /// Paths in the yielded entries are relative to this directory. The directory itself isn't
    /// yielded.
    ///
    /// @param options how deep to go and whether to follow symbolic links.
    /// @return an iterator over the tree, or an I/O error if this directory couldn't be read.
    [[nodiscard]]
    auto Walk(WalkOptions options = {}) -> io::experimental::Result<WalkDirs>;

protected:
    VIOLET_IMPLICIT Dir() = default;
    VIOLET_IMPLICIT_MOVE(Dir);
    VIOLET_DISALLOW_COPY(Dir);
};

} // namespace violet::fs::experimental
