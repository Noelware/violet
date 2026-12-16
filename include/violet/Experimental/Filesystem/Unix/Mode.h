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

#include <violet/Language/Macros.h>

#if VIOLET_PLATFORM(UNIX)

#include <violet/Violet.h>

namespace violet::fs::experimental::posix {

/// A Unix file mode: the file-type bits (`S_IFMT`) plus the permission and special bits (`07777`).
///
/// `Mode` is a thin, `constexpr` wrapper around the raw bits of `st_mode` that gives each
/// permission bit a named accessor, formats itself like `ls -l` does, and supports the usual
/// bitwise operators for building or masking modes.
///
/// ## Remarks
/// The bit values are the ones fixed by POSIX (`S_IRUSR` is always `0400`, `S_ISUID` is always
/// `04000`, and so on), so a `Mode` built from an octal literal means the same thing on every
/// Unix platform.
///
/// The bitwise operators act on *all* bits, including the file-type bits. Use [`Mode::Permissions`]
/// to get only the permission and special bits.
///
/// ## Example
/// ```cpp
/// #include <violet/Experimental/Filesystem/Unix/Mode.h>
///
/// using violet::fs::experimental::unix::Mode;
///
/// Mode mode(0100755); // regular file, rwxr-xr-x
/// VIOLET_ASSERT(mode.OwnerCanExecute());
/// VIOLET_ASSERT(!mode.OtherCanWrite());
/// VIOLET_ASSERT(mode.Permissions() == Mode(0755));
/// VIOLET_ASSERT(mode.ToString() == "-rwxr-xr-x");
///
/// mode &= ~Mode(0055); // drop group and other read/execute
/// VIOLET_ASSERT(mode.Permissions() == Mode(0700));
/// ```
struct VIOLET_API NOELDOC_EXPERIMENTAL_SINCE("current") Mode final {
    /// Constructs an empty mode, with every bit cleared.
    constexpr VIOLET_IMPLICIT Mode() noexcept = default;

    /// Constructs a mode from its raw bits, such as `st_mode` or an octal literal like `0644`.
    /// @param bits the raw mode bits, including the file-type bits if any.
    constexpr VIOLET_IMPLICIT Mode(UInt32 bits) noexcept
        : n_bits(bits)
    {
    }

    /// Returns the raw mode bits, including the file-type bits.
    [[nodiscard]]
    constexpr auto Bits() const noexcept -> UInt32
    {
        return this->n_bits;
    }

    /// Returns only the permission and special bits (`07777`), with the file-type bits cleared.
    ///
    /// ## Example
    /// ```cpp
    /// using violet::fs::experimental::unix::Mode;
    ///
    /// VIOLET_ASSERT(Mode(040755).Permissions() == Mode(0755));
    /// ```
    [[nodiscard]]
    constexpr auto Permissions() const noexcept -> Mode
    {
        return this->n_bits & 07777U;
    }

    /// Returns `true` if the owner has read permission (`S_IRUSR`, `0400`).
    [[nodiscard]]
    constexpr auto OwnerCanRead() const noexcept -> bool
    {
        return this->hasBit(0400U);
    }

    /// Returns `true` if the owner has write permission (`S_IWUSR`, `0200`).
    [[nodiscard]]
    constexpr auto OwnerCanWrite() const noexcept -> bool
    {
        return this->hasBit(0200U);
    }

    /// Returns `true` if the owner has execute permission, or search permission on a directory
    /// (`S_IXUSR`, `0100`).
    [[nodiscard]]
    constexpr auto OwnerCanExecute() const noexcept -> bool
    {
        return this->hasBit(0100U);
    }

    /// Returns `true` if the owning group has read permission (`S_IRGRP`, `0040`).
    [[nodiscard]]
    constexpr auto GroupCanRead() const noexcept -> bool
    {
        return this->hasBit(0040U);
    }

    /// Returns `true` if the owning group has write permission (`S_IWGRP`, `0020`).
    [[nodiscard]]
    constexpr auto GroupCanWrite() const noexcept -> bool
    {
        return this->hasBit(0020U);
    }

    /// Returns `true` if the owning group has execute permission, or search permission on a
    /// directory (`S_IXGRP`, `0010`).
    [[nodiscard]]
    constexpr auto GroupCanExecute() const noexcept -> bool
    {
        return this->hasBit(0010U);
    }

