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

#include <violet/Experimental/Filesystem/Dir.h>
#include <violet/Experimental/Filesystem/File.h>
#include <violet/Experimental/Filesystem/OS/File.h>
#include <violet/Experimental/Filesystem/Permissions.h>
#include <violet/Filesystem/Path.h>
#include <violet/IO/Experimental/Error.h>

namespace violet::fs::experimental {

struct FileSystem;
struct TempFile;
struct TempDir;

/// Returns the system's directory for temporary files.
///
/// On Unix, that's `$TMPDIR` if it's set and not empty, otherwise `/tmp`. On Windows, it's what
/// `GetTempPath2W` returns.
///
/// ## Remarks
/// The directory isn't checked to exist or be writable.
///
/// ## Example
/// ```cpp
/// auto tmp = violet::fs::experimental::SystemTempDirectory();
/// VIOLET_ASSERT(tmp, "failed to find the temporary directory");
/// ```
///
/// @return the temporary directory, or an I/O error if the platform couldn't report one.
VIOLET_API
NOELDOC_EXPERIMENTAL_SINCE("current")
auto SystemTempDirectory() -> io::experimental::Result<violet::filesystem::Path>;

/// Creates a file with no name, which disappears as soon as it's closed.
///
/// On Linux this uses `O_TMPFILE`. Elsewhere it creates a file in [`SystemTempDirectory`] and
/// removes its name right away.
///
/// ## Remarks
/// No other process can open the file by path, and nothing is left behind if the process
/// crashes. Use it for scratch space that never needs a name. When it does need one, for
/// example to rename it into place later, use [`TempBuilder::CreateFile`] instead.
///
/// ## Example
/// ```cpp
/// auto scratch = violet::fs::experimental::CreateAnonTempFile();
/// VIOLET_ASSERT(scratch, "failed to create scratch file");
///
/// const violet::UInt8 data[] = { 'h', 'i' };
/// VIOLET_ASSERT(scratch->Write(data), "failed to write");
/// ```
///
/// @return the open file, or an I/O error.
VIOLET_API
NOELDOC_EXPERIMENTAL_SINCE("current")
auto CreateAnonTempFile() -> io::experimental::Result<OSFile>;

/// Builds [`TempFile`]s and [`TempDir`]s with unique random names.
///
/// A name is the prefix, then random characters from `[A-Za-z0-9]`, then the suffix, such as
/// `violet-Xa93kQ2p.json`. If the name is already taken, a new one is generated and tried.
///
/// ## Remarks
/// What gets created is owner-only by default (`0600` for files, `0700` for directories), so
/// other users on the machine can't read it. Use [`TempBuilder::WithPermissions`] to change that.
///
/// ## Example
/// ```cpp
/// using violet::fs::experimental::TempBuilder;
///
/// auto file = TempBuilder().WithPrefix("upload-").WithSuffix(".bin").CreateFile();
/// VIOLET_ASSERT(file, "failed to create temp file");
/// ```
struct VIOLET_API NOELDOC_EXPERIMENTAL_SINCE("current") TempBuilder final {
    /// Creates a builder with the prefix `violet-`, no suffix, and 8 random characters.
    VIOLET_IMPLICIT TempBuilder() = default;

    /// Sets the text that goes before the random part. The default is `violet-`.
    ///
    /// @param prefix the text to put first. It must not contain a path separator.
    /// @return this builder.
    auto WithPrefix(Str prefix) -> TempBuilder&
    {
        this->n_prefix = prefix;
        return *this;
    }

    /// Sets the text that goes after the random part, such as `.json`. The default is empty.
    ///
    /// @param suffix the text to put last. It must not contain a path separator.
    /// @return this builder.
    auto WithSuffix(Str suffix) -> TempBuilder&
    {
        this->n_suffix = suffix;
        return *this;
    }

    /// Sets how many random characters the name has. The default is 8.
    ///
    /// ## Remarks
    /// With a length of zero the name is just the prefix and suffix, and creating it fails with
    /// `AlreadyExists` if that name is taken.
    ///
    /// @param length the number of random characters.
    /// @return this builder.
    auto WithRandomLength(UInt32 length) noexcept -> TempBuilder&
    {
        this->n_randomLength = length;
        return *this;
    }

    /// Sets the permissions of the file or directory that gets created.
    ///
    /// The default is owner-only: `0600` for files and `0700` for directories.
    ///
    /// @param perms the permissions to create it with.
    /// @return this builder.
    auto WithPermissions(Permissions perms) noexcept -> TempBuilder&
    {
        this->n_permissions = perms;
        return *this;
    }

    /// Creates a temp file in [`SystemTempDirectory`] on the local disk.
    ///
    /// @return the temp file, or an I/O error.
    [[nodiscard]]
    auto CreateFile() const -> io::experimental::Result<TempFile>;

