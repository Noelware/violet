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

#include <violet/Experimental/Filesystem/FileSystem.h>
#include <violet/Experimental/Filesystem/FileSystems.h>
#include <violet/Experimental/Filesystem/OS/FileSystem.h>
#include <violet/Experimental/Filesystem/OpenOptions.h>
#include <violet/Experimental/Filesystem/Temporary.h>
#include <violet/Experimental/Filesystem/Unix/Permission.h>

#include <random>

using namespace violet::io::experimental;
using namespace violet::filesystem;
using namespace violet::experimental;

namespace violet::fs::experimental {
using io::experimental::Result;

namespace {

constexpr Str kAlphabet = "ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789";
constexpr UInt32 kMaxAttempts = 1U << 16;

constexpr auto hasSeparator(Str value) -> bool
{
    return value.find_first_of("/\\") != Str::npos;
}

auto validateAffixes(Str prefix, Str suffix) -> Result<void>
{
    if (hasSeparator(prefix) || hasSeparator(suffix)) {
        return Err(VIOLET_IO_ERROR(InvalidFilename, "prefix and/or suffix cannot contain a path separator"));
    }

    return {};
}

auto genRandomName(Str prefix, Str suffix, UInt32 length) -> String
{
    thread_local std::mt19937_64 engine(std::random_device{}());
    std::uniform_int_distribution<UInt> pick(0, kAlphabet.size() - 1);

    String name;
    name.reserve(prefix.size() + length + suffix.size());
    name.append(prefix);
    for (UInt32 i = 0; i < length; i++) {
        name.push_back(kAlphabet[pick(engine)]);
    }

    name.append(suffix);
    return name;
}

auto getPermissionsOr(const Optional<Permissions>& perms, [[maybe_unused]] UInt32 fallback) -> Permissions
{
#if VIOLET_PLATFORM(UNIX)
    return perms.UnwrapOr(Permissions(posix::Mode(fallback)));
#else
    return perms.UnwrapOrDefault();
#endif
}

} // namespace

auto TempBuilder::CreateFile() const -> Result<TempFile>
{
    VIOLET_TRY(const auto dir, SystemTempDirectory());
    return this->CreateFileIn(FileSystems::Default(), dir);
}

auto TempBuilder::CreateFileIn(FileSystem& fs, PathRef dir) const -> Result<TempFile>
{
    VIOLET_TRY_VOID(validateAffixes(this->n_prefix, this->n_suffix));
    VIOLET_TRY(auto parent, fs.OpenDir(dir));

    const posix::PermissionsAttribute perms(getPermissionsOr(this->n_permissions, 0600));
    const auto attempts = this->n_randomLength == 0 ? 1 : kMaxAttempts;
    for (UInt32 attempt = 0; attempt < attempts; attempt++) {
        auto fileName = genRandomName(this->n_prefix, this->n_suffix, this->n_randomLength);
        auto file = parent->OpenFile(fileName, OpenOptions{}.Read().Write().CreateNew(), {&perms});
        if (file.Err()) {
            if (file.Error().Kind() == ErrorKind::AlreadyExists) {
                continue;
            }

            return Err(VIOLET_MOVE(file).Error());
        }

        auto path = dir.Join(fileName);
        return TempFile(VIOLET_MOVE(file).Value(), VIOLET_MOVE(parent), VIOLET_MOVE(fileName), VIOLET_MOVE(path));
    }

    return Err(VIOLET_IO_ERROR(AlreadyExists, "couldn't find an unused name for a temporary file"));
}

auto TempBuilder::CreateDir() const -> Result<TempDir>
{
    VIOLET_TRY(const auto dir, SystemTempDirectory());
    return this->CreateDirIn(FileSystems::Default(), dir);
}

auto TempBuilder::CreateDirIn(FileSystem& fs, PathRef dir) const -> Result<TempDir>
{
    VIOLET_TRY_VOID(validateAffixes(this->n_prefix, this->n_suffix));
    VIOLET_TRY(auto parent, fs.OpenDir(dir));

    const posix::PermissionsAttribute perms(getPermissionsOr(this->n_permissions, 0700));
    const auto attempts = this->n_randomLength == 0 ? 1 : kMaxAttempts;
    for (UInt32 attempt = 0; attempt < attempts; attempt++) {
        auto dirName = genRandomName(this->n_prefix, this->n_suffix, this->n_randomLength);
        auto created = parent->CreateDirectory(dirName, {&perms});
        if (created.Err()) {
            if (created.Error().Kind() == ErrorKind::AlreadyExists) {
                continue;
            }

            return Err(VIOLET_MOVE(created).Error());
        }

        auto opened = parent->OpenDir(dirName);
        if (opened.Err()) {
            (void)parent->RemoveDirectory(dirName);
            return Err(VIOLET_MOVE(opened).Error());
        }

        auto path = dir.Join(dirName);
        return TempDir(VIOLET_MOVE(opened).Value(), VIOLET_MOVE(parent), VIOLET_MOVE(dirName), VIOLET_MOVE(path));
    }

    return Err(VIOLET_IO_ERROR(AlreadyExists, "couldn't find an unused name for a temporary directory"));
}

TempFile::TempFile(
    ptr::Unique<struct File> file, ptr::Unique<Dir> parent, String name, violet::filesystem::Path path) noexcept
    : n_file(VIOLET_MOVE(file))
    , n_parent(VIOLET_MOVE(parent))
    , n_name(VIOLET_MOVE(name))
    , n_path(VIOLET_MOVE(path))
{
}

TempFile::~TempFile()
{
    if (this->n_parent) {
        static_cast<void>(this->n_parent->RemoveFile(this->n_name));
    }
}

auto TempFile::Persist(PathRef to) && -> Result<ptr::Unique<struct File>>
{
    if (!this->n_parent) {
        return Err(VIOLET_IO_ERROR(InvalidInput, "temporary file was already persisted, kept or closed"));
    }

    auto& parent = *this->n_parent;
    return VIOLET_MOVE(*this).Persist(parent, to);
}

auto TempFile::Persist(Dir& target, PathRef to) && -> Result<ptr::Unique<struct File>>
{
    if (!this->n_parent) {
        return Err(VIOLET_IO_ERROR(InvalidInput, "temporary file was already persisted, kept or closed"));
    }

    VIOLET_TRY_VOID(this->n_parent->Rename(this->n_name, target, to));

    this->n_parent = nullptr;
    return VIOLET_MOVE(this->n_file);
}

auto TempFile::Keep() && noexcept -> ptr::Unique<struct File>
{
    this->n_parent = nullptr;
    return VIOLET_MOVE(this->n_file);
}

auto TempFile::Close() && -> Result<void>
{
    if (!this->n_parent) {
        return {};
    }

    auto closed = this->n_file->Close();
    auto removed = this->n_parent->RemoveFile(this->n_name);
    this->n_parent = nullptr;

    VIOLET_TRY_VOID(VIOLET_MOVE(closed));
    return removed;
}

TempDir::TempDir(
    ptr::Unique<struct Dir> dir, ptr::Unique<struct Dir> parent, String name, violet::filesystem::Path path) noexcept
    : n_dir(VIOLET_MOVE(dir))
    , n_parent(VIOLET_MOVE(parent))
    , n_name(VIOLET_MOVE(name))
    , n_path(VIOLET_MOVE(path))
{
}

TempDir::~TempDir()
{
    if (this->n_parent) {
        (void)this->n_dir->Close();
        (void)this->n_parent->RemoveAllDirs(this->n_name);
    }
}

auto TempDir::Keep() && noexcept -> violet::filesystem::Path
{
    this->n_parent = nullptr;
    return VIOLET_MOVE(this->n_path);
}

auto TempDir::Close() && -> Result<void>
{
    if (!this->n_parent) {
        return {};
    }

    auto closed = this->n_dir->Close();
    auto removed = this->n_parent->RemoveAllDirs(this->n_name);
    this->n_parent = nullptr;

    VIOLET_TRY_VOID(VIOLET_MOVE(closed));
    return removed;
}

} // namespace violet::fs::experimental
