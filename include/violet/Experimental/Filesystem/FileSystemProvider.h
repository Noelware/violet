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
#include <violet/Experimental/Own.h>
#include <violet/Filesystem/Path.h>
#include <violet/IO/Experimental/Error.h>

namespace violet::fs::experimental {

struct FileSystem;

/// Options passed to [`FileSystemProvider::NewFileSystem`], as `key -> value` strings.
///
/// Which keys mean something depends on the provider. For example, an archive provider might
/// accept `create=true` to make the archive if it doesn't exist.
using ProviderOptions = violet::experimental::HashMap<String, String>;

/// Creates and keeps track of every [`FileSystem`] for one URI scheme.
///
/// Each provider handles a single scheme, such as `file` for the local disk, `zip` for archives,
/// or `mem` for in-memory trees. A URI like `zip:///srv/app/assets.zip` picks the provider by its
/// scheme, and the rest of the URI tells that provider which filesystem is meant.
///
/// ## Remarks
/// A provider must outlive every filesystem it creates, because [`FileSystem::Provider`] returns
/// a reference to it. Install providers once and keep them for the rest of the process.
///
/// A provider can be called from several threads at once, so implementations have to protect any
/// table of open filesystems they keep.
///
/// ## Example
/// ```cpp
/// violet::fs::experimental::FileSystemProvider& zip = /* ... */;
///
/// auto fs = zip.NewFileSystem("zip:///srv/app/assets.zip", { { "create", "true" } });
/// VIOLET_ASSERT(fs, "failed to open archive");
///
/// auto again = zip.GetFileSystem("zip:///srv/app/assets.zip");
/// VIOLET_ASSERT(again, "the archive should still be open");
/// ```
struct VIOLET_API NOELDOC_EXPERIMENTAL_SINCE("current") FileSystemProvider {
    virtual ~FileSystemProvider() = default;

    /// Returns the URI scheme this provider handles, such as `file` or `zip`, without the `:`.
    ///
    /// Schemes are compared case-insensitively, so return it in lowercase.
    [[nodiscard]]
    virtual auto Scheme() const noexcept -> Str = 0;

    /// Creates a new filesystem for `uri`.
    ///
    /// The provider keeps track of it, so later calls to [`FileSystemProvider::GetFileSystem`]
    /// with the same `uri` return it until it is closed.
    ///
    /// @param uri which filesystem to create. Its scheme must match [`FileSystemProvider::Scheme`].
    /// @param options settings specific to this provider. Unknown keys should be ignored.
    /// @return the new filesystem, or an I/O error such as `AlreadyExists` if one is already open
    /// for `uri`, or `InvalidInput` if `uri` is malformed.
    [[nodiscard]]
    virtual auto NewFileSystem(Str uri, const ProviderOptions& options)
        -> io::experimental::Result<violet::experimental::Own<FileSystem>> = 0;

    /// Opens the file at `path` on `host` as a filesystem, such as an archive, by asking each
    /// installed provider in turn.
    ///
    /// The first provider that accepts the file wins, like Java's `FileSystems.newFileSystem(Path)`.
    ///
    /// @param host the filesystem that holds the file.
    /// @param path the file to open as a filesystem.
    /// @param options settings passed through to the provider.
    /// @return the new filesystem, or `Unsupported` if no provider recognizes the file.
    [[nodiscard]]
    virtual auto NewFileSystem(FileSystem& host, violet::filesystem::PathRef path, const ProviderOptions& options = {})
        -> io::experimental::Result<violet::experimental::Own<FileSystem>> = 0;

    /// Returns the filesystem already open for `uri`.
    ///
    /// Unlike [`FileSystemProvider::NewFileSystem`], this never creates one. The exception is
    /// providers whose filesystem always exists, such as `file`, which return the same instance
    /// every time.
    ///
    /// @param uri which filesystem to look up. Its scheme must match [`FileSystemProvider::Scheme`].
    /// @return the open filesystem, or an I/O error such as `NotFound` if none is open for `uri`
    /// or it has been closed.
    [[nodiscard]]
    virtual auto GetFileSystem(Str uri) -> io::experimental::Result<violet::experimental::Own<FileSystem>> = 0;

protected:
    VIOLET_DISALLOW_COPY_AND_MOVE(FileSystemProvider);
    VIOLET_IMPLICIT FileSystemProvider() = default;
};

} // namespace violet::fs::experimental
