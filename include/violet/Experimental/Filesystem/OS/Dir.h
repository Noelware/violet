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

#include <violet/Experimental/Filesystem/Dir.h>
#include <violet/Experimental/Filesystem/Extensions/XAttr.h>
#include <violet/IO/Experimental/Descriptor.h>

namespace violet::fs::experimental {

/// A [`Dir`] on the local filesystem, backed by a directory file descriptor that it owns.
///
/// Every path is resolved relative to this directory with the `*at` family of system calls
/// (`openat`, `fstatat`, `mkdirat`, `unlinkat`, `renameat`, ...). Because the directory is held
/// open, operations keep working even if the directory is renamed or moved afterwards.
///
/// Besides the [`Dir`] interface, it adds things that only make sense for OS directories:
/// borrowing the descriptor through [`AsFd`], flushing entries to disk with [`OSDir::Sync()`],
/// extended attributes, and giving up ownership with [`OSDir::IntoRawFd()`].
///
/// ## Remarks
/// `OSDir` is move-only. A moved-from `OSDir` holds an invalid descriptor:
/// [`OSDir::Valid()`] returns `false`, and every operation on it fails.
///
/// ## Example
/// ```cpp
/// #include <violet/Experimental/Filesystem/OS/Dir.h>
/// #include <fcntl.h>
///
/// using violet::fs::experimental::OSDir;
///
/// auto dir = OSDir::FromRaw(::open("/var/lib/violet", O_RDONLY | O_DIRECTORY | O_CLOEXEC));
/// VIOLET_ASSERT(dir.Valid(), "failed to open directory");
///
/// VIOLET_ASSERT(dir.CreateDirAll("cache/thumbnails"), "failed to create directories");
///
/// auto exists = dir.TryExists("cache/thumbnails");
/// VIOLET_ASSERT(exists && *exists, "directory should exist");
/// ```
struct VIOLET_API NOELDOC_EXPERIMENTAL_SINCE("current") OSDir final: public Dir {
    VIOLET_DISALLOW_CONSTRUCTOR(OSDir);
    VIOLET_DISALLOW_COPY(OSDir);
    VIOLET_IMPLICIT_MOVE(OSDir);

    /// Closes the underlying descriptor, if it is still valid.
    ///
    /// Errors from closing are ignored. Call [`OSDir::Close()`] yourself to see them.
    ~OSDir() override;

    /// Takes ownership of a raw directory descriptor and wraps it in an `OSDir`.
    ///
    /// From now on, the returned `OSDir` is responsible for closing `fd`. Don't close it
    /// yourself or give it to another owner.
    ///
    /// ## Remarks
    /// No check is done on `fd`. It should have been opened with `O_DIRECTORY`. If it refers to
    /// something other than a directory, the operations fail with `NotADirectory`.
    ///
    /// @param fd the directory descriptor to take ownership of
    /// @return an `OSDir` that owns `fd`
    [[nodiscard("dropping the result closes the fd")]]
    static auto FromRaw(io::experimental::RawFd fd) noexcept -> OSDir;

    VIOLET_IMPLEMENTS_TYPE(OSDir);

    NOELDOC_SEE("violet::fs::experimental::Dir::Owns(const violet::fs::experimental::FileSystem&)")
    [[nodiscard]] auto Owns(const FileSystem& fs) const noexcept -> bool override;

    NOELDOC_SEE("violet::fs::experimental::Dir::OpenFile(violet::filesystem::PathRef, const "
                "violet::fs::experimental::OpenOptions&, violet::fs::experimental::FileAttributes)")
    [[nodiscard]] auto OpenFile(violet::filesystem::PathRef path, const OpenOptions& options, FileAttributes attrs = {})
        -> io::experimental::Result<violet::experimental::ptr::Unique<File>> override;

    NOELDOC_SEE("violet::fs::experimental::Dir::OpenDir(violet::filesystem::PathRef)")
    [[nodiscard]] auto OpenDir(violet::filesystem::PathRef path)
        -> io::experimental::Result<violet::experimental::ptr::Unique<Dir>> override;

    NOELDOC_SEE("violet::fs::experimental::Dir::Entries()")
    [[nodiscard]] auto Entries() -> io::experimental::Result<DirEntries> override;

    NOELDOC_SEE("violet::fs::experimental::Dir::Metadata()")
    [[nodiscard]] auto Metadata() -> io::experimental::Result<struct Metadata> override;

    NOELDOC_SEE("violet::fs::experimental::Dir::MetadataAt(violet::filesystem::PathRef, "
                "violet::fs::experimental::SymlinkResolution)")
    [[nodiscard]] auto MetadataAt(violet::filesystem::PathRef path,
        SymlinkResolution resolution = SymlinkResolution::Follow) -> io::experimental::Result<struct Metadata> override;

    NOELDOC_SEE("violet::fs::experimental::Dir::CreateDir(violet::filesystem::PathRef, "
                "violet::fs::experimental::FileAttributes)")
    auto CreateDirectory(violet::filesystem::PathRef path, FileAttributes attrs = {})
        -> io::experimental::Result<void> override;

    NOELDOC_SEE("violet::fs::experimental::Dir::RemoveFile(violet::filesystem::PathRef)")
    auto RemoveFile(violet::filesystem::PathRef path) -> io::experimental::Result<void> override;

    NOELDOC_SEE("violet::fs::experimental::Dir::RemoveDirectory(violet::filesystem::PathRef)")
    auto RemoveDirectory(violet::filesystem::PathRef path) -> io::experimental::Result<void> override;

