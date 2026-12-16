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

using namespace violet::filesystem;
using namespace violet::experimental;
using namespace violet::io::experimental;

namespace violet::fs::experimental {

using io::experimental::Result;
using violet::experimental::Pair;

namespace {

auto identityOf(Dir& dir) -> Result<Optional<Pair<UInt64, UInt64>>>
{
    VIOLET_TRY(const auto mt, dir.Metadata());
    if (!mt.Posix.HasValue()) {
        return Nothing;
    }

    return Pair{mt.Posix->Device, mt.Posix->Inode};
}

} // namespace

auto Dir::TryExists(PathRef path) -> Result<bool>
{
    if (auto metadata = this->MetadataAt(path); metadata.Err()) {
        if (metadata.Error().Kind() == ErrorKind::NotFound) {
            return false;
        }

        return Err(VIOLET_MOVE(metadata).Error());
    }

    return true;
}

auto Dir::CreateDirectories(PathRef path) -> Result<void>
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
        VIOLET_TRY(const auto mt, this->MetadataAt(path));
        if (mt.Type.Dir()) {
            return {};
        }

        return Err(VIOLET_IO_ERROR(NotADirectory, "path exists and is not a directory"));
    }

    case ErrorKind::NotFound: {
        const auto parent = path.Parent();
        if (!parent.HasValue()) {
            return created;
        }

        VIOLET_TRY_VOID(this->CreateDirectories(parent.Value()));
        if (auto again = this->CreateDirectory(path); again.Err() && again.Error().Kind() != ErrorKind::AlreadyExists) {
            return again;
        }

        return {};
    }

    default:
        return created;
    }
}

auto Dir::RemoveAllDirs(PathRef path) -> Result<void>
{
    VIOLET_TRY(const auto mt, this->MetadataAt(path, SymlinkResolution::NoFollow));
    if (!mt.Type.Dir()) {
        return this->RemoveFile(path);
    }

    VIOLET_TRY(ptr::Unique<Dir> dir, this->OpenDir(path));
#if VIOLET_PLATFORM(UNIX)
    VIOLET_TRY(const auto opened, dir->Metadata());
    if (mt.Posix.HasValue() && opened.Posix.HasValue()) {
        if (opened.Posix->Device != mt.Posix->Device || opened.Posix->Inode != mt.Posix->Inode) {
            return Err(VIOLET_IO_ERROR(InvalidData, "`Dir::RemoveAll`: directory was replaced while removing it"));
        }
    }
#endif

    Vec<DirEntry> entries;
    {
        VIOLET_TRY(auto iter, dir->Entries());
        for (auto ent: iter) {
            VIOLET_TRY(auto value, VIOLET_MOVE(ent));
            entries.push_back(VIOLET_MOVE(value));
        }
    }

    for (const auto& ent: entries) {
        const PathRef name(ent.Name);
        auto removed = ent.Type.HasValue() && !ent.Type->Dir() ? dir->RemoveFile(name) : dir->RemoveAllDirs(name);

        if (removed.Err() && removed.Error().Kind() != ErrorKind::NotFound) {
            return removed;
        }
    }

    VIOLET_TRY_VOID(dir->Close());
    return this->RemoveDirectory(path);
}

auto Dir::Walk(WalkOptions options) -> Result<WalkDirs>
{
    WalkDirs walk(options);
    VIOLET_TRY_VOID(walk.push(*this, ".", Path{}));

    return walk;
}

auto WalkDirs::push(Dir& parent, PathRef name, Path prefix) -> Result<void>
{
    VIOLET_TRY(auto handle, parent.OpenDir(name));

    Optional<Pair<UInt64, UInt64>> identity;
    if (this->n_options.FollowSymlinks) {
        VIOLET_TRY(identity, identityOf(*handle));
        if (identity.HasValue()) {
            for (const auto& frame: this->n_stack) {
                if (frame.Id.HasValue() && frame.Id->First == identity->First && frame.Id->Second == identity->Second) {
                    return Err(
                        VIOLET_IO_ERROR(FilesystemLoop, "symbolic link points back to a directory being walked"));
                }
            }
        }
    }

    VIOLET_TRY(auto entries, handle->Entries());
    this->n_stack.push_back(Frame{
        .Handle = VIOLET_MOVE(handle),
        .Entries = VIOLET_MOVE(entries),
        .Prefix = VIOLET_MOVE(prefix),
        .Id = VIOLET_MOVE(identity),
    });

    return {};
}

auto WalkDirs::Next() -> Optional<Item>
{
    if (this->n_pending.HasValue()) {
        auto error = VIOLET_MOVE(this->n_pending).Value();
        this->n_pending = Nothing;

        return Item(Err(VIOLET_MOVE(error)));
    }

    this->n_descended = false;
    while (!this->n_stack.empty()) {
        auto& top = this->n_stack.back();
        auto next = top.Entries.Next();
        if (!next.HasValue()) {
            this->n_stack.pop_back();
            continue;
        }

        if (next->Err()) {
            return Err(VIOLET_MOVE(*next).Error());
        }

        auto ent = VIOLET_MOVE(*next).Value();
        const PathRef name(ent.Name);
        const auto depth = static_cast<UInt32>(this->n_stack.size());

        FileType type;
        if (ent.Type.HasValue()) {
            type = ent.Type.Value();
        } else {
            auto mt = top.Handle->MetadataAt(name, SymlinkResolution::NoFollow);
            if (mt.Err()) {
                return Err(VIOLET_MOVE(mt).Error());
            }

            type = mt->Type;
        }

        bool descend = type.Dir();
        if (type.Symlink() && this->n_options.FollowSymlinks) {
            auto target = top.Handle->MetadataAt(name, SymlinkResolution::Follow);
            descend = target.OkAnd([](const auto& tgt) -> decltype(auto) { return tgt.Type.Dir(); });
        }

        auto path = top.Prefix.Empty() ? Path(ent.Name) : top.Prefix.Join(ent.Name);
        if (descend && (!this->n_options.MaxDepth.HasValue() || depth < this->n_options.MaxDepth.Value())) {
            auto pushed = this->push(*top.Handle, name, path);
            if (pushed.Err()) {
                this->n_pending = VIOLET_MOVE(pushed).Error();
            } else {
                this->n_descended = true;
            }
        }

        return WalkEntry{
            .Path = VIOLET_MOVE(path),
            .Type = type,
            .Depth = depth,
        };
    }

    return Nothing;
}

void WalkDirs::SkipCurrentDir() noexcept
{
    if (!this->n_stack.empty()) {
        this->n_stack.pop_back();
    }

    this->n_descended = false;
}

void WalkDirs::StopTraversing() noexcept
{
    this->n_stack.clear();
    this->n_pending = Nothing;
}

} // namespace violet::fs::experimental
