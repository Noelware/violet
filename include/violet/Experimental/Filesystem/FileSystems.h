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

#include <violet/Experimental/Filesystem/FileSystemProvider.h>
#include <violet/Experimental/Unique.h>
#include <violet/Filesystem/Path.h>
#include <violet/IO/Experimental/Error.h>

namespace violet::fs::experimental {

struct OSFileSystem;

/// The process-wide registry of [`FileSystemProvider`]s, and the way to reach any [`FileSystem`]
/// by URI.
///
/// The `file` provider, which serves [`OSFileSystem`], is always installed. Every other provider
/// has to be installed explicitly with [`FileSystems::Install`], usually once at the top of
/// `main`.
///
/// ## Remarks
/// Providers aren't discovered automatically, the way Java's `ServiceLoader` finds them. Static
/// initializers in static libraries can be dropped by the linker, so self-registering providers
/// wouldn't be reliable.
///
/// Installed providers are never removed, so a reference returned by [`FileSystems::Provider`]
/// stays valid for the rest of the process. Every function here can be called from any thread.
///
/// ## Example
/// ```cpp
/// #include <violet/Experimental/Filesystem/FileSystems.h>
/// #include <violet/Experimental/Filesystem/OS/FileSystem.h>
///
/// using violet::fs::experimental::FileSystems;
///
/// VIOLET_ASSERT(FileSystems::Install<ZipFileSystemProvider>(), "zip provider already installed");
///
/// auto& disk = FileSystems::Default();
/// VIOLET_ASSERT(disk.CreateDirAll("/srv/app/cache"), "failed to create directories");
///
/// auto assets = FileSystems::NewFileSystem(disk, "/srv/app/assets.zip");
/// VIOLET_ASSERT(assets, "failed to open archive");
/// ```
struct VIOLET_API NOELDOC_EXPERIMENTAL_SINCE("current") FileSystems final {
    VIOLET_DISALLOW_CONSTRUCTOR(FileSystems);

    /// Returns the local disk's filesystem.
    ///
    /// This is the filesystem behind the `file` provider, and the one every free function in
    /// `violet::filesystem` operates on. It lives for the whole process.
    [[nodiscard]]
    static auto Default() noexcept -> OSFileSystem&;

    /// Installs `provider` for the rest of the process.
    ///
    /// @param provider the provider to install. Its [`FileSystemProvider::Scheme`] must not be
    /// taken already.
    /// @return nothing on success, or `AlreadyExists` if a provider for that scheme is installed.
    static auto Install(violet::experimental::ptr::Unique<FileSystemProvider> provider)
        -> io::experimental::Result<void>;

    /// Constructs an `FSP` from `args` and installs it for the rest of the process.
    ///
    /// The same as [`FileSystems::Install`] with `Unique<FileSystemProvider>::New<FSP>(args...)`.
    ///
    /// ## Example
    /// ```cpp
    /// VIOLET_ASSERT(FileSystems::Install<MemoryFileSystemProvider>(), "mem provider already installed");
    /// ```
    ///
    /// @tparam FSP the provider type to construct.
    /// @param args forwarded to `FSP`'s constructor.
    /// @return nothing on success, or `AlreadyExists` if a provider for that scheme is installed.
    template<std::derived_from<FileSystemProvider> FSP, typename... Args>
        requires std::constructible_from<FSP, Args...>
    static auto Install(Args&&... args) -> io::experimental::Result<void>
    {
        return FileSystems::Install(
            violet::experimental::ptr::Unique<FileSystemProvider>::New<FSP>(VIOLET_FWD(Args, args)...));
    }

    /// Returns the installed provider for `scheme`, compared case-insensitively.
    ///
    /// @param scheme the scheme to look up, such as `file` or `zip`, without the `:`.
    /// @return the provider, or `Nothing` if none is installed for `scheme`.
    [[nodiscard]]
    static auto Provider(Str scheme) noexcept -> Optional<FileSystemProvider&>;

    /// Returns every installed provider, `file` included.
    ///
    /// The list is a copy taken when this is called, so a provider installed afterwards won't be
    /// in it. The pointers themselves stay valid for the rest of the process.
    [[nodiscard]]
    static auto Providers() -> Span<FileSystemProvider* const>;

    /// Creates a filesystem through the provider for `uri`'s scheme.
    ///
    /// The same as `Provider(scheme)` followed by [`FileSystemProvider::NewFileSystem`].
    ///
    /// ## Example
    /// ```cpp
    /// auto assets = FileSystems::NewFileSystem("zip:///srv/app/assets.zip", { { "create", "true" } });
    /// VIOLET_ASSERT(assets, "failed to open archive");
    /// ```
    ///
    /// @param uri which filesystem to create, such as `zip:///srv/app/assets.zip`.
    /// @param options settings passed through to the provider.
    /// @return the new filesystem, or an I/O error: `InvalidInput` if `uri` has no scheme,
    /// `NotFound` if no provider handles it, or whatever the provider returns, such as
    /// `AlreadyExists`.
    [[nodiscard]]
    static auto NewFileSystem(Str uri, const ProviderOptions& options = {})
        -> io::experimental::Result<violet::experimental::Own<FileSystem>>;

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
    static auto NewFileSystem(FileSystem& host, violet::filesystem::PathRef path, const ProviderOptions& options = {})
        -> io::experimental::Result<violet::experimental::Own<FileSystem>>;

    /// Returns the filesystem already open for `uri`.
    ///
    /// The same as `Provider(scheme)` followed by [`FileSystemProvider::GetFileSystem`]. A
    /// `file:` URI always succeeds and returns the filesystem behind [`FileSystems::Default`].
    ///
    /// @param uri which filesystem to look up, such as `zip:///srv/app/assets.zip`.
    /// @return the open filesystem, or `NotFound` if no provider handles the scheme or nothing is
    /// open for `uri`.
    [[nodiscard]]
    static auto Get(Str uri) -> io::experimental::Result<violet::experimental::Own<FileSystem>>;
};

} // namespace violet::fs::experimental