    NOELDOC_SEE("violet::fs::experimental::Dir::Rename(violet::filesystem::PathRef, violet::fs::experimental::Dir&, "
                "violet::filesystem::PathRef)")
    auto Rename(violet::filesystem::PathRef from, Dir& target, violet::filesystem::PathRef to)
        -> io::experimental::Result<void> override;

    NOELDOC_SEE("violet::fs::experimental::Dir::Close()")
    auto Close() -> io::experimental::Result<void> override;

    NOELDOC_SEE("violet::fs::experimental::Dir::SetPermissions(violet::filesystem::PathRef, "
                "violet::fs::experimental::Permissions)")
    auto SetPermissions(violet::filesystem::PathRef path, Permissions perms) -> io::experimental::Result<void> override;

    NOELDOC_SEE("violet::fs::experimental::Dir::Symlink(violet::filesystem::PathRef, violet::filesystem::PathRef)")
    auto Symlink(violet::filesystem::PathRef original, violet::filesystem::PathRef link)
        -> io::experimental::Result<void> override;

    NOELDOC_SEE("violet::fs::experimental::Dir::ReadLink(violet::filesystem::PathRef)")
    [[nodiscard]] auto ReadLink(violet::filesystem::PathRef path)
        -> io::experimental::Result<violet::filesystem::Path> override;

    /// Flushes this directory's entries to disk.
    ///
    /// Creating, renaming or removing an entry only changes the directory in memory. If the
    /// system crashes before it's written out, the change can be lost even though the files
    /// themselves were synced. Call this after such changes when they must survive a crash.
    ///
    /// ## Example
    /// ```cpp
    /// // write "config.toml.tmp" and sync it, then atomically replace the old file:
    /// VIOLET_ASSERT(dir.Rename("config.toml.tmp", dir, "config.toml"), "failed to rename");
    /// VIOLET_ASSERT(dir.Sync(), "failed to sync directory");
    /// ```
    ///
    /// @return nothing on success, or an I/O error.
    auto Sync() const -> io::experimental::Result<void>;

    /// Returns `true` if this directory still owns a valid descriptor.
    ///
    /// This returns `false` after [`OSDir::Close()`] or [`OSDir::IntoRawFd()`], on a
    /// moved-from directory, or when [`OSDir::FromRaw()`] got an invalid descriptor.
    [[nodiscard]]
    auto Valid() const noexcept -> bool
    {
        return this->n_fd.Valid();
    }

    /// Returns an iterator over every extended attribute on this directory.
    ///
    /// The same as [`ext::XAttrs`], using this directory's descriptor. The iterator borrows the
    /// descriptor, so don't close or destroy this `OSDir` while the iterator is still in use.
    ///
    /// @return an iterator over `(key, value)` pairs, or an I/O error if the keys couldn't be listed.
    [[nodiscard]]
    auto XAttrs() const -> io::experimental::Result<ext::xattr::Iter>
    {
        return ext::XAttrs(this->Borrow());
    }

    /// Returns the value of the extended attribute `key` on this directory, or `Nothing` if it isn't set.
    ///
    /// The same as [`ext::GetXAttr`], using this directory's descriptor.
    ///
    /// @param key the attribute's name, such as `user.mime_type`.
    /// @return the attribute's value, `Nothing` if it isn't set, or an I/O error.
    [[nodiscard]]
    auto GetXAttr(Str key) const -> io::experimental::Result<Optional<Vec<UInt8>>>
    {
        return ext::GetXAttr(this->Borrow(), key);
    }

    /// Sets the extended attribute `key` on this directory to `data`.
    ///
    /// The same as [`ext::SetXAttr`], using this directory's descriptor.
    ///
    /// @param key the attribute's name, such as `user.mime_type`.
    /// @param data the bytes to store. It may be empty.
    /// @return nothing on success, or an I/O error.
    auto SetXAttr(Str key, Span<const UInt8> data) const -> io::experimental::Result<void>
    {
        return ext::SetXAttr(this->Borrow(), key, data);
    }

    /// Removes the extended attribute `key` from this directory.
    ///
    /// The same as [`ext::RemoveXAttr`], using this directory's descriptor.
    ///
    /// @param key the attribute's name, such as `user.mime_type`.
    /// @return nothing on success, or an I/O error.
    auto RemoveXAttr(Str key) const -> io::experimental::Result<void>
    {
        return ext::RemoveXAttr(this->Borrow(), key);
    }

    /// Lends out the underlying descriptor without giving up ownership.
    ///
    /// This is what makes `OSDir` satisfy [`AsFd`]. The returned handle is only valid while
    /// this `OSDir` is alive and has not been closed.
    [[nodiscard]]
    auto Borrow() const noexcept -> io::experimental::Descriptor::Borrowed
    {
        return this->n_fd.Borrow();
    }

    /// Gives up ownership of the underlying descriptor and returns it.
    ///
    /// After this call, the caller is responsible for closing the descriptor, and this `OSDir`
    /// no longer owns one.
    ///
    /// @return the raw descriptor that this directory owned
    [[nodiscard("the returned fd must be closed")]]
    auto IntoRawFd() && noexcept -> io::experimental::RawFd
    {
        return VIOLET_MOVE(this->n_fd).IntoRawFd();
    }

    /// Returns `true` if this directory still owns a valid descriptor; same as [`OSDir::Valid()`].
    VIOLET_EXPLICIT operator bool() const noexcept
    {
        return this->Valid();
    }

private:
    VIOLET_EXPLICIT OSDir(io::experimental::Descriptor fd) noexcept
        : n_fd(VIOLET_MOVE(fd))
    {
    }

    io::experimental::Descriptor n_fd;
};

static_assert(io::experimental::AsFd<OSDir>);

} // namespace violet::fs::experimental
