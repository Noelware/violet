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

#include <violet/Violet.h>

namespace violet::fs::experimental {

/// The type of an entry in the filesystem: a regular file, a directory, a symbolic link, or on Unix,
/// one of the special file types (block device, character device, named pipe, or socket).
///
/// A `FileType` usually comes from a file's metadata or a directory entry. Use one of the
/// accessors (such as [`FileType::File`] or [`FileType::Dir`]) to check which type it is.
/// At most one of them returns `true`.
///
/// ## Remarks
/// [`FileType::Symlink`] returns `true` only when the metadata was read **without** following
/// symbolic links, like `lstat(2)` does. Metadata read through a link describes its target instead,
/// so a link to a directory reports [`FileType::Dir`].
///
/// A default-constructed `FileType` has no type at all: every accessor returns `false`.
///
/// The special file types only exist on Unix. Their constructors are only available there, and on
/// other platforms they don't exist at all.
///
/// ## Example
/// ```cpp
/// #include <violet/Experimental/Filesystem/FileType.h>
///
/// using violet::fs::experimental::FileType;
///
/// constexpr auto ft = FileType::MkDir();
/// VIOLET_ASSERT(ft.Dir());
/// VIOLET_ASSERT(!ft.File());
/// VIOLET_ASSERT(ft == FileType::MkDir());
/// VIOLET_ASSERT(ft != FileType::MkSymlink());
/// ```
struct VIOLET_API NOELDOC_EXPERIMENTAL_SINCE("current") FileType final {
    /// Constructs a `FileType` with no type. Every accessor returns `false` until it is replaced
    /// with one from a `Mk*` constructor.
    constexpr VIOLET_IMPLICIT FileType() noexcept = default;

    /// Returns the file type of a regular file.
    static constexpr auto MkFile() noexcept -> FileType
    {
        return FileType(type::kFile);
    }

    /// Returns the file type of a directory.
    static constexpr auto MkDir() noexcept -> FileType
    {
        return FileType(type::kDir);
    }

    /// Returns the file type of a symbolic link.
    static constexpr auto MkSymlink() noexcept -> FileType
    {
        return FileType(type::kSymlink);
    }

#if VIOLET_PLATFORM(UNIX) || VIOLET_FEATURE(NOELDOC)
    /// Returns the file type of a block device (`S_IFBLK`), such as `/dev/sda`.
    ///
    /// ## Remarks
    /// Only available on Unix.
    static constexpr auto MkBlkDev() noexcept -> FileType
    {
        return FileType(type::kBlkDev);
    }

    /// Returns the file type of a character device (`S_IFCHR`), such as `/dev/null` or `/dev/tty`.
    ///
    /// ## Remarks
    /// Only available on Unix.
    static constexpr auto MkCharDev() noexcept -> FileType
    {
        return FileType(type::kCharDev);
    }

    /// Returns the file type of a named pipe (`S_IFIFO`), as created by `mkfifo(3)`.
    ///
    /// ## Remarks
    /// Only available on Unix.
    static constexpr auto MkFIFO() noexcept -> FileType
    {
        return FileType(type::kFIFO);
    }

    /// Returns the file type of a Unix domain socket (`S_IFSOCK`) bound to a path in the filesystem.
    ///
    /// ## Remarks
    /// Only available on Unix.
    static constexpr auto MkSocket() noexcept -> FileType
    {
        return FileType(type::kSocket);
    }
#endif

    /// Returns `true` if this is a regular file.
    ///
    /// ## Example
    /// ```cpp
    /// using violet::fs::experimental::FileType;
    ///
    /// VIOLET_ASSERT(FileType::MkFile().File());
    /// VIOLET_ASSERT(!FileType::MkDir().File());
    /// ```
    [[nodiscard]]
    constexpr auto File() const noexcept -> bool
    {
        return this->n_type == type::kFile;
    }

