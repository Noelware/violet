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

#include <violet/Experimental/Filesystem/Extensions/XAttr.h>
#include <violet/Experimental/Filesystem/Unix/internals.h>

#include <cerrno>
#include <cstring>

using namespace violet::io::experimental;

namespace violet::fs::experimental::ext {
namespace {

using io::experimental::Result;

auto getByName(RawFd fd, const char* key) -> Result<Optional<Vec<UInt8>>>
{
    while (true) {
        const auto size = internal::RawGetXAttr(fd, key, nullptr, 0);
        if (size == -1) {
            if (internal::IsNoXAttr(errno)) {
                return Nothing;
            }

            return Err(io::experimental::Error::OSError());
        }

        Vec<UInt8> value(static_cast<UInt>(size));
        if (size == 0) {
            return value;
        }

        const auto read = internal::RawGetXAttr(fd, key, value.data(), value.size());
        if (read == -1) {
            // the value grew between the two calls
            if (errno == ERANGE) {
                continue;
            }

            if (internal::IsNoXAttr(errno)) {
                return Nothing;
            }

            return Err(io::experimental::Error::OSError());
        }

        value.resize(static_cast<UInt>(read));
        return value;
    }
}

} // namespace

struct xattr::Iter::Impl final {
    RawFd Fd;
    Vec<char> Names;
    UInt Offset = 0;
};

xattr::Iter::Iter(RawFd fd)
    : n_impl(violet::experimental::ptr::Unique<Impl>::New(Impl{.Fd = fd}))
{
}

xattr::Iter::~Iter() = default;
xattr::Iter::Iter(Iter&&) noexcept = default;
auto xattr::Iter::operator=(Iter&&) noexcept -> Iter& = default;

auto xattr::Iter::Next() -> Optional<Item>
{
    auto& impl = *this->n_impl.Get();
    if (impl.Offset >= impl.Names.size()) {
        return Nothing;
    }

    const char* name = impl.Names.data() + impl.Offset;
    const UInt length = ::strlen(name);
    impl.Offset += length + 1;

    auto value = getByName(impl.Fd, name);
    if (value.Err()) {
        return Err(VIOLET_MOVE(value).Error());
    }

    // the attribute was removed between listing and reading it
    auto bytes = VIOLET_MOVE(value).Value();
    return violet::experimental::Pair(String(name, length), bytes.UnwrapOrDefault());
}

auto GetXAttr(RawFd fd, Str key) -> Result<Optional<Vec<UInt8>>>
{
    const String name(key);
    return getByName(fd, name.c_str());
}

auto SetXAttr(RawFd fd, Str key, Span<const UInt8> value) -> Result<void>
{
    const String name(key);
    if (internal::RawSetXAttr(fd, name.c_str(), value.data(), value.size()) == -1) {
        return Err(io::experimental::Error::OSError());
    }

    return {};
}

auto RemoveXAttr(RawFd fd, Str key) -> Result<void>
{
    const String name(key);
    if (internal::RawRemoveXAttr(fd, name.c_str()) == -1) {
        return Err(io::experimental::Error::OSError());
    }

    return {};
}

auto XAttrs(RawFd fd) -> Result<xattr::Iter>
{
    xattr::Iter iter(fd);
    auto& names = iter.n_impl->Names;

    while (true) {
        const auto size = internal::RawListXAttr(fd, nullptr, 0);
        if (size == -1) {
            return Err(io::experimental::Error::OSError());
        }

        names.resize(static_cast<UInt>(size));
        if (size == 0) {
            return iter;
        }

        const auto read = internal::RawListXAttr(fd, names.data(), names.size());
        if (read == -1) {
            // the list grew between the two calls
            if (errno == ERANGE) {
                continue;
            }

            return Err(io::experimental::Error::OSError());
        }

        names.resize(static_cast<UInt>(read));
        return iter;
    }
}

} // namespace violet::fs::experimental::ext

#endif
