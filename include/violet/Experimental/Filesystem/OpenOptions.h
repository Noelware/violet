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

#include <violet/IO/Experimental/Error.h>
#include <violet/Support/Bitflags.h>

namespace violet::fs::experimental {

/// The options to open a file with: whether to read, write, append, truncate, or create it.
///
/// `OpenOptions` only describes *how* to open a file, like the set of `OpenOption`s passed to
/// Java's [`Files.newByteChannel`]. Pass it to a [`FileSystem`] to open one, and that filesystem's
/// provider decides how to apply each option. The same options work on the local disk, in memory,
/// or inside an archive.
///
/// [`Files.newByteChannel`]:
/// https://docs.oracle.com/en/java/javase/25/docs/api/java.base/java/nio/file/Files.html#newByteChannel(java.nio.file.Path,java.nio.file.OpenOption...)
///
/// Start from a default value, which has every option turned off, then call the setters you need.
/// Each setter takes a `bool` that defaults to `true`, so calling one twice never turns it off by
/// accident.
///
/// ## Remarks
/// Every provider checks the options with [`OpenOptions::Validate`] before opening anything, so
/// options that don't make sense together are rejected the same way on every filesystem.
///
/// To set the permissions or other attributes of a file that gets *created*, pass
/// [`FileAttribute`]s to the filesystem alongside these options. Options that only one provider
/// understands, such as raw `open(2)` flags for the local filesystem, aren't here either: that
/// provider takes them as a separate argument.
///
/// ## Example
/// ```cpp
/// #include <violet/Experimental/Filesystem/OpenOptions.h>
///
/// namespace fs = violet::fs::experimental;
///
/// // append to a log file, creating it if it doesn't exist yet
/// constexpr auto log = fs::OpenOptions().Append().Create();
/// VIOLET_ASSERT(log.Validate());
///
/// // create a lock file, and fail if another process already did
/// constexpr auto lock = fs::OpenOptions().Write().CreateNew();
/// VIOLET_ASSERT(lock.Validate());
///
/// // there's nothing to do with a file opened like this
/// VIOLET_ASSERT(!fs::OpenOptions().Create().Validate());
/// ```
struct VIOLET_API NOELDOC_EXPERIMENTAL_SINCE("current") OpenOptions final {
    /// Creates a set of open options with every option turned off.
    constexpr VIOLET_IMPLICIT OpenOptions() noexcept = default;

    /// Sets whether the file is opened for reading ([`StandardOpenOption.CREATE_NEW`]).
    ///
    /// [`StandardOpenOptions.READ`]:
    /// https://docs.oracle.com/en/java/javase/25/docs/api/java.base/java/nio/file/StandardOpenOption.html#READ
    ///
    /// @param yes `true` to allow reading.
    constexpr auto Read(bool yes = true) noexcept -> OpenOptions&
    {
        return this->set(flag::kRead, yes);
    }

    /// Sets whether the file is opened for writing ([`StandardOpenOption.WRITE`]).
    ///
    /// [`StandardOpenOptions.WRITE`]:
    /// https://docs.oracle.com/en/java/javase/25/docs/api/java.base/java/nio/file/StandardOpenOption.html#WRITE
    ///
    /// Writes start at the beginning of the file and overwrite what's there, unless
    /// [`OpenOptions::Append`] or [`OpenOptions::Truncate`] is also set.
    ///
    /// @param yes `true` to allow writing.
    constexpr auto Write(bool yes = true) noexcept -> OpenOptions&
    {
        return this->set(flag::kWrite, yes);
    }

    /// Sets whether every write goes to the end of the file ([`StandardOpenOption.APPEND`]).
    ///
    /// [`StandardOpenOptions.APPEND`]:
    /// https://docs.oracle.com/en/java/javase/25/docs/api/java.base/java/nio/file/StandardOpenOption.html#APPEND
    ///
    /// Each write is added at the end, even if another process wrote to the file in the meantime.
    /// This implies [`OpenOptions::Write`].
    ///
    /// @param yes `true` to append.
    constexpr auto Append(bool yes = true) noexcept -> OpenOptions&
    {
        return this->set(flag::kAppend, yes);
    }

