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

#include <violet/Experimental/Filesystem/FileSystems.h>
#include <violet/Experimental/Filesystem/OS/FileSystem.h>
#include <violet/Experimental/Mutex.h>

#include <atomic>
#include <cctype>

using namespace violet::filesystem;
using namespace violet::experimental;
using namespace violet::io::experimental;

namespace violet::fs::experimental {

using io::experimental::Result;
using violet::experimental::Mutex;

namespace {

struct FileSystemRegistry final {
    struct Mutex Mutex;
    Vec<ptr::Unique<FileSystemProvider>> Providers;
    Vec<ptr::Unique<const Vec<FileSystemProvider*>>> Snapshots;
    std::atomic<const Vec<FileSystemProvider*>*> Current = nullptr;

    VIOLET_IMPLICIT FileSystemRegistry()
    {
        this->publish({std::addressof(FileSystems::Default().Provider())});
    }

    void publish(Vec<FileSystemProvider*> list)
    {
        auto snapshot = ptr::Unique<const Vec<FileSystemProvider*>>::New(VIOLET_MOVE(list));
        this->Current.store(snapshot.Get(), std::memory_order_release);
        this->Snapshots.push_back(VIOLET_MOVE(snapshot));
    }

    static auto Shared() -> FileSystemRegistry&
    {
        static FileSystemRegistry registry;
        return registry;
    }
};

auto equalsIgnoreCase(Str lhs, Str rhs) noexcept -> bool
{
    return std::ranges::equal(lhs, rhs, [](auto ch1, auto ch2) -> bool {
        return std::tolower(static_cast<unsigned char>(ch1)) == std::tolower(static_cast<unsigned char>(ch2));
    });
}

auto schemeOf(Str uri) -> Result<Str>
{
    const auto colon = uri.find(':');
    if (colon == Str::npos || colon == 0) {
        return Err(VIOLET_IO_ERROR(InvalidInput, "URI has no scheme"));
    }

    return uri.substr(0, colon);
}

auto providerFor(Str uri) -> Result<FileSystemProvider*>
{
    VIOLET_TRY(const Str scheme, schemeOf(uri));
    if (auto provider = FileSystems::Provider(scheme)) {
        return std::addressof(provider.Value());
    }

    return Err(VIOLET_IO_ERROR(NotFound, "no filesystem provider is installed for this scheme"));
}

} // namespace

auto FileSystems::Default() noexcept -> OSFileSystem&
{
    return OSFileSystem::shared();
}

auto FileSystems::Install(ptr::Unique<FileSystemProvider> provider) -> Result<void>
{
    if (!provider) {
        return Err(VIOLET_IO_ERROR(InvalidInput, "provider must be present"));
    }

    auto& registry = FileSystemRegistry::Shared();
    MutexLock lock(registry.Mutex);

    const auto& current = *registry.Current.load(std::memory_order_relaxed);
    for (const auto* existing: current) {
        if (equalsIgnoreCase(existing->Scheme(), provider->Scheme())) {
            return Err(VIOLET_IO_ERROR(AlreadyExists, "a provider for this scheme already exists"));
        }
    }

    auto next = current;
    next.push_back(provider.Get());

    registry.Providers.push_back(VIOLET_MOVE(provider));
    registry.publish(VIOLET_MOVE(next));

    return {};
}

auto FileSystems::Provider(Str scheme) noexcept -> Optional<FileSystemProvider&>
{
    for (auto* provider: FileSystems::Providers()) {
        if (equalsIgnoreCase(provider->Scheme(), scheme)) {
            return *provider;
        }
    }

    return Nothing;
}

auto FileSystems::Providers() -> Span<FileSystemProvider* const>
{
    return *FileSystemRegistry::Shared().Current.load(std::memory_order_acquire);
}

auto FileSystems::NewFileSystem(Str uri, const ProviderOptions& options) -> Result<Own<FileSystem>>
{
    VIOLET_TRY(auto* provider, providerFor(uri));
    return provider->NewFileSystem(uri, options);
}

auto FileSystems::NewFileSystem(FileSystem& host, PathRef path, const ProviderOptions& options)
    -> Result<Own<FileSystem>>
{
    for (auto* provider: FileSystems::Providers()) {
        auto fs = provider->NewFileSystem(host, path, options);
        if (!fs.Err() || fs.Error().Kind() != ErrorKind::Unsupported) {
            return fs;
        }
    }

    return Err(VIOLET_IO_ERROR(Unsupported, "no installed provider can open this file as a filesystem"));
}

auto FileSystems::Get(Str uri) -> Result<Own<FileSystem>>
{
    VIOLET_TRY(auto* provider, providerFor(uri));
    return provider->GetFileSystem(uri);
}

} // namespace violet::fs::experimental