    /// Creates a temp file in the directory `dir` on `fs`.
    ///
    /// ## Remarks
    /// Put the temp file in the same directory as the file it will become. Then
    /// [`TempFile::Persist`] is an atomic rename. Moving it from the system temp directory to
    /// another filesystem can't be atomic, and the rename fails with `CrossesDevices`.
    ///
    /// ## Example
    /// ```cpp
    /// auto& fs = violet::fs::experimental::FileSystems::Default();
    ///
    /// auto tmp = violet::fs::experimental::TempBuilder().WithSuffix(".toml").CreateFileIn(fs, "/etc/app");
    /// VIOLET_ASSERT(tmp, "failed to create temp file");
    /// ```
    ///
    /// @param fs the filesystem to create it on.
    /// @param dir the directory to create it in. It must exist.
    /// @return the temp file, or an I/O error.
    [[nodiscard]]
    auto CreateFileIn(FileSystem& fs, violet::filesystem::PathRef dir) const -> io::experimental::Result<TempFile>;

    /// Creates a temp directory in [`SystemTempDirectory`] on the local disk.
    ///
    /// @return the temp directory, or an I/O error.
    [[nodiscard]]
    auto CreateDir() const -> io::experimental::Result<TempDir>;

    /// Creates a temp directory in the directory `dir` on `fs`.
    ///
    /// @param fs the filesystem to create it on.
    /// @param dir the directory to create it in. It must exist.
    /// @return the temp directory, or an I/O error.
    [[nodiscard]]
    auto CreateDirIn(FileSystem& fs, violet::filesystem::PathRef dir) const -> io::experimental::Result<TempDir>;

private:
    String n_prefix = "violet-";
    String n_suffix;
    UInt32 n_randomLength = 8;
    Optional<Permissions> n_permissions;
};

/// A file with a unique name that is removed when this object is destroyed.
///
/// Create one with [`TempBuilder`]. To keep the file, call [`TempFile::Persist`] to move it into
/// place, or [`TempFile::Keep`] to leave it where it is.
///
/// ## Remarks
/// The file is removed by name, relative to the directory it was created in, which this object
/// keeps open. Renaming or moving that directory doesn't stop the cleanup. But if another
/// process replaces the file with a different one under the same name, the replacement is what
/// gets removed.
///
/// If the process crashes or is killed, nothing removes the file. Use [`CreateAnonTempFile`]
/// when that matters and the file doesn't need a name.
///
/// After [`TempFile::Persist`], [`TempFile::Keep`] or [`TempFile::Close`] succeeds, the
/// `TempFile` is empty: only destroying it or assigning to it is allowed.
///
/// ## Example
/// ```cpp
/// auto& fs = violet::fs::experimental::FileSystems::Default();
///
/// // write the new config next to the old one, then swap it in atomically:
/// auto tmp = violet::fs::experimental::TempBuilder().WithSuffix(".toml").CreateFileIn(fs, "/etc/app");
/// VIOLET_ASSERT(tmp, "failed to create temp file");
///
/// // ... write to tmp->GetFile() ...
/// VIOLET_ASSERT(tmp->GetFile().Sync(), "failed to sync");
///
/// auto file = VIOLET_MOVE(*tmp).Persist("config.toml");
/// VIOLET_ASSERT(file, "failed to replace config.toml");
/// ```
struct VIOLET_API NOELDOC_EXPERIMENTAL_SINCE("current") TempFile final {
    VIOLET_DISALLOW_CONSTRUCTOR(TempFile);
    VIOLET_DISALLOW_COPY(TempFile);
    VIOLET_IMPLICIT_MOVE(TempFile);

    /// Closes and removes the file, unless it was persisted, kept or already closed.
    ///
    /// Errors are ignored. Call [`TempFile::Close`] to see them.
    ~TempFile();

    /// Returns the open file.
    [[nodiscard]]
    auto GetFile() noexcept -> File&
    {
        return *this->n_file;
    }

    NOELDOC_SEE("violet::fs::experimental::TempFile::GetFile()")
    [[nodiscard]]
    auto GetFile() const noexcept -> const File&
    {
        return *this->n_file;
    }

    /// Returns the path the file was created at, for showing to a user or passing to another
    /// program.
    ///
    /// ## Remarks
    /// Don't use it to reopen or remove the file. It's only accurate as long as nothing renames
    /// the file or a directory above it. The `TempFile` itself works through the directory it
    /// holds open, not this path.
    [[nodiscard]]
    auto Path() const noexcept -> violet::filesystem::PathRef
    {
        return this->n_path;
    }

    /// Renames the file to `to`, replacing whatever is there, and returns it still open.
    ///
    /// A relative `to` is resolved against the directory the temp file was created in. On the
    /// same filesystem, the rename is atomic: other processes see either the old file or the new
    /// one, never a partly written one.
    ///
    /// ## Remarks
    /// Call [`File::Sync`] before persisting if the contents must survive a crash. After a
    /// crash, the rename can be on disk while the data isn't.
    ///
    /// If this fails, the `TempFile` is left as it was, and it still removes the file when
    /// destroyed.
    ///
    /// ## Example
    /// ```cpp
    /// auto file = VIOLET_MOVE(tmp).Persist("config.toml");
    /// VIOLET_ASSERT(file, "failed to persist");
    /// ```
    ///
    /// @param to where to move the file.
    /// @return the open file, or an I/O error such as `CrossesDevices`.
    [[nodiscard]]
    auto Persist(
        violet::filesystem::PathRef to) && -> io::experimental::Result<violet::experimental::ptr::Unique<struct File>>;