    /// Sets whether an existing file is truncated to zero length when it is opened
    /// ([`StandardOpenOption.TRUNCATE_EXISTING`]).
    ///
    /// [`StandardOpenOptions.CREATE_NEW`]:
    /// https://docs.oracle.com/en/java/javase/25/docs/api/java.base/java/nio/file/StandardOpenOption.html#TRUNCATE_EXISTING
    ///
    /// Requires [`OpenOptions::Write`], and can't be combined with [`OpenOptions::Append`].
    ///
    /// @param yes `true` to truncate.
    constexpr auto Truncate(bool yes = true) noexcept -> OpenOptions&
    {
        return this->set(flag::kTruncate, yes);
    }

    /// Sets whether the file is created if it doesn't exist ([`StandardOpenOption.CREATE`]).
    ///
    /// [`StandardOpenOptions.CREATE`]:
    /// https://docs.oracle.com/en/java/javase/25/docs/api/java.base/java/nio/file/StandardOpenOption.html#CREATE
    ///
    /// An existing file is opened as-is. Requires [`OpenOptions::Write`] or
    /// [`OpenOptions::Append`].
    ///
    /// @param yes `true` to create a missing file.
    constexpr auto Create(bool yes = true) noexcept -> OpenOptions&
    {
        return this->set(flag::kCreate, yes);
    }

    /// Sets whether to create a new file, and fail with `ErrorKind::AlreadyExists` if one already
    /// exists ([`StandardOpenOption.CREATE_NEW`]).
    ///
    /// [`StandardOpenOptions.CREATE_NEW`]:
    /// https://docs.oracle.com/en/java/javase/25/docs/api/java.base/java/nio/file/StandardOpenOption.html#CREATE_NEW
    ///
    /// The check and the creation happen in one step, so no other process can create the file in
    /// between, which makes it safe for lock files. When set, [`OpenOptions::Create`] and
    /// [`OpenOptions::Truncate`] are ignored, and a symbolic link at the path is never followed.
    /// Requires [`OpenOptions::Write`] or [`OpenOptions::Append`].
    ///
    /// @param yes `true` to require a new file.
    constexpr auto CreateNew(bool yes = true) noexcept -> OpenOptions&
    {
        return this->set(flag::kCreateNew, yes);
    }

    /// Sets whether to fail if the path is a symbolic link, instead of following it
    /// ([`LinkOption.NOFOLLOW_LINKS`]).
    ///
    /// ## Remarks
    /// Only a link at the *end* of the path counts. Symbolic links earlier in the path are always
    /// followed.
    ///
    /// @param yes `true` to refuse to follow a symbolic link.
    // NOELDOC_SINCE("26.12") - uncomment once stablised
    constexpr auto NoFollowLinks(bool yes = true) noexcept -> OpenOptions&
    {
        return this->set(flag::kNoFollowLinks, yes);
    }

    /// Sets whether the file is deleted when it is closed (`StandardOpenOption.DELETE_ON_CLOSE`).
    ///
    /// ## Remarks
    /// The deletion is best-effort: if the process exits without closing the file, it stays. On
    /// the local filesystem, the file is deleted by path when it is closed, so if something else
    /// replaced the file in the meantime, that's what gets deleted.
    ///
    /// @param yes `true` to delete the file when it is closed.
    // NOELDOC_SINCE("26.12") - uncomment once stablised
    constexpr auto DeleteOnClose(bool yes = true) noexcept -> OpenOptions&
    {
        return this->set(flag::kDeleteOnClose, yes);
    }

    /// Sets whether every write waits until its data and metadata reach storage
    /// (`StandardOpenOption.SYNC`, `O_SYNC`).
    ///
    /// ## Remarks
    /// Filesystems without durable storage, such as one in memory, ignore it. If both this and
    /// [`OpenOptions::DSync`] are set, this one wins.
    ///
    /// @param yes `true` to make writes synchronous.
    // NOELDOC_SINCE("26.12") - uncomment once stablised
    constexpr auto Sync(bool yes = true) noexcept -> OpenOptions&
    {
        return this->set(flag::kSync, yes);
    }

