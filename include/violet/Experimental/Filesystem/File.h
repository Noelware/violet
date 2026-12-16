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

#include <violet/Experimental/Filesystem/Metadata.h>
#include <violet/Experimental/Language/Cast.h>
#include <violet/Experimental/Time/TimePoint.h>
#include <violet/IO/Experimental/InputStream.h>
#include <violet/IO/Experimental/OutputStream.h>
#include <violet/IO/Experimental/Seekable.h>

namespace violet::fs::experimental {

/// An open file on a [`FileSystem`].
///
/// A `File` is an [`InputStream`], an [`OutputStream`] and a [`Seekable`], so it works anywhere those do. It is
/// opened by [`FileSystem::Open`], [`Dir::OpenFile`] or the free [`Open`] function. Calls that
/// don't take an offset use the file's current position and move it forward. The `*At` methods
/// take an explicit offset and leave the position alone.
///
/// ## Remarks
/// A backend must implement [`Read`], [`Write`], [`Seek`], [`Metadata`], [`SetLength`] and
/// [`Close`]. Everything else has a default:
///
/// * [`ReadAt`] and [`WriteAt`] seek to the offset, do the I/O, then seek back. That's correct
///   but not atomic, so backends with positional I/O (such as `pread`/`pwrite`) should override them.
/// * [`Sync`] calls [`Flush`], and [`SyncData`] calls [`Sync`].
/// * [`SetPermissions`], [`SetTimes`] and [`TryClone`] return [`ErrorKind::Unsupported`].
///
/// Destroying a `File` closes it and ignores any error. Call [`Close`] yourself when you need to know
/// whether the last writes made it out.
///
/// Use [`Is`] or [`DynamicCast`] to reach a backend's own type, for example [`OSFile`] for its
/// locking methods.
///
/// ## Example
/// ```cpp
/// #include <violet/Experimental/Filesystem.h>
///
/// using namespace violet::fs::experimental;
///
/// auto file = Open("hello.txt", OpenOptions().Read().Write().Create().Truncate());
/// VIOLET_ASSERT(file, "failed to open `hello.txt`");
///
/// auto written = (*file)->Write(violet::Span<const violet::UInt8>(
///     reinterpret_cast<const violet::UInt8*>("hello, world"), 12));
/// VIOLET_ASSERT(written && *written == 12, "short write");
///
/// violet::Array<violet::UInt8, 5> buf{};
/// auto read = (*file)->ReadAt(buf, 7);
/// VIOLET_ASSERT(read && *read == 5, "failed to read back");
///
/// VIOLET_ASSERT((*file)->Close(), "failed to close `hello.txt`");
/// ```
struct VIOLET_API NOELDOC_EXPERIMENTAL_SINCE("current") File: public io::experimental::InputStream,
                                                              public io::experimental::OutputStream,
                                                              public io::experimental::Seekable,
                                                              public violet::experimental::Typed {
    ~File() override;

    /// Returns the metadata of this open file.
    ///
    /// The result describes the file itself, even if it has been renamed or unlinked since it was opened,
    /// so it never follows symbolic links.
    ///
    /// ## Remarks
    /// For the file's size, prefer `Metadata()->Size` over [`Seekable::Length`]: it doesn't seek
    /// twice, and it works on files that were opened in append mode.
    ///
    /// @return the file's metadata, or an error if the backend couldn't read it.
    [[nodiscard]] virtual auto Metadata() -> io::experimental::Result<violet::fs::experimental::Metadata> = 0;

    /// Truncates or extends the file to exactly `size` bytes.
    ///
    /// When the file grows, the new bytes read as zero. The current position stays where it is,
    /// even if it now lies past the end of the file.
    ///
    /// @param size the new length in bytes.
    /// @return an error if the file isn't writable or the backend can't resize it.
    [[nodiscard]] virtual auto SetLength(UInt64 size) -> io::experimental::Result<void> = 0;

    /// Reads up to `buf.size()` bytes starting at `offset`, without moving the current position.
    ///
    /// Like [`Read`], it can return fewer bytes than asked for, and it returns `0` at the end of
    /// the file. Use [`ReadExactAt`] to fill the whole buffer.
    ///
    /// ## Remarks
    /// The default seeks to `offset`, reads, then seeks back. Another thread using the same file
    /// at the same time can see the position move. [`OSFile`] uses `pread`, which doesn't have
    /// this problem.
    ///
    /// @param buf the buffer to read into.
    /// @param offset the byte offset to read from.
    /// @return the number of bytes read.
    [[nodiscard]] virtual auto ReadAt(Span<UInt8> buf, UInt64 offset) -> io::experimental::Result<UInt>;

    /// Writes up to `buf.size()` bytes starting at `offset`, without moving the current position.
    ///
    /// Like [`Write`], it can write fewer bytes than given. Use [`WriteAllAt`] to write the whole
    /// buffer.
    ///
    /// ## Remarks
    /// The default has the same thread-safety caveat as [`ReadAt`]. On POSIX, a file opened with
    /// [`OpenOptions::Append`] ignores `offset` and always writes at the end.
    ///
    /// @param buf the bytes to write.
    /// @param offset the byte offset to write at.
    /// @return the number of bytes written.
    [[nodiscard]] virtual auto WriteAt(Span<const UInt8> buf, UInt64 offset) -> io::experimental::Result<UInt>;

    /// Reads exactly `buf.size()` bytes starting at `offset`.
    ///
    /// Calls [`ReadAt`] repeatedly until the buffer is full.
    ///
    /// @param buf the buffer to fill.
    /// @param offset the byte offset to read from.
    /// @return [`ErrorKind::UnexpectedEof`] if the file ends first; the contents of `buf` are
    /// unspecified in that case.
    [[nodiscard]] auto ReadExactAt(Span<UInt8> buf, UInt64 offset) -> io::experimental::Result<void>;

    /// Writes all of `buf` starting at `offset`.
    ///
    /// Calls [`WriteAt`] repeatedly until every byte is written.
    ///
    /// @param buf the bytes to write.
    /// @param offset the byte offset to write at.
    /// @return [`ErrorKind::WriteZero`] if a write makes no progress.
    [[nodiscard]] auto WriteAllAt(Span<const UInt8> buf, UInt64 offset) -> io::experimental::Result<void>;

    /// Writes the file's contents and metadata to durable storage.
    ///
    /// [`Flush`] only empties user-space buffers. `Sync` also waits for the storage device, like
    /// `fsync`. On macOS, [`OSFile`] uses `F_FULLFSYNC` so the drive's own cache is flushed too.
    ///
    /// ## Remarks
    /// Syncing a new file doesn't make its *name* durable. Call [`OSDir::Sync`] on the parent
    /// directory for that.
    ///
    /// @return an error if the backend couldn't write the data out.
    [[nodiscard]] virtual auto Sync() -> io::experimental::Result<void>
    {
        return this->Flush();
    }

    /// Like [`Sync`], but may skip metadata that isn't needed to read the data back, such as
    /// timestamps.
    ///
    /// This matches `fdatasync`. Backends without a cheaper path just call [`Sync`].
    ///
    /// @return an error if the backend couldn't write the data out.
    [[nodiscard]] virtual auto SyncData() -> io::experimental::Result<void>
    {
        return this->Flush();
    }

    /// Changes the permissions of this open file.
    ///
    /// Unlike [`FileSystem::SetPermissions`], this can't be redirected by a rename or symlink
    /// swap between opening the file and changing it.
    ///
    /// @param permissions the new permissions.
    /// @return [`ErrorKind::Unsupported`] if the backend has no permissions.
    [[nodiscard]] virtual auto SetPermissions([[maybe_unused]] Permissions permissions)
        -> io::experimental::Result<void>
    {
        return Err(VIOLET_IO_ERROR(Unsupported, "`File::SetPermissions()`: not implemented"));
    }

    /// Sets the file's last-access and last-modified times.
    ///
    /// A time without a value is left unchanged.
    ///
    /// @param accessed the new last-access time.
    /// @param modified the new last-modified time.
    /// @return [`ErrorKind::Unsupported`] if the backend can't set timestamps.
    [[nodiscard]] virtual auto SetTimes([[maybe_unused]] Optional<violet::experimental::chrono::TimePoint> accessed,
        [[maybe_unused]] Optional<violet::experimental::chrono::TimePoint> modified) -> io::experimental::Result<void>
    {
        return Err(VIOLET_IO_ERROR(Unsupported, "`File::SetTimes()`: not implemented"));
    }

    /// Opens a second handle to the same open file.
    ///
    /// Both handles share the position and the locks, like `dup`. Closing one doesn't close the
    /// other.
    ///
    /// @return the new handle, or [`ErrorKind::Unsupported`] if the backend can't duplicate it.
    [[nodiscard]] virtual auto TryClone() const -> io::experimental::Result<violet::experimental::ptr::Unique<File>>
    {
        return Err(VIOLET_IO_ERROR(Unsupported, "`File::TryClone()`: not implemented"));
    }

    /// Closes the file and reports any error from doing so.
    ///
    /// Any buffered data is flushed first. After this, every other call fails. Calling it again
    /// does nothing.
    ///
    /// ## Remarks
    /// On some filesystems (NFS in particular) a failed write only shows up here, so check the
    /// result when the data matters.
    ///
    /// @return the first error hit while flushing or closing.
    virtual auto Close() -> io::experimental::Result<void> = 0;

protected:
    VIOLET_IMPLICIT File() = default;
    VIOLET_IMPLICIT_MOVE(File);
    VIOLET_DISALLOW_COPY(File);
};

} // namespace violet::fs::experimental
