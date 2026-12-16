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

#include <violet/Experimental/Language/Cast.h>
#include <violet/Filesystem/Path.h>
#include <violet/IO/Experimental/Descriptor.h>
#include <violet/IO/Experimental/Error.h>
#include <violet/Iterator.h>

namespace violet::fs::experimental {

struct FileStore;

/// The backend half of [`FileStores`]: yields one [`FileStore`] at a time.
///
/// A [`FileSystem`] that supports [`Feature::FileStores`] implements this and wraps it in a
/// [`FileStores`] iterator. Callers never use it directly.
///
/// ## Remarks
/// A failure to read one store is yielded as an error item. It doesn't end the iteration, so the
/// caller can skip it and keep going.
struct VIOLET_API NOELDOC_EXPERIMENTAL_SINCE("current") FileStoreSource {
    /// A file store, or the error hit while reading it.
    using Item = io::experimental::Result<violet::experimental::ptr::Unique<FileStore>>;

    virtual ~FileStoreSource() = default;

    /// Returns the next file store, or `Nothing` when there are no more.
    ///
    /// @return the next item, or `Nothing` once exhausted.
    virtual auto NextEntry() -> Optional<Item> = 0;

protected:
    VIOLET_IMPLICIT_COPY_AND_MOVE(FileStoreSource);
    VIOLET_IMPLICIT FileStoreSource() = default;
};

/// Space usage of a [`FileStore`] at a moment in time, as returned by [`FileStore::GetSnapshot`].
///
/// Every field is in bytes. A field without a value means the backend can't report it.
///
/// ## Remarks
/// The numbers can be stale as soon as they're returned, because other processes keep writing
/// to the store. Use them for reporting and estimates, not to guarantee that a write will fit.
///
/// ## Example
/// ```cpp
/// violet::fs::experimental::FileStore& store = /* ... */;
///
/// auto snapshot = store.GetSnapshot();
/// VIOLET_ASSERT(snapshot, "failed to read file store usage");
///
/// if (!snapshot->Unbounded() && snapshot->Available.HasValue()) {
///     auto available = *snapshot->Available;
///     // ...
/// }
/// ```
struct VIOLET_API NOELDOC_EXPERIMENTAL_SINCE("current") FileStoreSnapshot final {
    /// The total size of the store.
    Optional<UInt64> Total = 0;

    /// The space the current process can still use. It can be smaller than [`Free`] when space
    /// is reserved for privileged users, like `f_bavail` from `statvfs`.
    Optional<UInt64> Available = 0;

    /// The unused space, including space only privileged users can use, like `f_bfree` from
    /// `statvfs`.
    Optional<UInt64> Free = 0;

    /// The store's preferred block size, which is the allocation unit behind the other numbers.
    Optional<UInt64> BlockSize = 0;

    /// Returns `true` if this store has no fixed capacity.
    ///
    /// That is the case when each of [`Total`], [`Available`] and [`Free`] is either missing or
    /// zero, as with in-memory stores and pseudo-filesystems such as `proc` and `sysfs`, which
    /// report zero sizes from `statvfs`.
    [[nodiscard]]
    auto Unbounded() const noexcept -> bool
    {
        return (!this->Total.HasValue() || this->Total == 0U) && (!this->Available.HasValue() || this->Available == 0U)
            && (!this->Free.HasValue() || this->Free == 0U);
    }
};

/// A place where a [`FileSystem`] keeps its files: a mounted volume, a partition, a drive, or
/// whatever the backend uses.
///
/// File stores are listed with a [`FileStores`] iterator, which is available only when the
/// filesystem reports [`Feature::FileStores`].
///
/// ## Remarks
/// A backend only has to implement [`Name`], [`Kind`] and [`MountPoint`]. By default
/// [`ReadOnly`] returns `false` and [`Attribute`] returns `Nothing`.
///
/// ## Example
/// ```cpp
/// violet::fs::experimental::FileStore& store = /* ... */;
///
/// auto readOnly = store.ReadOnly();
/// VIOLET_ASSERT(readOnly, "failed to check whether the store is read-only");
/// VIOLET_ASSERT(!*readOnly, "expected a writable store");
/// ```
struct VIOLET_API NOELDOC_EXPERIMENTAL_SINCE("current") FileStore: public violet::experimental::Typed {
    virtual ~FileStore() = default;

    /// Returns the name of this store, such as `/dev/nvme0n1p2` on Linux or `C:` on Windows.
    [[nodiscard]]
    virtual auto Name() const noexcept -> Str = 0;

    /// Returns the type of this store, such as `ext4`, `apfs`, `NTFS` or `tmpfs`.
    ///
    /// The value comes from the backend as-is. Don't expect the same spelling on every platform.
    [[nodiscard]]
    virtual auto Kind() const noexcept -> Str = 0;

    /// Returns the path where this store is attached to the filesystem, such as `/` or `/home`.
    [[nodiscard]]
    virtual auto MountPoint() const noexcept -> violet::filesystem::PathRef = 0;

    /// Returns the current space usage of this store.
    ///
    /// @return a [`FileStoreSnapshot`], or an I/O error.
    [[nodiscard]]
    virtual auto GetSnapshot() const -> io::experimental::Result<FileStoreSnapshot>
    {
        return Err(VIOLET_IO_ERROR(Unsupported, "not supported by this file store"));
    }

    /// Returns `true` if this store is mounted read-only.
    ///
    /// @return whether the store is read-only, or an I/O error.
    [[nodiscard]]
    virtual auto ReadOnly() const -> io::experimental::Result<bool>
    {
        return false;
    }

    /// Returns a backend-specific attribute of this store, such as a mount option or volume label.
    ///
    /// The available names depend on the backend.
    ///
    /// @param name the attribute to look up.
    /// @return the attribute's value, `Nothing` if the store doesn't have it, or an I/O error.
    [[nodiscard]]
    virtual auto Attribute([[maybe_unused]] Str name) const -> io::experimental::Result<Optional<String>>
    {
        return Nothing;
    }

protected:
    VIOLET_DISALLOW_COPY_AND_MOVE(FileStore);
    VIOLET_IMPLICIT FileStore() = default;
};

/// An iterator over the file stores of a [`FileSystem`].
///
/// Each item is a `Result`: an error for a store that couldn't be read doesn't end the
/// iteration.
///
/// ## Example
/// ```cpp
/// violet::fs::experimental::FileStores stores = /* ... */;
///
/// while (auto item = stores.Next()) {
///     VIOLET_ASSERT(*item, "failed to read file store");
///
///     auto& store = **item;
///     // store->Name(), store->MountPoint(), ...
/// }
/// ```
struct VIOLET_API NOELDOC_EXPERIMENTAL_SINCE("current") FileStores final: public Iterator<FileStores> {
    /// A file store, or the error hit while reading it.
    using Item = FileStoreSource::Item;

    /// Creates an iterator that pulls file stores from `source`.
    ///
    /// @param source the backend that yields the file stores.
    VIOLET_EXPLICIT FileStores(violet::experimental::ptr::Unique<FileStoreSource> source)
        : n_source(VIOLET_MOVE(source))
    {
    }

    /// Returns the next file store, or `Nothing` when there are no more.
    ///
    /// @return the next item, or `Nothing` once exhausted.
    auto Next() -> Optional<Item>
    {
        return this->n_source->NextEntry();
    }

private:
    violet::experimental::ptr::Unique<FileStoreSource> n_source;
};

} // namespace violet::fs::experimental
