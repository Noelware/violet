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
//
//! # `violet/Experimental/Filesystem/Extensions/XAttr.h`
//! Extended attributes (xattrs): small named values stored alongside a file's data and metadata.
//!
//! Each attribute is a key, such as `user.mime_type`, mapped to a value of raw bytes. Every function
//! here works on an open file descriptor, so it acts on the file itself and never follows or races
//! on a path.
//!
//! ## Remarks
//! What keys are allowed depends on the platform and filesystem:
//!
//! * On **Linux**, keys must start with a namespace: `user.`, `trusted.`, `security.`, or `system.`.
//!   Unprivileged processes can generally only use `user.`, and some filesystems (`tmpfs` before
//!   Linux 6.6, for example) don't support `user.` attributes at all.
//! * On **macOS**, keys have no namespace, and the system reserves keys starting with `com.apple.`
//!   (such as `com.apple.quarantine`).
//!
//! If the filesystem doesn't support extended attributes, every function returns an error
//! (`ENOTSUP` on both Linux and macOS).
//!
//! ## Example
//! ```cpp
//! #include <violet/Experimental/Filesystem/Extensions/XAttr.h>
//!
//! namespace ext = violet::fs::experimental::ext;
//!
//! auto file = /* open a file */;
//!
//! const UInt8 value[] = { 'h', 'i' };
//! VIOLET_ASSERT(ext::SetXAttr(file.Borrow(), "user.greeting", value));
//!
//! auto got = ext::GetXAttr(file.Borrow(), "user.greeting");
//! VIOLET_ASSERT(got && got->HasValue());
//! VIOLET_ASSERT((**got == Vec<UInt8>{ 'h', 'i' }));
//!
//! VIOLET_ASSERT(ext::RemoveXAttr(file.Borrow(), "user.greeting"));
//! VIOLET_ASSERT(got = ext::GetXAttr(file.Borrow(), "user.greeting"), got && !got->HasValue());
//! ```

#pragma once

#include <violet/Experimental/Pair.h>
#include <violet/Experimental/Unique.h>
#include <violet/IO/Experimental/Descriptor.h>
#include <violet/IO/Experimental/Error.h>
#include <violet/Iterator.h>