    /// Sets whether every write waits until its data, plus any metadata needed to read it back,
    /// reaches storage (`StandardOpenOption.DSYNC`, `O_DSYNC`).
    ///
    /// Cheaper than [`OpenOptions::Sync`], which also waits for metadata like timestamps.
    /// Filesystems without durable storage ignore it.
    ///
    /// @param yes `true` to make data writes synchronous.
    // NOELDOC_SINCE("26.12") - uncomment once stablised
    constexpr auto DSync(bool yes = true) noexcept -> OpenOptions&
    {
        return this->set(flag::kDSync, yes);
    }

    /// Returns `true` if [`OpenOptions::Read`] is set.
    // NOELDOC_SINCE("26.12") - uncomment once stablised
    [[nodiscard]]
    constexpr auto IsRead() const noexcept -> bool
    {
        return this->n_bits.Contains(flag::kRead);
    }

    /// Returns `true` if [`OpenOptions::Write`] is set.
    ///
    /// ## Remarks
    /// This doesn't include [`OpenOptions::Append`], which also grants write access. Use
    /// [`OpenOptions::IsWritable`] to check for either.
    // NOELDOC_SINCE("26.12") - uncomment once stablised
    [[nodiscard]]
    constexpr auto IsWrite() const noexcept -> bool
    {
        return this->n_bits.Contains(flag::kWrite);
    }

    /// Returns `true` if [`OpenOptions::Append`] is set.
    // NOELDOC_SINCE("26.12") - uncomment once stablised
    [[nodiscard]]
    constexpr auto IsAppend() const noexcept -> bool
    {
        return this->n_bits.Contains(flag::kAppend);
    }

    /// Returns `true` if [`OpenOptions::Truncate`] is set.
    // NOELDOC_SINCE("26.12") - uncomment once stablised
    [[nodiscard]]
    constexpr auto IsTruncate() const noexcept -> bool
    {
        return this->n_bits.Contains(flag::kTruncate);
    }

    /// Returns `true` if [`OpenOptions::Create`] is set.
    // NOELDOC_SINCE("26.12") - uncomment once stablised
    [[nodiscard]]
    constexpr auto IsCreate() const noexcept -> bool
    {
        return this->n_bits.Contains(flag::kCreate);
    }

    /// Returns `true` if [`OpenOptions::CreateNew`] is set.
    // NOELDOC_SINCE("26.12") - uncomment once stablised
    [[nodiscard]]
    constexpr auto IsCreateNew() const noexcept -> bool
    {
        return this->n_bits.Contains(flag::kCreateNew);
    }

    /// Returns `true` if [`OpenOptions::NoFollowLinks`] is set.
    // NOELDOC_SINCE("26.12") - uncomment once stablised
    [[nodiscard]]
    constexpr auto IsNoFollowLinks() const noexcept -> bool
    {
        return this->n_bits.Contains(flag::kNoFollowLinks);
    }

    /// Returns `true` if [`OpenOptions::DeleteOnClose`] is set.
    // NOELDOC_SINCE("26.12") - uncomment once stablised
    [[nodiscard]]
    constexpr auto IsDeleteOnClose() const noexcept -> bool
    {
        return this->n_bits.Contains(flag::kDeleteOnClose);
    }

    /// Returns `true` if [`OpenOptions::Sync`] is set.
    // NOELDOC_SINCE("26.12") - uncomment once stablised
    [[nodiscard]]
    constexpr auto IsSync() const noexcept -> bool
    {
        return this->n_bits.Contains(flag::kSync);
    }

    /// Returns `true` if [`OpenOptions::DSync`] is set.
    // NOELDOC_SINCE("26.12") - uncomment once stablised
    [[nodiscard]]
    constexpr auto IsDSync() const noexcept -> bool
    {
        return this->n_bits.Contains(flag::kDSync);
    }

    /// Returns `true` if the file would be opened with write access: [`OpenOptions::Write`] or
    /// [`OpenOptions::Append`] is set.
    // NOELDOC_SINCE("26.12") - uncomment once stablised
    [[nodiscard]]
    constexpr auto IsWritable() const noexcept -> bool
    {
        return this->IsWrite() || this->IsAppend();
    }