    /// Renames the file to `to` inside `target`, replacing whatever is there, and returns it
    /// still open.
    ///
    /// The same as [`TempFile::Persist(violet::filesystem::PathRef)`], but relative to `target`
    /// instead of the directory the temp file was created in.
    ///
    /// @param target the directory to move the file into. It must be on the same filesystem.
    /// @param to its new name, relative to `target`.
    /// @return the open file, or an I/O error. On failure the `TempFile` is left as it was.
    [[nodiscard]]
    auto Persist(Dir& target,
        violet::filesystem::PathRef to) && -> io::experimental::Result<violet::experimental::ptr::Unique<struct File>>;

    /// Stops managing the file and leaves it where it is, under its random name.
    ///
    /// Use [`TempFile::Path`] beforehand if you need to know where that is.
    ///
    /// @return the open file.
    [[nodiscard]]
    auto Keep() && noexcept -> violet::experimental::ptr::Unique<struct File>;

    /// Closes and removes the file now, and reports any error.
    ///
    /// The destructor does the same thing but ignores errors.
    ///
    /// @return nothing on success, or an I/O error.
    auto Close() && -> io::experimental::Result<void>;

private:
    friend struct TempBuilder;

    TempFile(violet::experimental::ptr::Unique<struct File> file, violet::experimental::ptr::Unique<Dir> parent,
        String name, violet::filesystem::Path path) noexcept;

    violet::experimental::ptr::Unique<struct File> n_file;
    violet::experimental::ptr::Unique<Dir> n_parent; // null once persisted, kept or closed
    String n_name;
    violet::filesystem::Path n_path;
};

/// A directory with a unique name that is removed, with everything inside it, when this object
/// is destroyed.
///
/// Create one with [`TempBuilder`]. The directory stays open, so [`TempDir::Dir`] can create and
/// open files inside it without going through paths.
///
/// ## Remarks
/// Removal works like [`Dir::RemoveAll`]: symbolic links inside are removed, not followed, so
/// cleanup never deletes anything outside the directory.
///
/// If the process crashes or is killed, nothing removes the directory.
///
/// After [`TempDir::Keep`] or [`TempDir::Close`] succeeds, the `TempDir` is empty: only
/// destroying it or assigning to it is allowed.
///
/// ## Example
/// ```cpp
/// auto tmp = violet::fs::experimental::TempBuilder().WithPrefix("build-").CreateDir();
/// VIOLET_ASSERT(tmp, "failed to create temp directory");
///
/// VIOLET_ASSERT(tmp->Dir().CreateDirAll("obj/x86_64"), "failed to create directories");
/// ```
struct VIOLET_API NOELDOC_EXPERIMENTAL_SINCE("current") TempDir final {
    VIOLET_DISALLOW_CONSTRUCTOR(TempDir);
    VIOLET_DISALLOW_COPY(TempDir);
    VIOLET_IMPLICIT_MOVE(TempDir);

    /// Removes the directory and everything in it, unless it was kept or already closed.
    ///
    /// Errors are ignored. Call [`TempDir::Close`] to see them.
    ~TempDir();

    /// Returns the open directory, for working inside it without going through paths.
    [[nodiscard]]
    auto Dir() noexcept -> struct Dir&
    {
        return *this->n_dir;
    }

    /// Returns the path the directory was created at, for showing to a user or passing to
    /// another program.
    ///
    /// ## Remarks
    /// Prefer [`TempDir::Dir`] for working inside the directory. The path is only accurate as
    /// long as nothing renames a directory above it.
    [[nodiscard]]
    auto Path() const noexcept -> violet::filesystem::PathRef
    {
        return this->n_path;
    }

    /// Stops managing the directory and leaves it, and everything in it, where it is.
    ///
    /// @return the path it was created at.
    [[nodiscard]]
    auto Keep() && noexcept -> violet::filesystem::Path;

    /// Removes the directory and everything in it now, and reports any error.
    ///
    /// The destructor does the same thing but ignores errors.
    ///
    /// @return nothing on success, or an I/O error.
    auto Close() && -> io::experimental::Result<void>;

private:
    friend struct TempBuilder;

    TempDir(violet::experimental::ptr::Unique<struct Dir> dir, violet::experimental::ptr::Unique<struct Dir> parent,
        String name, violet::filesystem::Path path) noexcept;

    violet::experimental::ptr::Unique<struct Dir> n_dir;
    violet::experimental::ptr::Unique<struct Dir> n_parent;
    String n_name;
    violet::filesystem::Path n_path;
};

} // namespace violet::fs::experimental