namespace violet::fs::experimental::ext {
namespace xattr {
struct Iter;
}

/// Returns the value of the extended attribute `key` on the file `fd`, or `Nothing` if the file
/// has no attribute with that key.
///
/// ## Remarks
/// The value is read in two steps: one call asks for its size, and a second reads it. If another
/// process changes the attribute in between so that it grows, the read fails with `ERANGE`.
///
/// @param fd the file to read from.
/// @param key the attribute's name, such as `user.mime_type`.
/// @return the attribute's value, `Nothing` if it isn't set, or an I/O error.
VIOLET_API
NOELDOC_EXPERIMENTAL_SINCE("current")
auto GetXAttr(io::experimental::RawFd fd, Str key) -> io::experimental::Result<Optional<Vec<UInt8>>>;

/// Returns the value of the extended attribute `key` on the file `fd`, or `Nothing` if the file
/// has no attribute with that key.
///
/// The same as [`GetXAttr(RawFd, Str)`], for anything that can lend out a file descriptor.
///
/// @param fd the file to read from.
/// @param key the attribute's name, such as `user.mime_type`.
/// @return the attribute's value, `Nothing` if it isn't set, or an I/O error.
template<io::experimental::AsFd Fd>
NOELDOC_EXPERIMENTAL_SINCE("current")
auto GetXAttr(Fd fd, Str key) -> io::experimental::Result<Optional<Vec<UInt8>>>
{
    return GetXAttr(fd.Borrow().Get(), key);
}

/// Sets the extended attribute `key` on the file `fd` to `value`, creating it if it doesn't exist
/// and replacing it if it does.
///
/// ## Remarks
/// Filesystems limit how large a value can be: 64 KiB is the most Linux allows, and `ext4` only
/// allows as much as fits in one filesystem block (usually 4 KiB). If `value` is too large, this
/// returns `E2BIG` or `ENOSPC`.
///
/// @param fd the file to write to.
/// @param key the attribute's name, such as `user.mime_type`.
/// @param value the bytes to store. It may be empty.
/// @return nothing on success, or an I/O error.
VIOLET_API
NOELDOC_EXPERIMENTAL_SINCE("current")
auto SetXAttr(io::experimental::RawFd fd, Str key, Span<const UInt8> value) -> io::experimental::Result<void>;

/// Sets the extended attribute `key` on the file `fd` to `value`, creating it if it doesn't exist
/// and replacing it if it does.
///
/// The same as [`SetXAttr(RawFd, Str, Span<const UInt8>)`], for anything that can lend out a
/// file descriptor.
///
/// @param fd the file to write to.
/// @param key the attribute's name, such as `user.mime_type`.
/// @param value the bytes to store. It may be empty.
/// @return nothing on success, or an I/O error.
template<io::experimental::AsFd Fd>
NOELDOC_EXPERIMENTAL_SINCE("current")
auto SetXAttr(Fd fd, Str key, Span<const UInt8> value) -> io::experimental::Result<void>
{
    return SetXAttr(fd.Borrow().Get(), key, value);
}

/// Removes the extended attribute `key` from the file `fd`.
///
/// ## Remarks
/// Unlike [`GetXAttr`], removing an attribute that isn't set is an error: `ENODATA` on Linux and
/// `ENOATTR` on macOS.
///
/// @param fd the file to remove the attribute from.
/// @param key the attribute's name, such as `user.mime_type`.
/// @return nothing on success, or an I/O error.
VIOLET_API
NOELDOC_EXPERIMENTAL_SINCE("current")
auto RemoveXAttr(io::experimental::RawFd fd, Str key) -> io::experimental::Result<void>;

/// Removes the extended attribute `key` from the file `fd`.
///
/// The same as [`RemoveXAttr(RawFd, Str)`], for anything that can lend out a file descriptor.
///
/// @param fd the file to remove the attribute from.
/// @param key the attribute's name, such as `user.mime_type`.
/// @return nothing on success, or an I/O error.
template<io::experimental::AsFd Fd>
NOELDOC_EXPERIMENTAL_SINCE("current")
auto RemoveXAttr(Fd fd, Str key) -> io::experimental::Result<void>
{
    return RemoveXAttr(fd.Borrow().Get(), key);
}

/// Returns an iterator over every extended attribute on the file `fd`, yielding each key along
/// with its value.
///
/// The list of keys is read once, when this is called. Each value is read when the iterator
/// reaches it.
///
/// ## Remarks
/// The iterator keeps using `fd` and does not own it. Keep the file open for as long as the
/// iterator is in use.
///
/// The list only shows the keys the caller is allowed to see. On Linux, for example,
/// unprivileged processes don't see `trusted.` attributes.
///
/// @param fd the file whose attributes to list.
/// @return an iterator over `(key, value)` pairs, or an I/O error if the keys couldn't be listed.
///
/// ## Example
/// ```cpp
/// namespace ext = violet::fs::experimental::ext;
///
/// auto iter = ext::XAttrs(file.Borrow());
/// VIOLET_ASSERT(iter);
///
/// while (auto item = iter->Next()) {
///     VIOLET_ASSERT(*item);
///     auto& [key, value] = **item;
///     std::cout << key << " = " << value.size() << " bytes\n";
/// }
/// ```
VIOLET_API
NOELDOC_EXPERIMENTAL_SINCE("current")
auto XAttrs(io::experimental::RawFd fd) -> io::experimental::Result<xattr::Iter>;

namespace xattr {

/// An iterator over the extended attributes of a file, returned by [`XAttrs`].
///
/// Each item is a `(key, value)` pair, or an I/O error if that attribute's value couldn't be read.
/// An error doesn't end the iteration: calling [`Iter::Next`] again moves on to the next key.
///
/// ## Remarks
/// The keys are read when the iterator is created, so attributes added afterwards don't show up.
/// If an attribute is removed before the iterator reaches it, it is still yielded, with an empty
/// value.
struct VIOLET_API NOELDOC_EXPERIMENTAL_SINCE("current") Iter final: public Iterator<Iter> {
    VIOLET_DISALLOW_COPY(Iter);

    VIOLET_IMPLICIT Iter(Iter&& other) noexcept;
    auto operator=(Iter&& other) noexcept -> Iter&;

    ~Iter();

    /// The value this iterator yields: a `(key, value)` pair, or the error from reading the value.
    using Item = io::experimental::Result<violet::experimental::Pair<String, Vec<UInt8>>>;

    /// Moves on to the next attribute, reads its value, and returns it, or returns `Nothing` once
    /// every attribute has been yielded.
    auto Next() -> Optional<Item>;

private:
    friend auto ext::XAttrs(io::experimental::RawFd fd) -> io::experimental::Result<xattr::Iter>;
    struct Impl;

    VIOLET_EXPLICIT Iter(io::experimental::RawFd fd);

    violet::experimental::ptr::Unique<Impl> n_impl;
};

} // namespace xattr

/// Returns an iterator over every extended attribute on the file `fd`, yielding each key along
/// with its value.
///
/// The same as [`XAttrs(RawFd)`], for anything that can lend out a file descriptor. The iterator
/// does not own the descriptor, so the file must stay open for as long as the iterator is in use.
///
/// @param fd the file whose attributes to list.
/// @return an iterator over `(key, value)` pairs, or an I/O error if the keys couldn't be listed.
template<io::experimental::AsFd Fd>
NOELDOC_EXPERIMENTAL_SINCE("current")
auto XAttrs(Fd fd) -> io::experimental::Result<xattr::Iter>
{
    return XAttrs(fd.Borrow().Get());
}

} // namespace violet::fs::experimental::ext
