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

#include <violet/Experimental/Filesystem/Extensions/XAttr.h>
#include <violet/Experimental/Filesystem/File.h>
#include <violet/Filesystem/File.h>
#include <violet/IO/Experimental/Descriptor.h>

namespace violet::fs::experimental {

/// An RAII guard that holds a lock on an [`OSFile`] for as long as it lives.
///
/// Get one from [`OSFile::NewScopedLock()`] or [`OSFile::NewSharedScopeLock()`].
/// When the guard is destroyed, it releases the lock.
///
/// ## Remarks
/// The guard keeps a *borrowed* descriptor, not a pointer to the [`OSFile`]. The
/// lock belongs to the open file, so moving the [`OSFile`] while a guard is alive
/// is fine. The guard must not outlive the descriptor: once the file is closed or
/// destroyed, the guard refers to an fd that is no longer valid.
///
/// ## Example
/// ```cpp
/// #include <violet/Experimental/Filesystem/OS/File.h>
/// #include <fcntl.h>
///
/// using violet::fs::experimental::OSFile;
///
/// auto file = OSFile::FromRaw(::open("/tmp/violet.lock", O_RDWR | O_CREAT, 0644));
/// VIOLET_ASSERT(file.Valid(), "failed to open file");
///
/// {
///     auto guard = file.NewScopedLock();
///     VIOLET_ASSERT(guard, "failed to lock file");
///
///     // ... exclusive access to the file ...
/// } // lock is released here
/// ```
struct VIOLET_API NOELDOC_EXPERIMENTAL_SINCE("current") OSFileScopeLock final {
    VIOLET_DISALLOW_CONSTRUCTOR(OSFileScopeLock);
    VIOLET_DISALLOW_COPY(OSFileScopeLock);
    VIOLET_DISALLOW_MOVE_ASSIGNMENT(OSFileScopeLock);

    /// Takes over the lock held by `other`, which no longer unlocks anything.
    VIOLET_IMPLICIT OSFileScopeLock(OSFileScopeLock&& other) noexcept
        : n_fd(std::exchange(other.n_fd, io::experimental::Descriptor::Borrowed{}))
    {
    }

    /// Releases the lock held on the file.
    ///
    /// If unlocking fails, the error is ignored. Call [`OSFile::Unlock()`] yourself
    /// if you need to see it.
    ~OSFileScopeLock();

private:
    friend struct OSFile;

    VIOLET_EXPLICIT OSFileScopeLock(io::experimental::Descriptor::Borrowed fd) noexcept
        : n_fd(fd)
    {
    }

    io::experimental::Descriptor::Borrowed n_fd;
};

/// A [`File`] on the local filesystem, backed by a file descriptor that it owns.
///
/// `OSFile` owns its descriptor and closes it on destruction. Besides the
/// [`File`] interface, it adds things that only make sense for OS files: file
/// locking, borrowing the descriptor through [`AsFd`], and giving up ownership
/// with [`OSFile::IntoRawFd()`].
///
/// ## Remarks
/// `OSFile` is move-only. A moved-from `OSFile` holds an invalid descriptor:
/// [`OSFile::Valid()`] returns `false`, and every I/O operation on it fails.
///
/// ## Example
/// ```cpp
/// #include <violet/Experimental/Filesystem/OS/File.h>
/// #include <fcntl.h>
///
/// using violet::fs::experimental::OSFile;
///
/// auto file = OSFile::FromRaw(::open("/tmp/violet.txt", O_RDWR | O_CREAT | O_TRUNC, 0644));
/// VIOLET_ASSERT(file.Valid(), "failed to open file");
///
/// auto written = file.Write(violet::Span<const violet::UInt8>(reinterpret_cast<const violet::UInt8*>("hello"), 5));
/// VIOLET_ASSERT(written, "failed to write");
/// VIOLET_ASSERT(*written == 5, "short write");
/// ```
struct VIOLET_API NOELDOC_EXPERIMENTAL_SINCE("current") OSFile final: public fs::experimental::File {
    VIOLET_DISALLOW_CONSTRUCTOR(OSFile);
    VIOLET_DISALLOW_COPY(OSFile);
    VIOLET_IMPLICIT_MOVE(OSFile);