    /// Returns `true` if everyone else has read permission (`S_IROTH`, `0004`).
    [[nodiscard]]
    constexpr auto OtherCanRead() const noexcept -> bool
    {
        return this->hasBit(0004U);
    }

    /// Returns `true` if everyone else has write permission (`S_IWOTH`, `0002`).
    [[nodiscard]]
    constexpr auto OtherCanWrite() const noexcept -> bool
    {
        return this->hasBit(0002U);
    }

    /// Returns `true` if everyone else has execute permission, or search permission on a
    /// directory (`S_IXOTH`, `0001`).
    [[nodiscard]]
    constexpr auto OtherCanExecute() const noexcept -> bool
    {
        return this->hasBit(0001U);
    }

    /// Returns `true` if the set-user-ID bit is set (`S_ISUID`, `04000`).
    ///
    /// On an executable, this runs it with the file owner's user ID rather than the caller's.
    [[nodiscard]]
    constexpr auto HasSetUID() const noexcept -> bool
    {
        return this->hasBit(04000U);
    }

    /// Returns `true` if the set-group-ID bit is set (`S_ISGID`, `02000`).
    ///
    /// On an executable, this runs it with the file's group ID. On a directory, new entries
    /// inherit the directory's group instead of the creator's primary group.
    [[nodiscard]]
    constexpr auto HasSetGID() const noexcept -> bool
    {
        return this->hasBit(02000U);
    }

    /// Returns `true` if the sticky bit is set (`S_ISVTX`, `01000`).
    ///
    /// On a directory, this restricts deleting or renaming an entry to its owner, the directory's
    /// owner, or a privileged user, as on `/tmp`.
    [[nodiscard]]
    constexpr auto Sticky() const noexcept -> bool
    {
        return this->hasBit(01000U);
    }

    /// Formats this mode the way `ls -l` does, such as `-rwxr-xr-x` or `drwxrwxrwt`.
    ///
    /// The first character is the file type (`-`, `d`, `l`, `c`, `b`, `p`, or `s`), followed by
    /// three `rwx` triplets for owner, group, and others. Set-user-ID, set-group-ID, and sticky
    /// bits are shown as `s`/`S` and `t`/`T` in the execute position.
    [[nodiscard]]
    auto ToString() const -> String;

    /// Writes [`Mode::ToString`] to `os`.
    friend auto operator<<(std::ostream& os, const Mode& self) -> std::ostream&
    {
        return os << self.ToString();
    }

    /// Converts to the raw mode bits, the same as [`Mode::Bits`].
    constexpr VIOLET_EXPLICIT operator UInt32() const noexcept
    {
        return this->Bits();
    }

    /// Sets every bit that is set in `other`.
    /// @param other the bits to set.
    constexpr auto operator|=(Mode other) noexcept -> Mode&
    {
        this->n_bits |= other.n_bits;
        return *this;
    }

    /// Clears every bit that is not set in `other`.
    /// @param other the bits to keep.
    constexpr auto operator&=(Mode other) noexcept -> Mode&
    {
        this->n_bits &= other.n_bits;
        return *this;
    }

    /// Returns the bits set in either `lhs` or `rhs`.
    friend constexpr auto operator|(Mode lhs, Mode rhs) noexcept -> Mode
    {
        return lhs |= rhs;
    }

    /// Returns the bits set in both `lhs` and `rhs`.
    friend constexpr auto operator&(Mode lhs, Mode rhs) noexcept -> Mode
    {
        return lhs &= rhs;
    }

    /// Returns every bit flipped, including the file-type bits. Use it with `&=` to clear
    /// bits, as in `mode &= ~Mode(0222)`.
    NOELDOC_SINCE("current")
    friend constexpr auto operator~(Mode mode) noexcept -> Mode
    {
        return ~mode.n_bits;
    }

    /// Returns `true` if both modes have exactly the same bits, including the file-type bits.
    constexpr auto operator==(const Mode&) const noexcept -> bool = default;

private:
    [[nodiscard]]
    constexpr auto hasBit(UInt32 bit) const noexcept -> bool
    {
        return (this->n_bits & bit) != 0U;
    }

    UInt32 n_bits = 0;
};

} // namespace violet::fs::experimental::posix

#endif