    /// Returns `true` if this is a directory.
    ///
    /// ## Example
    /// ```cpp
    /// using violet::fs::experimental::FileType;
    ///
    /// VIOLET_ASSERT(FileType::MkDir().Dir());
    /// VIOLET_ASSERT(!FileType::MkFile().Dir());
    /// ```
    [[nodiscard]]
    constexpr auto Dir() const noexcept -> bool
    {
        return this->n_type == type::kDir;
    }

    /// Returns `true` if this is a symbolic link.
    ///
    /// ## Remarks
    /// This is only ever `true` when the metadata was read without following symbolic links.
    /// See the remarks on [`FileType`].
    ///
    /// ## Example
    /// ```cpp
    /// using violet::fs::experimental::FileType;
    ///
    /// VIOLET_ASSERT(FileType::MkSymlink().Symlink());
    /// VIOLET_ASSERT(!FileType::MkSymlink().File());
    /// ```
    [[nodiscard]]
    constexpr auto Symlink() const noexcept -> bool
    {
        return this->n_type == type::kSymlink;
    }

#if VIOLET_PLATFORM(UNIX) || VIOLET_FEATURE(NOELDOC)
    /// Returns `true` if this is a block device (`S_IFBLK`), such as a disk like `/dev/sda`.
    ///
    /// ## Remarks
    /// Only available on Unix.
    [[nodiscard]]
    constexpr auto BlockDevice() const noexcept -> bool
    {
        return this->n_type == type::kBlkDev;
    }

    /// Returns `true` if this is a character device (`S_IFCHR`), such as `/dev/null` or a terminal.
    ///
    /// ## Remarks
    /// Only available on Unix.
    [[nodiscard]]
    constexpr auto CharDevice() const noexcept -> bool
    {
        return this->n_type == type::kCharDev;
    }

    /// Returns `true` if this is a named pipe (`S_IFIFO`), as created by `mkfifo(3)`.
    ///
    /// ## Remarks
    /// Only available on Unix. Opening a named pipe for reading blocks until something opens it
    /// for writing, and the other way around, so check for this before opening a file you know
    /// nothing about.
    [[nodiscard]]
    constexpr auto FIFOPipe() const noexcept -> bool
    {
        return this->n_type == type::kFIFO;
    }

    /// Returns `true` if this is a Unix domain socket (`S_IFSOCK`) bound to a path.
    ///
    /// ## Remarks
    /// Only available on Unix. A socket file can't be opened with `open(2)`; connect to it with
    /// `connect(2)` instead.
    [[nodiscard]]
    constexpr auto UnixSocket() const noexcept -> bool
    {
        return this->n_type == type::kSocket;
    }
#endif

    /// Returns a human-readable name for this file type, for debugging and logging.
    ///
    /// ## Remarks
    /// The format is not stable and may change between releases. Don't parse it, and use the
    /// accessors to check the type instead.
    [[nodiscard]]
    auto ToString() const -> String
    {
        switch (this->n_type) {
        case type::kNone:
            return "unknown";
        case type::kFile:
            return "file";
        case type::kDir:
            return "directory";
        case type::kSymlink:
            return "symbolic link";
#if VIOLET_PLATFORM(UNIX)
        case type::kBlkDev:
            return "block device";
        case type::kCharDev:
            return "character device";
        case type::kFIFO:
            return "fifo";
        case type::kSocket:
            return "socket";
#endif
        }

        VIOLET_UNREACHABLE();
    }

    friend auto operator<<(std::ostream& os, const FileType& self) -> std::ostream&
    {
        return os << self.ToString();
    }

    /// Returns `true` if both values are the same file type. Two default-constructed values
    /// compare equal.
    constexpr auto operator==(const FileType&) const noexcept -> bool = default;

private:
    enum struct type : UInt8 {
        kNone = 0,
        kFile,
        kDir,
        kSymlink,

#if VIOLET_PLATFORM(UNIX) || VIOLET_FEATURE(NOELDOC)
        kBlkDev,
        kCharDev,
        kFIFO,
        kSocket,
#endif
    };

    constexpr VIOLET_EXPLICIT FileType(type ty) noexcept
        : n_type(ty)
    {
    }

    type n_type = type::kNone;
};

} // namespace violet::fs::experimental
