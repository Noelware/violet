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

#include <violet/Experimental/Collections/HashMap.h>
#include <violet/Experimental/Filesystem/FileStore.h>

namespace violet::fs::experimental {

/// A mounted volume on the local machine, as seen by [`OSFileSystem`].
///
/// The name, type, mount point and mount options are read once, when the store is listed. Space
/// usage and the read-only flag are asked from the OS on every call, so they stay current.
///
/// Where the information comes from:
///
/// * **Linux**: `/proc/self/mountinfo` for listing, `statvfs` for space usage.
/// * **macOS/BSD**: `getmntinfo` for listing, `statfs` for space usage.
/// * **Windows**: `GetLogicalDriveStringsW` and `GetVolumeInformationW` for listing,
///   `GetDiskFreeSpaceExW` for space usage.
///
/// ## Remarks
/// The mount table is a snapshot. If a store is unmounted after it was listed, [`Name`],
/// [`Kind`] and [`MountPoint`] still return the old values, but [`GetSnapshot`] and
/// [`ReadOnly`] fail, or describe whatever is mounted at that path now.
///
/// ## Example
/// ```cpp
/// #include <violet/Experimental/Filesystem/OS/FileStore.h>
///
/// using violet::fs::experimental::OSFileStore;
///
/// auto store = OSFileStore::ForPath("/home");
/// VIOLET_ASSERT(store, "failed to find the store for /home");
///
/// auto snapshot = (*store)->GetSnapshot();
/// VIOLET_ASSERT(snapshot, "failed to read space usage");
/// ```
struct VIOLET_API NOELDOC_EXPERIMENTAL_SINCE("current") OSFileStore final: public FileStore {
    VIOLET_IMPLEMENTS_TYPE(OSFileStore);

    /// Returns every store currently mounted on this machine.
    ///
    /// Pseudo-filesystems such as `proc`, `sysfs` and `cgroup2` are included. Their snapshots
    /// are usually [`FileStoreSnapshot::Unbounded`].
    ///
    /// @return an iterator over the mounted stores, or an I/O error if the mount table couldn't
    /// be read.
    [[nodiscard]]
    static auto All() -> io::experimental::Result<FileStores>;

    /// Returns the store that holds `path`.
    ///
    /// When mounts are stacked, this is the one mounted last at the deepest mount point above
    /// `path`. That's the store a file created at `path` would actually land on.
    ///
    /// @param path an existing file or directory.
    /// @return the store that holds it, or an I/O error such as `NotFound`.
    [[nodiscard]]
    static auto For(violet::filesystem::PathRef path)
        -> io::experimental::Result<violet::experimental::ptr::Unique<OSFileStore>>;

    NOELDOC_SEE("violet::fs::experimental::FileStore::Name()")
    [[nodiscard]] auto Name() const noexcept -> Str override;

    NOELDOC_SEE("violet::fs::experimental::FileStore::Kind()")
    [[nodiscard]] auto Kind() const noexcept -> Str override;

    NOELDOC_SEE("violet::fs::experimental::FileStore::MountPoint()")
    [[nodiscard]] auto MountPoint() const noexcept -> violet::filesystem::PathRef override;

    NOELDOC_SEE("violet::fs::experimental::FileStore::GetSnapshot()")
    [[nodiscard]] auto GetSnapshot() const -> io::experimental::Result<FileStoreSnapshot> override;

    NOELDOC_SEE("violet::fs::experimental::FileStore::ReadOnly()")
    [[nodiscard]] auto ReadOnly() const -> io::experimental::Result<bool> override;

    /// Looks up a mount option by name.
    ///
    /// On Unix, `name` is a mount option from the per-mount and superblock options, such as
    /// `relatime` or `subvol`. An option without a value, like `relatime`, gives an empty
    /// string. One with a value gives that value, like `/@home` for `subvol=/@home`. On Windows,
    /// `label` and `serial` give the volume label and serial number.
    ///
    /// ## Example
    /// ```cpp
    /// auto subvol = store.Attribute("subvol");
    /// VIOLET_ASSERT(subvol, "failed to read mount options");
    ///
    /// if (subvol->HasValue()) {
    ///     // a btrfs subvolume, such as "/@home"
    /// }
    /// ```
    ///
    /// @param name the option to look up.
    /// @return its value, `Nothing` if it isn't set, or an I/O error.
    NOELDOC_SEE("violet::fs::experimental::FileStore::Attribute(violet::Str)")
    [[nodiscard]] auto Attribute(Str name) const -> io::experimental::Result<Optional<String>> override;

private:
    friend struct OSFileStoreSource;

    VIOLET_IMPLICIT OSFileStore() = default;

    String n_name;
    String n_kind;
    violet::filesystem::Path n_mountPoint;
    violet::experimental::HashMap<String, String> n_options;
};

} // namespace violet::fs::experimental
