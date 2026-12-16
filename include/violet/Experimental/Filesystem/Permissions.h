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

#if VIOLET_PLATFORM(UNIX)
#include <violet/Experimental/Filesystem/Unix/Mode.h>
#else
#error platform not supported
#endif

namespace violet::fs::experimental {

/// The access permissions of a file or directory.
///
/// `Permissions` gives a portable view of a file's permissions: whether it is read-only, and a way
/// to change that. To work with the full platform-specific value, use [`Permissions::Get`]: on Unix
/// that is a [`posix::Mode`] holding the permission and special bits (`07777`).
///
/// ## Remarks
/// Changing a `Permissions` value only changes this object. It does not touch the file on disk
/// until the value is written back to the filesystem.
///
/// On Unix, a file counts as read-only when *no one* has write permission: the owner, group, and
/// other write bits (`0222`) are all clear. A file that only its owner can't write to, such as
/// `0466`, is **not** read-only.
///
/// ## Example
/// ```cpp
/// #include <violet/Experimental/Filesystem/Permissions.h>
///
/// using violet::fs::experimental::Permissions;
/// using violet::fs::experimental::posix::Mode;
///
/// Permissions perms(Mode(0100644)); // regular file, rw-r--r--
/// VIOLET_ASSERT(!perms.Readonly());
///
/// perms.SetReadonly(true);
/// VIOLET_ASSERT(perms.Readonly());
/// VIOLET_ASSERT(perms.Get() == Mode(0444));
/// ```
struct VIOLET_API NOELDOC_EXPERIMENTAL_SINCE("current") Permissions final {
#if VIOLET_PLATFORM(UNIX)
    /// The platform-specific representation of these permissions. On Unix, this is
    /// [`posix::Mode`] with the file-type bits cleared.
    using underlying_type = posix::Mode;
#endif

    /// Constructs permissions with every bit cleared, which counts as read-only.
    constexpr VIOLET_IMPLICIT Permissions() noexcept = default;

#if VIOLET_PLATFORM(UNIX)
    /// Constructs permissions from a Unix file mode, such as `st_mode` from `stat(2)`.
    ///
    /// Only the permission and special bits (`07777`) are kept. File-type bits like `S_IFDIR` are
    /// dropped, so permissions taken from a directory and from a regular file with the same
    /// `rwx` bits compare equal.
    ///
    /// @param mode the file mode, with or without its file-type bits.
    ///
    /// ## Example
    /// ```cpp
    /// using violet::fs::experimental::Permissions;
    /// using violet::fs::experimental::posix::Mode;
    ///
    /// VIOLET_ASSERT(Permissions(Mode(040755)) == Permissions(Mode(0100755)));
    /// VIOLET_ASSERT(Permissions(Mode(040755)).Get() == Mode(0755));
    /// ```
    constexpr VIOLET_IMPLICIT Permissions(posix::Mode mode) noexcept
        : n_value(mode.Permissions())
    {
    }
#endif

    /// Returns `true` if these permissions don't allow writing.
    ///
    /// ## Remarks
    /// On Unix, this is `true` only when the owner, group, and other write bits (`0222`) are all
    /// clear. It says nothing about whether the *current process* can write to the file: an
    /// unprivileged user may still be unable to write to a file that isn't read-only, and `root`
    /// can usually write to one that is.
    ///
    /// ## Example
    /// ```cpp
    /// using violet::fs::experimental::Permissions;
    /// using violet::fs::experimental::posix::Mode;
    ///
    /// VIOLET_ASSERT(Permissions(Mode(0444)).Readonly());
    /// VIOLET_ASSERT(!Permissions(Mode(0644)).Readonly());
    /// VIOLET_ASSERT(!Permissions(Mode(0466)).Readonly()); // group and others can still write
    /// ```
    [[nodiscard]]
    constexpr auto Readonly() const noexcept -> bool;

    /// Makes these permissions read-only, or writable.
    ///
    /// ## Remarks
    /// On Unix, `SetReadonly(true)` clears all three write bits (`0222`), and `SetReadonly(false)`
    /// sets **all three**, so the file becomes writable by everyone, not just its owner. If that's
    /// not what you want, change the bits through [`Permissions::Get`] and construct a new value.
    ///
    /// This changes only this object. Write it back to the filesystem for the change to take effect.
    ///
    /// @param yes `true` to make these permissions read-only, `false` to make them writable.
    ///
    /// ## Example
    /// ```cpp
    /// using violet::fs::experimental::Permissions;
    /// using violet::fs::experimental::posix::Mode;
    ///
    /// Permissions perms(Mode(0644));
    ///
    /// perms.SetReadonly(true);
    /// VIOLET_ASSERT(perms.Get() == Mode(0444));
    ///
    /// perms.SetReadonly(false);
    /// VIOLET_ASSERT(perms.Get() == Mode(0666)); // world-writable!
    /// ```
    constexpr void SetReadonly(bool yes) noexcept;

    /// Returns the platform-specific value behind these permissions.
    ///
    /// On Unix, this is a [`posix::Mode`] with only the permission and special bits (`07777`) set.
    [[nodiscard]]
    constexpr auto Get() const noexcept -> underlying_type
    {
        return this->n_value;
    }

    /// Returns a human-readable description of these permissions, for debugging and logging.
    ///
    /// ## Remarks
    /// The format is not stable and may change between releases. Don't parse it.
    [[nodiscard]]
    auto ToString() const -> String
    {
        return this->n_value.ToString();
    }

    friend auto operator<<(std::ostream& os, const Permissions& self) -> std::ostream&
    {
        return os << self.ToString();
    }

    /// Returns `true` if both values have exactly the same platform-specific bits.
    constexpr auto operator==(const Permissions&) const noexcept -> bool = default;

private:
#if VIOLET_PLATFORM(UNIX)
    static constexpr underlying_type kWriteBits{0222U};
#endif

    underlying_type n_value;
};

#if VIOLET_PLATFORM(UNIX)
constexpr auto Permissions::Readonly() const noexcept -> bool
{
    return (this->n_value & kWriteBits) == underlying_type{};
}

constexpr void Permissions::SetReadonly(bool yes) noexcept
{
    if (yes) {
        this->n_value &= ~kWriteBits;
    } else {
        this->n_value |= kWriteBits;
    }
}
#endif

} // namespace violet::fs::experimental
