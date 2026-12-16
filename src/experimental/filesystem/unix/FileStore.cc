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

#include <violet/Experimental/Filesystem/OS/FileStore.h>
#include <violet/Experimental/Filesystem/Unix/internals.h>

#include <sys/statvfs.h>

using namespace violet::io::experimental;
using namespace violet::experimental;
using namespace violet::filesystem;

namespace violet::fs::experimental {

using io::experimental::Result;
using violet::experimental::ptr::Unique;

void internal::ParseMountOptions(Str list, HashMap<String, String>& out)
{
    while (!list.empty()) {
        const auto comma = list.find(',');
        const Str option = list.substr(0, comma);
        list = comma == Str::npos ? Str{} : list.substr(comma + 1);

        if (option.empty()) {
            continue;
        }

        const auto equals = option.find('=');
        if (equals == Str::npos) {
            static_cast<void>(out.Insert(option, ""));
        } else {
            auto name = option.substr(0, equals);
            auto value = option.substr(1, equals + 1);

            static_cast<void>(out.Insert(name, value));
        }
    }
}

namespace {

auto statvfsOf(const violet::filesystem::Path& mountPoint) -> Result<struct statvfs>
{
    struct statvfs vfs{};
    if (mountPoint.WithCStr([&](const char* cpath) -> Int32 { return ::statvfs(cpath, &vfs); }) == -1) {
        return Err(io::experimental::Error::OSError());
    }

    return vfs;
}

} // namespace

struct OSFileStoreSource final: public FileStoreSource {
    VIOLET_EXPLICIT OSFileStoreSource(Vec<Unique<FileStore>> stores) noexcept
        : n_stores(VIOLET_MOVE(stores))
    {
    }

    template<typename T>
    static auto Make(internal::MountEntry entry) -> Unique<T>
    {
        auto* store = new OSFileStore();
        store->n_name = VIOLET_MOVE(entry.Source);
        store->n_kind = VIOLET_MOVE(entry.Kind);
        store->n_mountPoint = VIOLET_MOVE(entry.MountPoint);
        store->n_options = VIOLET_MOVE(entry.Options);

        return Unique<T>(store);
    }

    auto NextEntry() -> Optional<Item> override
    {
        if (this->n_index >= this->n_stores.size()) {
            return Nothing;
        }

        return VIOLET_MOVE(this->n_stores[this->n_index++]);
    }

private:
    Vec<Unique<FileStore>> n_stores;
    UInt n_index = 0;
};

auto OSFileStore::All() -> Result<FileStores>
{
    VIOLET_TRY(auto mounts, internal::ReadMounts());

    Vec<Unique<FileStore>> stores;
    stores.reserve(mounts.size());
    for (auto& mount: mounts) {
        stores.push_back(OSFileStoreSource::Make<FileStore>(VIOLET_MOVE(mount)));
    }

    return FileStores(Unique<FileStoreSource>::New<OSFileStoreSource>(VIOLET_MOVE(stores)));
}

auto OSFileStore::For(PathRef path) -> Result<Unique<OSFileStore>>
{
    VIOLET_TRY(auto mount, internal::MountFor(path));
    return OSFileStoreSource::Make<OSFileStore>(VIOLET_MOVE(mount));
}

auto OSFileStore::Name() const noexcept -> Str
{
    return this->n_name;
}

auto OSFileStore::Kind() const noexcept -> Str
{
    return this->n_kind;
}

auto OSFileStore::MountPoint() const noexcept -> PathRef
{
    return this->n_mountPoint;
}

auto OSFileStore::GetSnapshot() const -> Result<FileStoreSnapshot>
{
    VIOLET_TRY(const auto vfs, statvfsOf(this->n_mountPoint));

    const UInt64 unit = vfs.f_frsize != 0 ? vfs.f_frsize : vfs.f_bsize;
    return FileStoreSnapshot{
        .Total = static_cast<UInt64>(vfs.f_blocks) * unit,
        .Available = static_cast<UInt64>(vfs.f_bavail) * unit,
        .Free = static_cast<UInt64>(vfs.f_bfree) * unit,
        .BlockSize = unit,
    };
}

auto OSFileStore::ReadOnly() const -> Result<bool>
{
    VIOLET_TRY(const auto vfs, statvfsOf(this->n_mountPoint));
    return (vfs.f_flag & ST_RDONLY) != 0;
}

auto OSFileStore::Attribute(Str name) const -> Result<Optional<String>>
{
    if (auto value = this->n_options.Get(String(name))) {
        return value.Value();
    }

    return Nothing;
}

} // namespace violet::fs::experimental

#endif
