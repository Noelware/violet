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

#include <violet/Experimental/Filesystem/Dir.h>
#include <violet/Experimental/Filesystem/File.h>
#include <violet/Experimental/Filesystem/FileSystem.h>
#include <violet/Experimental/Filesystem/OpenOptions.h>

using namespace violet::experimental;
using namespace violet::filesystem;
using namespace violet::io::experimental;

namespace violet::fs::experimental {

using io::experimental::Result;

namespace {

constexpr UInt kCopyBufferSize = 64 * 1024;

struct ParentAndName final {
    ptr::Unique<Dir> Parent;
    String Name;

    [[nodiscard]]
    auto AsPath() const noexcept -> Path
    {
        return this->Name;
    }
};

auto openParent(FileSystem& fs, PathRef path) -> Result<ParentAndName>
{
    String name(path.Filename());
    if (name.empty() || name == "." || name == "..") {
        return Err(VIOLET_IO_ERROR(InvalidInput, "path has no final component"));
    }

    const auto parent = path.Parent();
    VIOLET_TRY(auto dir, fs.OpenDir(parent.HasValue() ? parent.Value() : PathRef(".")));

    return ParentAndName{
        .Parent = VIOLET_MOVE(dir),
        .Name = VIOLET_MOVE(name),
    };
}

} // namespace

auto FileSystem::Entries(PathRef path) -> Result<DirEntries>
{
    VIOLET_TRY(auto dir, this->OpenDir(path));
    return dir->Entries();
}

auto FileSystem::CreateDirectory(PathRef path, FileAttributes attrs) -> Result<void>
{
    VIOLET_TRY(auto target, openParent(*this, path));
    return target.Parent->CreateDirectory(target.AsPath(), attrs);
}

auto FileSystem::CreateDirectories(PathRef path) -> Result<void>
{
    if (path.Empty()) {
        return {};
    }

    auto created = this->CreateDirectory(path);
    if (!created.Err()) {
        return {};
    }

    switch (created.Error().Kind()) {
    case ErrorKind::AlreadyExists: {
        VIOLET_TRY(const auto metadata, this->Metadata(path));
        if (metadata.Type.Dir()) {
            return {};
        }

        return Err(VIOLET_IO_ERROR(NotADirectory, "`FileSystem::CreateDirAll`: path exists and is not a directory"));
    }

    case ErrorKind::NotFound: {
        const auto parent = path.Parent();
        if (!parent.HasValue()) {
            return created;
        }

        VIOLET_TRY_VOID(this->CreateDirectories(*parent));

        auto again = this->CreateDirectory(path);
        if (again.Err() && again.Error().Kind() != ErrorKind::AlreadyExists) {
            return again;
        }

        return {};
    }

    default:
        return created;
    }
}

auto FileSystem::CreateFile(PathRef path, FileAttributes attrs) -> Result<ptr::Unique<File>>
{
    return this->Open(path, OpenOptions().Write().Create().Truncate(), attrs);
}

auto FileSystem::RemoveFile(PathRef path) -> Result<void>
{
    VIOLET_TRY(auto target, openParent(*this, path));
    return target.Parent->RemoveFile(target.AsPath());
}

auto FileSystem::RemoveDirectory(PathRef path) -> Result<void>
{
    VIOLET_TRY(auto target, openParent(*this, path));
    return target.Parent->RemoveDirectory(target.AsPath());
}

auto FileSystem::RemoveAllDirs(PathRef path) -> Result<void>
{
    VIOLET_TRY(auto target, openParent(*this, path));
    return target.Parent->RemoveAllDirs(target.AsPath());
}

auto FileSystem::Rename(PathRef from, PathRef to) -> Result<void>
{
    VIOLET_TRY(auto source, openParent(*this, from));
    VIOLET_TRY(auto target, openParent(*this, to));

    return source.Parent->Rename(source.AsPath(), *target.Parent, target.AsPath());
}

auto FileSystem::Copy(PathRef src, PathRef dst) -> Result<UInt64>
{
    VIOLET_TRY(auto input, this->Open(src, OpenOptions().Read()));
    VIOLET_TRY(auto output, this->CreateFile(dst));

    Vec<UInt8> buf(kCopyBufferSize);
    UInt64 total = 0;

    while (true) {
        VIOLET_TRY(const UInt read, input->Read(buf));
        if (read == 0) {
            break;
        }

        Span<const UInt8> pending(buf.data(), read);
        while (!pending.empty()) {
            VIOLET_TRY(const UInt written, output->Write(pending));
            if (written == 0) {
                return Err(VIOLET_IO_ERROR(WriteZero, "`FileSystem::Copy`: failed to write the whole buffer"));
            }

            pending = pending.subspan(written);
        }

        total += read;
    }

    return total;
}

auto FileSystem::TryExists(PathRef path) -> Result<bool>
{
    auto metadata = this->Metadata(path, SymlinkResolution::Follow);
    if (metadata.Err()) {
        if (metadata.Error().Kind() == ErrorKind::NotFound) {
            return false;
        }

        return Err(VIOLET_MOVE(metadata).Error());
    }

    return true;
}

} // namespace violet::fs::experimental
