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

#include <violet/Language/Macros.h>

#if VIOLET_PLATFORM(UNIX)

#include <violet/Experimental/Filesystem/FileSystemProvider.h>
#include <violet/Experimental/Filesystem/Metadata.h>
#include <violet/Experimental/Filesystem/OS/Dir.h>
#include <violet/Experimental/Filesystem/OS/File.h>
#include <violet/Experimental/Filesystem/OS/FileSystem.h>
#include <violet/Experimental/Filesystem/OpenOptions.h>
#include <violet/Experimental/Filesystem/Unix/Permission.h>
#include <violet/Experimental/Filesystem/Unix/internals.h>
#include <violet/Experimental/Own.h>

#include <cstdlib>
#include <fcntl.h>
#include <sys/stat.h>
#include <unistd.h>

using namespace violet::io::experimental;
using namespace violet::experimental;
using namespace violet::filesystem;

namespace violet::fs::experimental {
namespace {

using io::experimental::Result;
using violet::experimental::ptr::Unique;

constexpr UInt kCopyBufferSize = 64 * 1024;

auto sharedFileSystem() -> Own<OSFileSystem>&
{
    static auto instance = Own<OSFileSystem>::New();
    return instance;
}

struct LocalProvider final: public FileSystemProvider {
    [[nodiscard]]
    auto Scheme() const noexcept -> Str override
    {
        return "file";
    }

    [[nodiscard]]
    auto NewFileSystem(Str, const ProviderOptions&) -> Result<Own<FileSystem>> override
    {
        return Err(VIOLET_IO_ERROR(AlreadyExists, "the local disk is always open; use `FileSystems::Get`"));
    }

    [[nodiscard]]
    auto NewFileSystem(FileSystem&, PathRef, const ProviderOptions&) -> Result<Own<FileSystem>> override
    {
        return Err(VIOLET_IO_ERROR(Unsupported, "the `file` provider can't open a file as a filesystem"));
    }

