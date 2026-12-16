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

#include <violet/Experimental/Filesystem/FileSystem.h>
#include <violet/Experimental/Filesystem/FileSystemProvider.h>
#include <violet/Experimental/Filesystem/Metadata.h>
#include <violet/Experimental/Filesystem/OS/Dir.h>
#include <violet/Experimental/Filesystem/OS/File.h>
#include <violet/Experimental/Filesystem/OpenOptions.h>
#include <violet/Experimental/Filesystem/Unix/internals.h>

#include <dirent.h>
#include <fcntl.h>
#include <sys/stat.h>
#include <unistd.h>

using namespace violet::io::experimental;
using namespace violet::filesystem;

namespace violet::fs::experimental {
namespace {

using io::experimental::Result;
using violet::experimental::ptr::Unique;

auto typeOf(UInt8 type) noexcept -> Optional<FileType>
{
    switch (type) {
    case DT_REG:
        return FileType::MkFile();

    case DT_DIR:
        return FileType::MkDir();

    case DT_LNK:
        return FileType::MkSymlink();

    case DT_BLK:
        return FileType::MkBlkDev();

    case DT_CHR:
        return FileType::MkCharDev();

    case DT_FIFO:
        return FileType::MkFIFO();

    case DT_SOCK:
        return FileType::MkSocket();

    default:
        return Nothing;
    }
}

struct UnixDirStream final: public DirStream {
    VIOLET_EXPLICIT UnixDirStream(DIR* dir) noexcept
        : n_dir(dir)
    {
    }

    VIOLET_DISALLOW_COPY_AND_MOVE(UnixDirStream);

    ~UnixDirStream() override
    {
        if (this->n_dir != nullptr) {
            ::closedir(this->n_dir);
        }
    }

    auto NextEntry() -> Optional<Item> override
    {
        while (true) {
            errno = 0;
            const dirent* entry = ::readdir(this->n_dir);
            if (entry == nullptr) {
                if (errno != 0) {
                    return Err(io::experimental::Error::OSError());
                }

                return Nothing;
            }

            const String name(entry->d_name);
            if (name == "." || name == "..") {
                continue;
            }

            return DirEntry{
                .Name = VIOLET_MOVE(name),
                .Type = typeOf(entry->d_type),
            };
        }
    }

private:
    DIR* n_dir;
};

auto openDirAt(RawFd dirfd, PathRef path) -> Result<Descriptor>
{
    auto fd = Descriptor::FromRaw(path.WithCStr([&](const char* cpath) -> Int32 {
        return VIOLET_PERFORM(::openat(dirfd, cpath, O_RDONLY | O_DIRECTORY | O_CLOEXEC));
    }));

    if (!fd.Valid()) {
        return Err(io::experimental::Error::OSError());
    }

    return fd;
}

} // namespace

OSDir::~OSDir() = default;

auto OSDir::FromRaw(RawFd fd) noexcept -> OSDir
{
    return OSDir(Descriptor::FromRaw(fd));
}

auto OSDir::Owns(const FileSystem& fs) const noexcept -> bool
{
    return fs.Provider().Scheme() == "file";
}

auto OSDir::OpenFile(PathRef path, const OpenOptions& options, FileAttributes attrs) -> Result<Unique<File>>
{
    VIOLET_TRY(auto fd, internal::OpenAt(this->n_fd.Get(), path, options, attrs));
    return Unique<File>::New<OSFile>(OSFile::FromRaw(VIOLET_MOVE(fd).IntoRawFd()));
}

auto OSDir::OpenDir(PathRef path) -> Result<Unique<Dir>>
{
    VIOLET_TRY(auto fd, openDirAt(this->n_fd.Get(), path));
    return Unique<Dir>::New<OSDir>(OSDir(VIOLET_MOVE(fd)));
}

auto OSDir::Entries() -> Result<DirEntries>
{
    // a fresh descriptor, so each iterator has its own read position and outlives this `OSDir`
    VIOLET_TRY(auto fd, openDirAt(this->n_fd.Get(), "."));

    DIR* dir = ::fdopendir(fd.Get());
    if (dir == nullptr) {
        return Err(io::experimental::Error::OSError());
    }

    // `closedir` closes the descriptor from now on
    static_cast<void>(VIOLET_MOVE(fd).IntoRawFd());
    return DirEntries(Unique<DirStream>::New<UnixDirStream>(dir));
}

auto OSDir::Metadata() -> Result<struct Metadata>
{
    return violet::fs::experimental::Metadata::For(this->n_fd.Get());
}

auto OSDir::MetadataAt(PathRef path, SymlinkResolution resolution) -> Result<struct Metadata>
{
    return violet::fs::experimental::Metadata::For(this->n_fd.Get(), path, resolution);
}

auto OSDir::CreateDirectory(PathRef path, FileAttributes attrs) -> Result<void>
{
    VIOLET_TRY(const mode_t mode, internal::CreationMode(attrs, 0777));
    if (path.WithCStr([&](const char* cpath) -> Int32 { return ::mkdirat(this->n_fd.Get(), cpath, mode); }) == -1) {
        return Err(io::experimental::Error::OSError());
    }

    return {};
}

auto OSDir::RemoveFile(PathRef path) -> Result<void>
{
    return internal::UnlinkAt(this->n_fd.Get(), path, 0);
}

auto OSDir::RemoveDirectory(PathRef path) -> Result<void>
{
    return internal::UnlinkAt(this->n_fd.Get(), path, AT_REMOVEDIR);
}

auto OSDir::Rename(PathRef from, Dir& target, PathRef to) -> Result<void>
{
    auto* other = violet::experimental::DynamicCast<OSDir>(&target);
    if (other == nullptr) {
        return Err(VIOLET_IO_ERROR(CrossesDevices, "the target directory isn't on the local disk"));
    }

    const Int32 rc = from.WithCStr([&](const char* src) -> Int32 {
        return to.WithCStr(
            [&](const char* dst) -> Int32 { return ::renameat(this->n_fd.Get(), src, other->n_fd.Get(), dst); });
    });

    if (rc == -1) {
        return Err(io::experimental::Error::OSError());
    }

    return {};
}

auto OSDir::Close() -> Result<void>
{
    return this->n_fd.Close();
}

auto OSDir::SetPermissions(PathRef path, Permissions perms) -> Result<void>
{
    const auto mode = static_cast<mode_t>(perms.Get().Bits());
    const Int32 rc
        = path.WithCStr([&](const char* cpath) -> Int32 { return ::fchmodat(this->n_fd.Get(), cpath, mode, 0); });

    if (rc == -1) {
        return Err(io::experimental::Error::OSError());
    }

    return {};
}

auto OSDir::Symlink(PathRef original, PathRef link) -> Result<void>
{
    const Int32 rc = original.WithCStr([&](const char* target) -> Int32 {
        return link.WithCStr(
            [&](const char* location) -> Int32 { return ::symlinkat(target, this->n_fd.Get(), location); });
    });

    if (rc == -1) {
        return Err(io::experimental::Error::OSError());
    }

    return {};
}

auto OSDir::ReadLink(PathRef path) -> Result<violet::filesystem::Path>
{
    return internal::ReadLinkAt(this->n_fd.Get(), path);
}

auto OSDir::Sync() const -> Result<void>
{
    if (VIOLET_PERFORM(::fsync(this->n_fd.Get())) == -1) {
        return Err(io::experimental::Error::OSError());
    }

    return {};
}

} // namespace violet::fs::experimental

#endif