    /// Checks that these options make sense together.
    ///
    /// Providers call this before opening a file, so you only need to call it yourself to check
    /// options ahead of time. These combinations are rejected:
    ///
    /// * none of [`OpenOptions::Read`], [`OpenOptions::Write`], or [`OpenOptions::Append`] is set;
    /// * [`OpenOptions::Truncate`] is set without [`OpenOptions::Write`], or together with
    ///   [`OpenOptions::Append`] (unless [`OpenOptions::CreateNew`] is set, which ignores
    ///   `Truncate`);
    /// * [`OpenOptions::Create`] or [`OpenOptions::CreateNew`] is set without
    ///   [`OpenOptions::Write`] or [`OpenOptions::Append`].
    ///
    /// @return nothing if the options are valid, or an error of kind `ErrorKind::InvalidInput`
    ///         saying which rule was broken.
    // NOELDOC_SINCE("26.12") - uncomment once stablised
    [[nodiscard]]
    auto Validate() const -> io::experimental::Result<void>
    {
        if (!this->IsRead() && !this->IsWritable()) {
            return Err(VIOLET_IO_ERROR(InvalidInput, "one of `Read`, `Write` or `Append` must be set"));
        }

        if ((this->IsCreate() || this->IsCreateNew() || this->IsTruncate()) && !this->IsWritable()) {
            return Err(VIOLET_IO_ERROR(InvalidInput, "`Create`, `CreateNew` and `Truncate` need `Write` or `Append`"));
        }

        if (this->IsTruncate() && this->IsAppend() && !this->IsCreateNew()) {
            return Err(VIOLET_IO_ERROR(InvalidInput, "`Truncate` can't be used with `Append`"));
        }

        return {};
    }

private:
    enum struct flag : UInt16 {
        kRead = 1 << 0,
        kWrite = 1 << 1,
        kAppend = 1 << 2,
        kTruncate = 1 << 3,
        kCreate = 1 << 4,
        kCreateNew = 1 << 5,
        kNoFollowLinks = 1 << 6,
        kDeleteOnClose = 1 << 7,
        kSync = 1 << 8,
        kDSync = 1 << 9
    };

    constexpr auto set(enum flag flag, bool yes) noexcept -> OpenOptions&
    {
        if (yes) {
            this->n_bits.Apply(flag);
        } else {
            this->n_bits.Remove(flag);
        }

        return *this;
    }

    Bitflags<flag> n_bits;
};

} // namespace violet::fs::experimental

/*

namespace violet::fs::experimental {

struct VIOLET_API NOELDOC_EXPERIMENTAL_SINCE("current") OpenOptions final {

    /// Sets whether to fail if the path is a symbolic link, instead of following it
    /// (`LinkOption.NOFOLLOW_LINKS`).
    ///
    /// ## Remarks
    /// Only a link at the *end* of the path counts. Symbolic links earlier in the path are always
    /// followed.
    /// @param yes `true` to refuse to follow a symbolic link.
    constexpr auto NoFollowLinks(bool yes = true) noexcept -> OpenOptions&
    {
        return this->set(flag::kNoFollowLinks, yes);
    }
    /// Returns `true` if both sets of options are the same.
    constexpr auto operator==(const OpenOptions&) const noexcept -> bool = default;

private:
    enum struct flag : UInt16 {
        kRead = 1 << 0,
        kWrite = 1 << 1,
        kAppend = 1 << 2,
        kTruncate = 1 << 3,
        kCreate = 1 << 4,
        kCreateNew = 1 << 5,
        kNoFollowLinks = 1 << 6,
        kDeleteOnClose = 1 << 7,
        kSync = 1 << 8,
        kDSync = 1 << 9,
    };

    constexpr auto set(flag f, bool yes) noexcept -> OpenOptions&
    {
        if (yes) {
            this->n_bits.Apply(f);
        } else {
            this->n_bits.Remove(f);
        }

        return *this;
    }

    Bitflags<flag> n_bits;
};

} // namespace violet::fs::experimental
*/