    [[nodiscard]]
    auto GetFileSystem(Str uri) -> Result<Own<FileSystem>> override
    {
        if (!uri.starts_with("file:")) {
            return Err(VIOLET_IO_ERROR(InvalidInput, "not a `file:` URI"));
        }

        return Own<FileSystem>(sharedFileSystem());
    }
};

auto localProvider() -> LocalProvider&
{
    static LocalProvider instance;
    return instance;
}

auto statPath(PathRef path, struct stat& st) -> Int32
{
    return path.WithCStr([&](const char* cpath) -> Int32 { return ::stat(cpath, &st); });
}

} // namespace

auto internal::CopyByReading(Int32 input, Int32 output) -> Result<UInt64>
{
    Vec<UInt8> buf(kCopyBufferSize);
    UInt64 total = 0;

    while (true) {
        VIOLET_TRY(const UInt read, io::experimental::fd_internal::read(input, buf));
        if (read == 0) {
            return total;
        }

        VIOLET_TRY_VOID(io::experimental::fd_internal::write(output, Span<const UInt8>(buf.data(), read)));
        total += read;
    }
}

auto OSFileSystem::shared() -> OSFileSystem&
{
    return *sharedFileSystem();
}

auto OSFileSystem::Provider() const noexcept -> FileSystemProvider&
{
    return localProvider();
}

auto OSFileSystem::Features() const noexcept -> Bitflags<Feature>
{
    Bitflags<Feature> features(Feature::Symlinks);
    features.Apply(Feature::Permissions);
    features.Apply(Feature::ExtendedAttributes);
    features.Apply(Feature::FileStores);

    return features;
}

auto OSFileSystem::RootDirectories() const -> Vec<Path>
{
    return {"/"};
}

auto OSFileSystem::Open(PathRef path, const OpenOptions& options, FileAttributes attrs) -> Result<Unique<File>>
{
    VIOLET_TRY(auto fd, internal::OpenAt(AT_FDCWD, path, options, attrs));
    return Unique<File>::New<OSFile>(OSFile::FromRaw(VIOLET_MOVE(fd).IntoRawFd()));
}

auto OSFileSystem::OpenDir(PathRef path) -> Result<Unique<Dir>>
{
    const Int32 fd = path.WithCStr(
        [](const char* cpath) -> Int32 { return VIOLET_PERFORM(::open(cpath, O_RDONLY | O_DIRECTORY | O_CLOEXEC)); });

    if (fd == -1) {
        return Err(io::experimental::Error::OSError());
    }

    return Unique<Dir>::New<OSDir>(OSDir::FromRaw(fd));
}

auto OSFileSystem::Metadata(PathRef path, SymlinkResolution resolution) -> Result<struct Metadata>
{
    return violet::fs::experimental::Metadata::For(path, resolution);
}

auto OSFileSystem::Canonicalize(PathRef path) -> Result<violet::filesystem::Path>
{
    auto* resolved = path.WithCStr([](const char* cpath) -> char* { return ::realpath(cpath, nullptr); });
    if (resolved == nullptr) {
        return Err(io::experimental::Error::OSError());
    }

    Path result(resolved);
    ::free(resolved);

    return result;
}

auto OSFileSystem::CreateDirectory(PathRef path, FileAttributes attrs) -> Result<void>
{
    VIOLET_TRY(const mode_t mode, internal::CreationMode(attrs, 0777));
    if (path.WithCStr([&](const char* cpath) -> Int32 { return ::mkdir(cpath, mode); }) == -1) {
        return Err(io::experimental::Error::OSError());
    }

    return {};
}

auto OSFileSystem::RemoveFile(PathRef path) -> Result<void>
{
    return internal::UnlinkAt(AT_FDCWD, path, 0);
}

auto OSFileSystem::RemoveDirectory(PathRef path) -> Result<void>
{
    return internal::UnlinkAt(AT_FDCWD, path, AT_REMOVEDIR);
}

auto OSFileSystem::Rename(PathRef from, PathRef to) -> Result<void>
{
    const Int32 rc = from.WithCStr([&](const char* src) -> Int32 {
        return to.WithCStr([&](const char* dst) -> Int32 { return ::rename(src, dst); });
    });

    if (rc == -1) {
        return Err(io::experimental::Error::OSError());
    }

    return {};
}

auto OSFileSystem::Copy(PathRef src, PathRef dst) -> Result<UInt64>
{
    VIOLET_TRY(const auto input, internal::OpenAt(AT_FDCWD, src, OpenOptions().Read(), {}));

    struct stat st{};
    if (::fstat(input.Get(), &st) == -1) {
        return Err(io::experimental::Error::OSError());
    }

    if (S_ISDIR(st.st_mode)) {
        return Err(VIOLET_IO_ERROR(IsADirectory, "the source is a directory"));
    }

    const posix::PermissionsAttribute perms(Permissions(posix::Mode(st.st_mode)));
    VIOLET_TRY(const auto output, internal::OpenAt(AT_FDCWD, dst, OpenOptions().Write().Create().Truncate(), {&perms}));
    VIOLET_TRY(const UInt64 copied, internal::CopyContents(input.Get(), output.Get()));

    // `open` only applies the mode to new files, and the umask still applies
    if (::fchmod(output.Get(), st.st_mode & 07777) == -1) {
        return Err(io::experimental::Error::OSError());
    }

    return copied;
}

auto OSFileSystem::TryExists(PathRef path) -> Result<bool>
{
    struct stat st{};
    if (statPath(path, st) == 0) {
        return true;
    }

    if (errno == ENOENT || errno == ENOTDIR) {
        return false;
    }

    return Err(io::experimental::Error::OSError());
}

auto OSFileSystem::SetPermissions(PathRef path, Permissions perms) -> Result<void>
{
    const auto mode = static_cast<mode_t>(perms.Get().Bits());
    if (path.WithCStr([&](const char* cpath) -> Int32 { return ::chmod(cpath, mode); }) == -1) {
        return Err(io::experimental::Error::OSError());
    }

    return {};
}

auto OSFileSystem::Executable(PathRef path) -> Result<bool>
{
    struct stat st{};
    if (statPath(path, st) == -1) {
        return Err(io::experimental::Error::OSError());
    }

    if (!S_ISREG(st.st_mode)) {
        return false;
    }

    const Int32 rc
        = path.WithCStr([](const char* cpath) -> Int32 { return ::faccessat(AT_FDCWD, cpath, X_OK, AT_EACCESS); });

    if (rc == 0) {
        return true;
    }

    if (errno == EACCES) {
        return false;
    }

    return Err(io::experimental::Error::OSError());
}

auto OSFileSystem::Symlink(PathRef original, PathRef link) -> Result<void>
{
    const Int32 rc = original.WithCStr([&](const char* target) -> Int32 {
        return link.WithCStr([&](const char* location) -> Int32 { return ::symlink(target, location); });
    });

    if (rc == -1) {
        return Err(io::experimental::Error::OSError());
    }

    return {};
}

auto OSFileSystem::ReadLink(PathRef path) -> Result<violet::filesystem::Path>
{
    return internal::ReadLinkAt(AT_FDCWD, path);
}

} // namespace violet::fs::experimental

#endif