    /// Closes the underlying descriptor, if it is still valid.
    ///
    /// Errors from closing are ignored. Call [`OSFile::Close()`] yourself to see
    /// them.
    ~OSFile() override;

    /// Takes ownership of a raw file descriptor and wraps it in an `OSFile`.
    ///
    /// From now on, the returned `OSFile` is responsible for closing `fd`. Don't
    /// close it yourself or give it to another owner.
    ///
    /// ## Remarks
    /// No check is done on `fd`. If you pass an invalid descriptor, you get an
    /// `OSFile` for which [`OSFile::Valid()`] returns `false`.
    ///
    /// @param fd the file descriptor to take ownership of
    /// @return an `OSFile` that owns `fd`
    static auto FromRaw(io::experimental::RawFd fd) noexcept -> OSFile;

    VIOLET_IMPLEMENTS_TYPE(OSFile);

    NOELDOC_SEE("violet::fs::experimental::File::Metadata()")
    [[nodiscard]] auto Metadata() -> io::experimental::Result<violet::fs::experimental::Metadata> override;

    NOELDOC_SEE("violet::fs::experimental::File::SetLength(violet::UInt64)")
    [[nodiscard]] auto SetLength(UInt64 size) -> io::experimental::Result<void> override;

    NOELDOC_SEE("violet::fs::experimental::File::Close()")
    auto Close() -> io::experimental::Result<void> override;

    NOELDOC_SEE("violet::fs::experimental::File::Read(violet::Span<violet::UInt8>)")
    [[nodiscard]] auto Read(Span<UInt8> buf) -> io::experimental::Result<UInt> override;

    NOELDOC_SEE("violet::fs::experimental::File::Write(violet::Span<const violet::UInt8>)")
    [[nodiscard]] auto Write(Span<const UInt8> buf) -> io::experimental::Result<UInt> override;

    NOELDOC_SEE("violet::fs::experimental::File::Seek(violet::io::experimental::SeekFrom)")
    [[nodiscard]] auto Seek(io::experimental::SeekFrom pos) -> io::experimental::Result<violet::UInt64> override;

    NOELDOC_SEE("violet::fs::experimental::File::ReadAt(violet::Span<violet::UInt8>, violet::UInt64)")
    [[nodiscard]] auto ReadAt(Span<UInt8> buf, UInt64 offset) -> io::experimental::Result<UInt> override;

    NOELDOC_SEE("violet::fs::experimental::File::WriteAt(violet::Span<const violet::UInt8>, violet::UInt64)")
    [[nodiscard]] auto WriteAt(Span<const UInt8> buf, UInt64 offset) -> io::experimental::Result<UInt> override;

    NOELDOC_SEE("violet::fs::experimental::File::Sync()")
    [[nodiscard]] auto Sync() -> io::experimental::Result<void> override;

    NOELDOC_SEE("violet::fs::experimental::File::SyncData()")
    [[nodiscard]] auto SyncData() -> io::experimental::Result<void> override;

    NOELDOC_SEE("violet::fs::experimental::File::SetPermissions(violet::fs::experimental::Permissions)")
    [[nodiscard]] auto SetPermissions(Permissions permissions) -> io::experimental::Result<void> override;

    NOELDOC_SEE("violet::fs::experimental::File::SetTimes(violet::Optional<violet::experimental::chrono::TimePoint>, "
                "violet::Optional<violet::experimental::chrono::TimePoint>)")
    [[nodiscard]] auto SetTimes(Optional<violet::experimental::chrono::TimePoint> accessed,
        Optional<violet::experimental::chrono::TimePoint> modified) -> io::experimental::Result<void> override;

    NOELDOC_SEE("violet::fs::experimental::File::TryClone()")
    [[nodiscard]] auto TryClone() const -> io::experimental::Result<violet::experimental::ptr::Unique<File>> override;

    /// Returns `true` if this file still owns a valid descriptor.
    ///
    /// This returns `false` after [`OSFile::Close()`] or [`OSFile::IntoRawFd()`],
    /// on a moved-from file, or when [`OSFile::FromRaw()`] got an invalid descriptor.
    [[nodiscard]]
    auto Valid() const noexcept -> bool
    {
        return this->n_fd.Valid();
    }

    /// Takes an exclusive lock on this file, waiting until it can be acquired.
    ///
    /// ## Remarks
    /// Depending on the platform, the lock may be advisory: it only affects other
    /// processes that also take locks. It belongs to the open file, not to this
    /// `OSFile` object, so it stays in place across moves and is released when the
    /// descriptor is closed.
    ///
    /// Prefer [`OSFile::NewScopedLock()`] so the lock is released automatically.
    ///
    /// @return an error if the lock could not be acquired
    auto Lock() const noexcept -> io::experimental::Result<void>;

    /// Takes a shared lock on this file, waiting until it can be acquired.
    ///
    /// Several shared locks can be held at the same time, but none of them can be
    /// held alongside an exclusive lock from [`OSFile::Lock()`].
    ///
    /// ## Remarks
    /// The same notes as [`OSFile::Lock()`] apply.
    ///
    /// @return an error if the lock could not be acquired
    auto SharedLock() const noexcept -> io::experimental::Result<void>;

    /// Releases the lock this file holds, whether shared or exclusive.
    ///
    /// @return an error if the lock could not be released
    auto Unlock() const noexcept -> io::experimental::Result<void>;

    /// Returns whether this file currently holds a lock.
    ///
    /// @return `true` if a lock is held, or an error if the platform could not be asked
    auto Locked() const noexcept -> io::experimental::Result<bool>;

    /// Takes an exclusive lock and returns a guard that releases it when destroyed.
    ///
    /// ## Example
    /// ```cpp
    /// auto guard = file.NewScopedLock();
    /// VIOLET_ASSERT(guard, "failed to lock file");
    /// ```
    ///
    /// @return the guard, or an error if the lock could not be acquired
    [[nodiscard("dropping the guard releases the lock immediately")]]
    auto NewScopedLock() const noexcept -> io::experimental::Result<OSFileScopeLock>;

    /// Takes a shared lock and returns a guard that releases it when destroyed.
    ///
    /// @return the guard, or an error if the lock could not be acquired
    [[nodiscard("dropping the guard releases the lock immediately")]]
    auto NewSharedScopeLock() const noexcept -> io::experimental::Result<OSFileScopeLock>;

    /// Returns an iterator over every extended attribute on this file, yielding each key along
    /// with its value.
    ///
    /// The same as [`ext::XAttrs`], using this file's descriptor.
    ///
    /// ## Remarks
    /// The iterator borrows this file's descriptor. Moving the `OSFile` is fine, but don't close
    /// or destroy it while the iterator is still in use.
    ///
    /// ## Example
    /// ```cpp
    /// auto iter = file.XAttrs();
    /// VIOLET_ASSERT(iter, "failed to list xattrs");
    ///
    /// while (auto item = iter->Next()) {
    ///     VIOLET_ASSERT(*item, "failed to read xattr value");
    ///     auto& [key, value] = **item;
    ///     std::cout << key << " = " << value.size() << " bytes\n";
    /// }
    /// ```
    ///
    /// @return an iterator over `(key, value)` pairs, or an I/O error if the keys couldn't be listed.
    [[nodiscard]]
    auto XAttrs() const -> io::experimental::Result<ext::xattr::Iter>
    {
        return ext::XAttrs(this->Borrow());
    }

    /// Returns the value of the extended attribute `key` on this file, or `Nothing` if it isn't set.
    ///
    /// The same as [`ext::GetXAttr`], using this file's descriptor.
    ///
    /// ## Example
    /// ```cpp
    /// auto value = file.GetXAttr("user.mime_type");
    /// VIOLET_ASSERT(value, "failed to read xattr");
    ///
    /// if (value->HasValue()) {
    ///     // ... use **value ...
    /// }
    /// ```
    ///
    /// @param key the attribute's name, such as `user.mime_type`.
    /// @return the attribute's value, `Nothing` if it isn't set, or an I/O error.
    [[nodiscard]]
    auto GetXAttr(Str key) const -> io::experimental::Result<Optional<Vec<UInt8>>>
    {
        return ext::GetXAttr(this->Borrow(), key);
    }

    /// Sets the extended attribute `key` on this file to `data`, creating it if it doesn't exist
    /// and replacing it if it does.
    ///
    /// The same as [`ext::SetXAttr`], using this file's descriptor.
    ///
    /// ## Remarks
    /// Filesystems limit how large `data` can be. See [`ext::SetXAttr`] for details.
    ///
    /// ## Example
    /// ```cpp
    /// const violet::UInt8 value[] = { 't', 'e', 'x', 't' };
    /// VIOLET_ASSERT(file.SetXAttr("user.mime_type", value), "failed to set xattr");
    /// ```
    ///
    /// @param key the attribute's name, such as `user.mime_type`.
    /// @param data the bytes to store. It may be empty.
    /// @return nothing on success, or an I/O error.
    auto SetXAttr(Str key, Span<const UInt8> data) const -> io::experimental::Result<void>
    {
        return ext::SetXAttr(this->Borrow(), key, data);
    }

    /// Removes the extended attribute `key` from this file.
    ///
    /// The same as [`ext::RemoveXAttr`], using this file's descriptor.
    ///
    /// ## Remarks
    /// Removing an attribute that isn't set is an error: `ENODATA` on Linux and `ENOATTR` on macOS.
    ///
    /// @param key the attribute's name, such as `user.mime_type`.
    /// @return nothing on success, or an I/O error.
    auto RemoveXAttr(Str key) const -> io::experimental::Result<void>
    {
        return ext::RemoveXAttr(this->Borrow(), key);
    }

    /// Lends out the underlying descriptor without giving up ownership.
    ///
    /// This is what makes `OSFile` satisfy [`AsFd`]. The returned handle is only
    /// valid while this `OSFile` is alive and has not been closed.
    [[nodiscard]]
    auto Borrow() const noexcept -> io::experimental::Descriptor::Borrowed
    {
        return this->n_fd.Borrow();
    }

    /// Gives up ownership of the underlying descriptor and returns it.
    ///
    /// After this call, the caller is responsible for closing the descriptor, and
    /// this `OSFile` no longer owns one.
    ///
    /// ## Example
    /// ```cpp
    /// auto fd = VIOLET_MOVE(file).IntoRawFd();
    /// VIOLET_ASSERT(!file.Valid(), "file should no longer own an fd");
    ///
    /// ::close(fd);
    /// ```
    ///
    /// @return the raw descriptor that this file owned
    [[nodiscard("the returned fd must be closed")]]
    auto IntoRawFd() && noexcept -> io::experimental::RawFd
    {
        return VIOLET_MOVE(this->n_fd).IntoRawFd();
    }

    VIOLET_EXPLICIT operator bool() const noexcept
    {
        return this->Valid();
    }

private:
    VIOLET_EXPLICIT OSFile(io::experimental::Descriptor fd) noexcept
        : n_fd(VIOLET_MOVE(fd))
    {
    }

    io::experimental::Descriptor n_fd;
};

static_assert(io::experimental::AsFd<OSFile>);

} // namespace violet::fs::experimental
